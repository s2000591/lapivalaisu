# Läpivalaisu 0.2.0

Kaksikampasynteesin kokeellinen stereoäänimoottori. Soita sointu, ota siitä vertailumittaus ja lämmitä näytettä. Residual-tilassa kuulet, miten näyte muuttuu.

Moottori on itsenäinen C++17-otsaketiedosto. Valitse CMake 3.22+:lla -DLAPI_PLUGIN=ON, jos haluat myös JUCE VST3- ja Standalone-versiot. Sample valitsee kiteen, jään, veden tai höyryn. Space säätää pluginin kaikua. Calibrate ja Anneal toimivat kytkettäessä päälle. Parametrit tallentuvat, materiaalin historia ei. Materiaalit ja kaasujen aika-asteikot ovat luovia malleja. Ne eivät perustu mitattuihin näytespektreihin.

## Kokeile

Sisällytä Lapivalaisu.h tai linkitä CMake-kohteeseen `lapivalaisu`. Kutsu kaikkia metodeja samassa säikeessä. `render` kirjoittaa stereon kahteen erilliseen liukulukupuskuriin. Syötä puskurit oman ohjelmasi äänilähtöön.

```cpp
#include "Lapivalaisu.h"

lapi::Engine engine(48000);
lapi::Params p;

void start() {
    p.echo = 0;
    engine.setParams(p);
    for (int key : {48, 55, 62, 67}) engine.noteOn(key, .85f);
}

void process(float* left, float* right, int frames) {
    engine.render(left, right, frames);
}

// Kutsu soinnun sytyttyä.
void measure() {
    engine.calibrate();
    p.residual = 1;
    engine.setParams(p);
}

// Liikuta lämpötilaa hitaasti välillä 0–1.
void heat(float temperature) {
    p.temperature = temperature;
    engine.setParams(p);
}

void stop() {
    for (int key : {48, 55, 62, 67}) engine.noteOff(key);
}
```

## Neljä toimintoa

- **Taajuuskammat.** Kunkin hammasparin erotustaajuus on ihannetilassa `abs(offsetHz + n * MIDI-taajuus)`. Kantotaajuus supistuu pois. Disorder hajottaa ylempiä hampaita. Kutakin 12 ääntä kohden syntyy enintään 64 osasäveltä. Alueen 12 Hz – 0,48 × näytetaajuus ulkopuoliset hampaat ohitetaan.
- **Kaasukaiut.** Kaksi vaimenevaa pulssisarjaa avaa eri osasävelryhmiä jaksoilla T ja 1,5 T. Kokeile attack 0,005 s, period 0,32 s ja echo 1. Pidä kosketin alhaalla. Vapautus vaimentaa myös kaiut.
- **Materiaalimuisti.** Kaikki äänet jakavat 64 logaritmista taajuuskaistaa. Nuotin voimakkuuden kuutio ohjaa kirjoitusta. Tila säilyy, kunnes kutsut `anneal()` tai korvaat sen. Tallenna kopio komennolla `auto state = engine.material();` ja palauta se kutsulla `engine.restore(state);`.
- **Residual.** Kalibrointi tallentaa soivien hampaiden kompleksisen materiaalivasteen ennen verhoa ja kaikupulsseja. Residual 1 vähentää tallennetun vasteen nykyisestä. Muuttumaton sointu hiljenee viimeistään 128 näytteessä. Kalibroinnin jälkeen käynnistetty ääni kuuluu kokonaan. Referenssi katoaa äänen vapautuessa verhokäyrän lopussa.

## Parametrit

| Nimi | Alue | Vaikutus |
| --- | --- | --- |
| attack | 0,001–10 s | Lineaarinen syttyminen |
| release | 0,005–30 s | Aika noin 69 dB:n vaimenemiseen |
| temperature | 0–1 | Liikuttaa vaimennus- ja vaiherakennetta |
| brightness | 0–1 | Yläsävelten painotus |
| memory | 0–1 | Muistin luku- ja kirjoitusvoimakkuus |
| echo | 0–1 | Jatkuvasta äänestä pulssisarjoihin |
| period | 0,04–3 s | Ensimmäisen kaasun jakso |
| residual | 0–1 | Vertailusignaalin vähennys |
| offsetHz | −100–100 Hz | Kampojen siirtymä, uusille nuoteille |
| disorder | 0–1 | Epäharmonisuus, uusille nuoteille |

Näytetaajuus on 8–384 kHz. Ohjaa parametreja lohkoittain. Spektri päivittyy 64 näytteen välein lineaarisella interpoloinnilla. Kun äänet loppuvat kesken, vanhin vapautettu ääni katkaistaan ensin, muuten vanhin soiva. Katkaisu voi naksahtaa. Ulostulossa on pehmeä tasonsäätö tanh-funktiolla.

## Testit

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cd build
ctest -C Release --output-on-failure
```

Testit tarkistavat erotustaajuuden, kalibroinnin, lämpötilan vasteen, pulssikaiun, materiaalin tallennuksen ja palautuksen, vapautuksen, ulostulon rajat ja renderöinnin riippumattomuuden puskurikoosta.
