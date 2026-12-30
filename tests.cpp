#include "Lapivalaisu.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

using namespace lapi;

void check(bool ok, const char* message) {
    if (!ok) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

struct Buffer {
    std::vector<float> l, r;
    Buffer(Engine& e, int n) : l(n), r(n) {
        e.render(l.data(), r.data(), n);
        for (auto channel : {&l, &r})
            for (float x : *channel)
                check(std::isfinite(x) && std::abs(x) <= .94f, "unsafe output");
    }

    double rms(int start, int count) const {
        double energy = 0.;
        for (int i = start; i < start + count; ++i)
            energy += l[i]*l[i] + r[i]*r[i];
        return std::sqrt(energy / (2 * count));
    }
};

int main() {
    Engine e(48000);
    Params p;
    p.attack = .001f;
    p.release = .05f;
    p.echo = p.disorder = p.memory = 0.f;
    p.brightness = .05f;
    p.offsetHz = 10;
    e.setParams(p);
    check(Buffer(e, 128).rms(0,128) == 0., "idle");
    e.noteOn(69, 1);
    Buffer tone(e, 5000);
    auto magnitude = [&](double hz) {
        std::complex<double> bin{};
        for (int i = 200; i < 5000; ++i)
            bin += double(tone.l[i]) * std::polar(1., -6.283185307179586 * i * hz / 48000.);
        return std::abs(bin);
    };
    check(magnitude(450) > 20 * magnitude(440), "440 + 10 Hz comb offset");

    e.calibrate();
    p.residual = 1;
    e.setParams(p);
    check(Buffer(e,2048).rms(128,1920) < 1e-8, "residual null");
    p.temperature = .75f;
    e.setParams(p);
    check(Buffer(e,2048).rms(128,1920) > .001, "heat reveals residual");
    e.noteOff(69);
    check(Buffer(e,6000).rms(5000,1000) == 0., "release");

    p.residual = 0;
    p.memory = p.echo = 1;
    p.period = .1f;
    e.setParams(p);
    e.noteOn(60,1);
    Buffer echoes(e, 6000);
    check(echoes.rms(4600,400) > 10 * echoes.rms(2100,400), "rotational revival");
    auto saved = e.material();
    check(saved != Engine::Material{}, "memory written");
    e.anneal();
    check(e.material() == Engine::Material{}, "anneal");
    e.restore(saved);
    check(e.material() == saved, "material restored");
    p.echo = 0;
    e.setParams(p);
    e.calibrate();
    p.residual = 1;
    e.setParams(p);
    check(Buffer(e,2048).rms(128,1920) < 1e-8, "material null");
    e.anneal();
    check(Buffer(e,2048).rms(128,1920) > .001, "material audible");

    Engine a(44100), b(44100);
    p.residual = 0;
    p.echo = .9f;
    p.offsetHz = std::numeric_limits<float>::quiet_NaN();
    for (auto* engine : {&a, &b}) {
        engine->setParams(p);
        for (int k = 20; k < 48; ++k) engine->noteOn(k,.9f);
    }
    Buffer all(a,4096), first(b,397), rest(b,3699);
    check(std::equal(first.l.begin(), first.l.end(), all.l.begin()) &&
          std::equal(rest.l.begin(), rest.l.end(), all.l.begin()+397) &&
          std::equal(rest.r.begin(), rest.r.end(), all.r.begin()+397), "block boundaries");

    std::array<std::vector<float>,12> examples;
    for(int i=0;i<12;i++) {
        Engine sample(48000);
        Params patch;
        patch.sample=i<4?i:0;patch.medium=i<4?0:i-3;
        sample.setParams(patch);
        sample.noteOn(60,.85f);
        examples[i]=Buffer(sample,12000).l;
        for(int j=0;j<i;j++) check(examples[j]!=examples[i],"sample response");
        if(i>=4){
            patch.motion=0;patch.depth=1;patch.pressure=1;
            sample.setParams(patch);Buffer sweep(sample,16000);
            check(sweep.rms(0,16000)>.0001,"non silent material");
            patch.temperature=.93f;sample.setParams(patch);
            Buffer hot(sample,4096);
        }
        sample.panic();
        check(Buffer(sample,128).rms(0,128)==0,"panic");
    }
}
