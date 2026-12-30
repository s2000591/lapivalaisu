#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace lapi {

struct Params {
    int sample = 0;
    float space = .23f;
    float attack = .15f, release = 2.f;
    float temperature = .2f, echo = .3f, period = .42f;
    float memory = .6f, disorder = .05f, offsetHz = 0.f;
    float residual = 0.f, brightness = .65f;
};

class Engine {
public:
    using Material = std::array<float, 64>;

    explicit Engine(double sampleRate)
        : rate(std::clamp(std::isfinite(sampleRate) ? sampleRate : 48000., 8000., 384000.)) {
        setParams({});
    }

    void setParams(Params next) {
        p.sample = std::clamp(next.sample,0,3);
        p.space = unit(next.space);
        p.attack = limit(next.attack, .001f, 10.f);
        p.release = limit(next.release, .005f, 30.f);
        p.temperature = unit(next.temperature);
        p.echo = unit(next.echo);
        p.period = limit(next.period, .04f, 3.f);
        p.memory = unit(next.memory);
        p.disorder = unit(next.disorder);
        p.offsetHz = limit(next.offsetHz, -100.f, 100.f);
        p.residual = unit(next.residual);
        p.brightness = unit(next.brightness);
        attackStep = 1. / (rate * p.attack);
        releaseFactor = std::exp(-8. / (rate * p.release));
    }

    const Material& material() const { return cells; }
    void restore(Material state) {
        for (auto& x : state) x = unit(x);
        cells = state;
    }
    void panic() { voices.fill({}); }
    void anneal() { cells.fill(0); }

    void noteOn(int key, float velocity) {
        if (key < 0 || key > 127) return;
        velocity = unit(velocity);
        if (!velocity) { noteOff(key); return; }

        auto* slot = &voices.front();
        for (auto& candidate : voices) {
            if (candidate.key < 0) { slot = &candidate; break; }
            if (candidate.held != slot->held ? !candidate.held : candidate.age > slot->age)
                slot = &candidate;
        }
        auto& v = *slot;
        v = Voice{};
        v.key = key;
        v.velocity = velocity;
        v.held = true;
        const double spacing = 440. * std::exp2((key - 69) / 12.);
        for (int n = 1; n <= 64; ++n) {
            // Difference of corresponding teeth. The carrier cancels before sampling.
            const double mismatch = p.disorder * p.disorder * .35 * (n - 1) * std::sin(n * 7.13);
            const double hz = std::abs(p.offsetHz + spacing * (n + mismatch));
            if (hz < 12. || hz >= .48 * rate) continue;
            auto& t = v.teeth[v.count++];
            t.step = std::polar(1., tau * hz / rate);
            t.phase = std::polar(1., n * n * 1.97 + key * .18);
            t.band = std::clamp(int(6. * std::log2(hz / 20.)), 0, 63);
            t.axis = std::log2(hz / 110.);
            t.tilt = std::log(double(n));
            t.scale = std::min(1., (.48 - hz / rate) * 25.) / std::sqrt(n);
            t.pan = float(.55 * std::sin(n * 4.12 + key * .61));
            t.group = n % 3 == 0;
            auto& cell = cells[t.band];
            const float write = velocity * velocity * velocity * p.memory * float(t.scale);
            cell += (1.f - cell) * write;
        }
    }

    void noteOff(int key) {
        for (auto& v : voices) if (v.key == key) v.held = false;
    }

    // Capture the complex transfer function before envelope and pulse modulation.
    void calibrate() {
        for (auto& v : voices) if (v.key >= 0)
            for (int i = 0; i < v.count; ++i)
                v.teeth[i].reference = response(v.teeth[i]);
    }

    void render(float* left, float* right, int frames) {
        for (int s = 0; s < frames; ++s) {
            double l = 0., r = 0.;
            for (auto& v : voices) {
                if (v.key < 0) continue;
                if (v.held) v.env = std::min(1., v.env + attackStep);
                else v.env *= releaseFactor;
                if (!v.held && v.env < .00001) { v.key = -1; continue; }

                if (v.age % block == 0) retarget(v);
                double vl = 0., vr = 0.;
                for (int i = 0; i < v.count; ++i) {
                    auto& t = v.teeth[i];
                    t.phase *= t.step;
                    t.gain += t.delta;
                    const double a = t.phase.real() * t.gain.real() - t.phase.imag() * t.gain.imag();
                    vl += a * (1. - t.pan);
                    vr += a * (1. + t.pan);
                }
                const double amp = .17 * v.velocity * v.env;
                l += vl * amp;
                r += vr * amp;
                ++v.age;
            }
            left[s] = float(.94 * std::tanh(l));
            right[s] = float(.94 * std::tanh(r));
        }
    }

private:
    static constexpr int block = 64;
    static constexpr double tau = 6.283185307179586;
    using Complex = std::complex<double>;
    struct Tooth {
        Complex phase{}, step{}, reference{}, gain{}, delta{};
        double axis{}, tilt{}, scale{};
        float pan{};
        int band{}, group{};
    };
    struct Voice {
        std::array<Tooth, 64> teeth{};
        int key = -1, count = 0;
        bool held = false;
        unsigned long long age = 0;
        double velocity = 0., env = 0.;
    };
    static float limit(float x, float lo, float hi) {
        return std::clamp(std::isfinite(x) ? x : 0.f, lo, hi);
    }
    static float unit(float x) { return limit(x, 0.f, 1.f); }

    Complex response(const Tooth& t) const {
        const double heat = p.temperature;
        const double imprint = cells[t.band] * p.memory;
        const double x = t.axis + 1.5 * heat + .5 * imprint;
        const double lattice = std::sin(5.3 * x + 1.2 * std::sin(2.4 * x));
        double absorption = .56 + .4 * lattice;
        // Artistic transfer functions, not measured optical constants.
        double phaseShift = 0.;
        if (p.sample == 1) {
            double ridge = std::pow(.5+.5*std::cos(12*x), 4);
            absorption = .25 + .65*ridge + .1*heat;
            phaseShift = 1.8*ridge;
        } else if (p.sample == 2) {
            absorption = (.65+.29*std::sin(3*x))/(1.+.17*t.tilt*t.tilt);
            phaseShift = -heat*t.tilt;
        } else if (p.sample == 3) {
            double line = std::sin(8*x+.7*std::sin(2*x));
            absorption = .14+.85/(1.+35.*line*line);
            phaseShift = std::atan(6*line);
        }
        const double amplitude = t.scale * std::exp(-t.tilt * (1.5 - 1.35 * p.brightness))
                               * absorption * (1. - .6 * imprint);
        return std::polar(amplitude, 1.3 * std::cos(3.1 * x) + 2. * imprint + phaseShift);
    }

    void retarget(Voice& v) {
        // Two rotational revival periods. Each family gates a different set of teeth.
        double pulse[2];
        for (int g = 0; g < 2; ++g) {
            const double cycles = v.age / (rate * p.period * (g ? 1.5 : 1.));
            const double d = (cycles - std::round(cycles)) * 13.;
            pulse[g] = 1. - p.echo + p.echo * 1.6 * std::exp(-d*d - .11 * cycles);
        }
        for (int i = 0; i < v.count; ++i) {
            auto& t = v.teeth[i];
            const Complex target = (response(t) - double(p.residual) * t.reference) * pulse[t.group];
            t.delta = (target - t.gain) / double(block);
        }
    }

    double rate, attackStep{}, releaseFactor{};
    Params p;
    Material cells{};
    std::array<Voice, 12> voices{};
};

} // namespace lapi
