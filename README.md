# Läpivalaisu 0.3.0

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

## Materiaalit 0.3.0

Material → Use Sample säilyttää alkuperäisen Sample-säätimen ja sen automaation. Muut kahdeksan asentoa korvaavat sen. Pressure muuttaa materiaalin rakennetta, Motion ohjaa liikettä ja Depth ilmiön syvyyttä. Myös lämpötila, muisti ja kalibrointi toimivat uusilla näytteillä. Kalibrointi tallentaa hetkellisen tilanteen, joten liikkuva materiaali kuuluu myös täydellä Residual-asetuksella.

| Material | Kokeile |
| --- | --- |
| Mica | Kasvata Depth-arvoa. Kaksi heijastusta siirtyy suhteessa toisiinsa. |
| Aerogel | Kasvata Pressure- ja Depth-arvoja viivästääksesi yläsäveliä. |
| Permafrost | Pidä sointua ja nosta Temperature-arvoa koko alueen läpi. |
| Ceramic | Käytä nopeaa aluketta. Korkeat resonanssit sammuvat alempia nopeammin. |
| Ferrofluid | Automatisoi Pressurea tai anna Motionin liikuttaa kenttää. |
| Opal | Kuuntele kahden vaimennuskaistan liikettä kirkkaalla soinnulla. |
| Glass | Pressure muuttaa sykkimisen nopeutta ja Depth sen voimakkuutta. |
| Fossil | Soita samaa sointua voimakkaasti Memory täysillä ja pyyhi muisti Anneal-kytkimellä. |

## Kuuntelunäytteet

Käännä valinnalla `-DLAPI_DEMOS=ON`. Anna lapi_demos-ohjelmalle näytteen numero 1–18. Tuloste on stereo float32, 48 kHz, lomitettu. Esimerkiksi Bashissa `./build/lapi_demos 1 | ffmpeg -f f32le -ar 48000 -ac 2 -i - -b:a 320k kiille.mp3`. Soittimessa tasot sovitettiin lisäksi tavoitetasoon −19 LUFS huippurajalla −1,7 dBTP ennen koodausta. Näytteet on tuotettu suoraan moottorilla ilman pluginin Space-kaikua. Asetukset ja nuotit löytyvät demos.cpp-tiedostosta.

1. **Kiilleverho** (Kiille). Kaksi heijastavaa pintaa liukuu hitaasti eri suuntiin.
2. **Ilman paino** (Aerogeeli). Pohjasävelet saapuvat ensin. Kirkas kerros aukeaa niiden yläpuolelle viiveellä.
3. **Ikirouta** (Ikirouta). Lämpötila nousee koko otoksen ajan. Eri taajuudet sulavat eri aikaan.
4. **Opaalitaivas** (Opaali). Liikkuvat vaimennuskaistat pyyhkivät sointua kahdella eri nopeudella.
5. **Lasimeri** (Lasi). Eri nopeuksilla sykkivät osasävelet ja ylhäältä alas avautuvat soinnut.
6. **Magneettinen suo** (Magneettineste). Paineen vaihtelu kokoaa matalan soinnun ympärille tummia resonansseja.
7. **Meripihkan muisti** (Fossiili). Sama sointu neljästi. Kasvava kosketusvoima kirjoittaa edellisten sointujen päälle.
8. **Valkea yö** (Aerogeeli). Yläsävelet leviävät hitaasti lyhyiden molekyylikaikujen ympärille.
9. **Pohjoisikkuna** (Kiille). Pitkä murrettu sointu ja yhden hertsin kampasiirtymä.
10. **Jäätyvä salmi** (Ikirouta → lasi). Lämpötila laskee. Materiaali vaihtuu 12,5 sekunnin kohdalla.
11. **Posliinilinnut** (Keramiikka). Lyhyt isku, epäharmoniset resonanssit ja pitkä jälkisointi.
12. **Lasisade** (Lasi). Nopea kellokuvio, jossa lasin värähtely jatkuu iskujen välissä.
13. **Rautajuuri** (Magneettineste). Lyhyet bassoiskut ja hitaasti muuttuva magneettikenttä.
14. **Pulssilyhty** (Opaali). Neljä pulssia sekunnissa ja toinen hitaampi kaikujakso.
15. **Nollattu muisti** (Fossiili). Materiaalin muisti pyyhitään kuuden sekunnin kohdalla.
16. **Romuposliini** (Keramiikka). Rikkonaiset lyömäsoitinäänet, suuri epäharmonisuus ja 37 Hz:n kampasiirtymä.
17. **Poissa oleva sointu** (Kiille). Vertailumittaus 2,3 sekunnin kohdalla. Hiljaisuuden jälkeen kuulet vain lämpötilan vaikutuksen.
18. **Vieras lähete** (Magneettineste). Yksi pidetty sointu, kaksi pulssisarjaa ja epävakaa kenttä.
