# URANUS 16

*[English](README.md) · Svenska*

En firmware för **M-VAVE FM-1** som gör om den till en sextonstämmig analog polysynt i samma anda som 1981 års stora flaggskepp. Den bygger på [fm1-dock](https://github.com/joakimeriksson/fm1-dock) (Joakim Eriksson) och [Dinghy](https://github.com/zvenson/dinghy) (zvenson). Firmwaren går att installera på två sätt:

- som en **egen firmware** (`uranus16.fwsc`), där hela FM-1 blir en URANUS 16, eller
- som en **modul** (`uranus88.dock`) i fm1-dock, bredvid de andra syntarna där.

GPL-3.0. Projektet är inofficiellt och inte knutet till Roland eller M-VAVE. Du installerar firmware på egen risk.

## Ljudet

- **16 röster**: 8 på varje CPU-kärna. VOICES (på GLOBAL-sidan) väljer 8, 12 eller 16, eller **AUTO**, där antalet röster minskar av sig självt om processorn inte hinner med. SPLIT och DUAL får 8 + 8.
- **VCO-1**: triangel, såg, puls och fyrkant. Har cross mod från VCO-2.
- **VCO-2**: sinus, såg, puls och brus. Har sync till VCO-1 och fininställning.
- **Lägen**: 64'–2' för båda VCO:erna.
- **VCO-modulator**: LFO och ENV-1 styr tonhöjden för VCO-1, VCO-2 eller båda. PWM styrs manuellt, av LFO eller av ENV-1.
- **Filter**: ett icke-resonant HPF följt av ett resonant 4-poligt lågpassfilter (24 dB, eller ett uttag på 12 dB) med mjuk mättning. Filtret självsvänger på högsta resonans.
- **Filtermodulation**: ENV-1 eller ENV-2, LFO, key follow och anslag.
- **Två ADSR**, med key follow på tiderna. ENV-2 styr VCA:n.
- **LFO**: triangel, såg, fyrkant och slump, med fördröjning per röst och VCA-modulation (tremolo).
- **ANALOG**: låter tonhöjd och filter glida lite olika i varje röst.
- **Key assign**: POLY1 (roterande), POLY2, UNISON, SOLO och CHORD, plus portamento.
- **VOICE DEPTH** som på en prologue: DUO i POLY (en andra, förstämd röst per tangent, och med 12 röster eller fler en tredje över 60 %: TRIO), sub-oscillatorer i SOLO (−1 och −2 oktaver), detune upp till 50 cent i UNISON och ackordtyp i CHORD (5th, sus2, m, Maj, sus4, m7, 7, 7sus4, Maj7, aug, dim, m7♭5, mMaj7, Maj7♭5).
- **Stereochorus** i BBD-stil med lägena I, II och I+II.
- **Reverb** (fanns inte på originalet): ROOM, HALL eller PLATE, med TIME och TONE. Hur mycket varje ljud får (AMOUNT) sparas med ljudet: inget på baserna, mer på pads och klockor.
- **Arpeggiator**: UP, DOWN, U&D och RANDOM över 1–4 oktaver, med HOLD.
- **Stegsekvenser**: 16 steg som spelas in från tangenterna, med paus, bindning, gate, swing och transponering från tangenterna.
- **Split och dual** som på originalet: KEY MODE (GLO tre gånger) ger WHOLE, SPLIT (LOWER-ljudet under splitpunkten, panelens ljud ovanför) eller DUAL (båda på varje tangent), med åtta röster per ljud. LOWER är ett sparat ljud, 1–256, med egen oktav.
- **Två sekvensspår**: spår 1 spelas som tangenterna (genom splitten), spår 2 spelar alltid LOWER-ljudet. REC spelar in spår 1, REC igen spår 2.
- **Trummaskin i analog 80-talsstil**: BD, SD, LT, CP, RS, CB, CH och OH med TUNE, DECAY och LEVEL för varje, åtta mönster om 16 steg med accentrad, på samma klocka som arpeggiator och sekvenser (swing också). Kanal 10 via MIDI spelar trummorna.
- **256 ljudplatser, numrerade 1–256**: 155 fabriksljud i grupper efter typ plus INIT på 156, 15 synthpopljud på 157–171 och 85 egna platser på 172–256 (se *Ljuden* nedan). Vrid PRESETS snabbt för att hoppa.
- **Mjuka rattar**: cutoff, resonans, PW, mixer, nivå med flera glider över ungefär 30 ms i stället för att hoppa i steg, både från panelen och via MIDI.
- **Eftertryck**: ett hårt tryck på tangenten ger ett eget mjukt vibrato (5,5 Hz, upp till 20 cent). Vanligt spel påverkar inte tonhöjden.
- **LIGHTS** (GLO fyra gånger): skärmens ljusstyrka i 8 steg, knappbelysning OFF / GLOW / FULL, tangent-LED:er OFF / PLAYED / ALL och dimning efter 1, 5 eller 15 minuter.

## Ljuden

Alla fabriksljud är egna patchar gjorda för URANUS 16.

| Platser | Grupp | Ljud |
| --- | --- | --- |
| 1–20 | Brass och stabs | BRASS 1985, ARENA BRASS, BRASS SECT, SYNC BRASS, FAT POLY, WARM POLY, TWIN SAW, SOFT HORNS, BRIGHT BRASS, FANFARE, SAW STAB, STAB 12DB, OCTAVE STAB, FIFTH STAB, PWM BRASS, SLOW BRASS, BRASS SWELL, RESO BRASS, POWER STAB, VELO BRASS |
| 21–42 | Stråkar och pads | STRINGS 88, SPACE STRING, STRING ENS, OCTAVE STRGS, LOW STRINGS, SLOW STRINGS, PWM STRINGS, POLY PWM PAD, SOFT PAD 80S, POLY SWEEP, SWEEP PAD, WARM PAD, MINOR PAD, CHOIR PAD, VOX HUMANA, SLOW BLOOM, BOWED GLASS, GLASS PAD, HOLLOW PAD, NIGHT PAD, AIR PAD, RESO SWEEP |
| 43–64 | Leads | SYNC LEAD, UNISON LEAD, SQUARE LEAD, PWM LEAD, HEAVY UNISON, SAW LEAD, SOFT LEAD, FAT LEAD, SYNC SCREAM, GLIDE LEAD, RESO LEAD, PULSE LEAD, OCTAVE LEAD, FIFTH LEAD, SUPER UNISON, XMOD LEAD, BRASS LEAD, MONO HORN, SINE LEAD, WHISTLE, FLUTE, SOLO BELL |
| 65–86 | Bas | BASS EIGHT, OCTAVE BASS, SUB BASS, PWM BASS, SEQ BASS, ACID URANUS, ZAP BASS, SAW BASS, SQUARE BASS, PLUCK BASS, RUBBER BASS, FUNK BASS, DEEP BASS, RESO BASS, SYNC BASS, UNISON BASS, SOFT BASS, SEQ BASS 2, BOUNCE BASS, DIRTY BASS, PWM SUB, GLIDE BASS |
| 87–108 | Keys, plock och klockor | E-PIANO, SOFT EP, BELL EP, BRIGHT KEYS, POLY KEYS, CLAV 81, HARPSI, TREM ORGAN, ORGAN 8+4, PERC ORGAN, HARP SAW, SYNTH HARP, RESO PLUCK, PLUCK POLY, KALIMBA, MARIMBA, MALLET, GLASS BELLS, CROSS BELL, TUBE BELL, MUSIC BOX, DIGI BELL |
| 109–124 | Arpeggio och sekvens | ARP PLUCK, ARP SAW, ARP SQUARE, ARP BLIP, ARP RESO, ARP GLASS, ARP SYNC, ARP WOOD, ARP STRING, SEQ PULSE, SEQ OCTAVE, SEQ ACID, SEQ HOLLOW, SEQ PERC, SEQ ZAP, RANDOM BLIPS |
| 125–140 | Atmosfär och soundtrack | SOLAR WIND, DARK DRONE, DEEP SPACE, OCEAN, THUNDER, ICE CAVE, DARK CHOIR, TENSION, ALIEN RADIO, SLOW MOTION, WINDY PEAK, FROZEN TIME, MACHINE HUM, LOST SIGNAL, HORIZON, MOVIE TITLES |
| 141–144 | Effekter | COSMIC ZAP, SYNTH TOM, LASER, SIREN |
| 145–155 | 80-talsklassiker | HERO BRASS, NEON CHORDS, ITALO BASS, HI-NRG SEQ, NIGHT DRIVE, DREAM PAD 84, POP BELL, FUTURE HORN, CITY LIGHTS, CYBER PULSE, ARCADE LEAD |
| 156 | Init | INIT PATCH |
| 157–171 | Synthpop | MONO PUNCH, STUDIO ARP, POP SAW LEAD, BRIGHT INTRO, ANVIL HIT, FACTORY BELL, IRON PAD, NEW ROMANTIC, ROMANTIC STB, STADIUM PAD, CRYSTAL LEAD, SYNTHPOP STR, GLASS ORGAN, DARK POP KEY, SUNSET LEAD |
| 172–256 | USER | dina egna (börjar som INIT) |

## MIDI

- **In**: noter, pitch bend, modhjul (CC 1), eftertryck, sustain (CC 64), programbyte med bank select (CC 0: 0 för 1–128, 1 för 129–256) och en CC för varje ljudparameter (se tabellen). Kanal 10 spelar trummaskinen.
- **Ut**: tangenterna som noter och varje vridning på en ljudparameter som dess CC, så att en DAW kan spela in rattrörelserna.
- **MIDI-klocka** (USB och Bluetooth): arpeggiator, sekvenser och trummaskin följer klockan, med swing. Start, Stop och Continue styr PLAY. TEMPO visar då `EXT` och det uppmätta tempot. Utan klocka i en halv sekund går den tillbaka till sitt eget tempo. (fm1-dock släpper inte igenom klockan från DIN-uttaget.)

| Sida | Reglage 1 | Reglage 2 | Reglage 3 | Reglage 4 |
| --- | --- | --- | --- | --- |
| VCO-1 | 14 vågform | 15 läge | 16 cross mod | 17 PW |
| VCO-2 | 18 vågform | 19 läge | 20 fin | 21 sync |
| VCO MOD | 22 LFO | 23 ENV-1 | 24 mål | 25 PWM-källa |
| MIXER | 26 VCO-1 | 27 VCO-2 | 28 HPF | 29 nivå |
| VCF | 74 cutoff | 71 resonans | 30 lutning | 31 env mod |
| VCF MOD | 85 env | 86 LFO | 87 key follow | 88 anslag |
| ENV-1 | 102 A | 103 D | 104 S | 105 R |
| ENV-2 | 73 A | 75 D | 79 S | 72 R |
| LFO | 76 takt | 78 fördröjning | 89 vågform | 90 tremolo |
| CHORUS | 106 läge | 107 djup | 108 takt | 93 mix |
| VCA / KEY | 109 anslag | 110 env key follow | 5 portamento | 111 analog |
| KEY ASSIGN | 112 läge | 113 voice depth | 114 bend | 115 hjul |
| REVERB | 91 mängd | | | |

CC-värdet 0–127 skalas till reglagets omfång, så att till exempel CC 14 väljer mellan de fyra vågformerna.

## Panelen

| | |
| --- | --- |
| KNOB 1–4 | sidans fyra reglage |
| SELECT | byter sida (19 sidor) |
| ALGORITHM | filtrets cutoff, på alla sidor |
| PRESETS | ljud 1–256 (vrid snabbt för att hoppa) |
| EDIT | VCO-1 › VCO-2 › VCO MOD › MIXER |
| SEL | VCF › VCF MOD › VCA/KEY |
| ENV | ENV-1 / ENV-2 |
| LFO | LFO |
| FX | CHORUS, tryck igen för REVERB (chorusläget är ratt 1) |
| GLO | KEY ASSIGN › GLOBAL (röster, stämning, sekvenserns tangentläge, stereobredd) › KEY MODE (WHOLE / SPLIT / DUAL, LOWER-ljud, splitpunkt, oktav) › LIGHTS (skärm, knappar, tangenter, dimning) |
| ARP | arpeggiatorn på/av |
| SEQ | SEQUENCER › DRUM MACHINE › DRUM KIT. På trumsidorna är de 16 vita tangenterna steg och de svarta tangenterna väljer instrument (BD SD LT CP RS CB CH OH AC). |
| PLAY | startar/stoppar trummaskinen och sekvensern (DRUM MACHINE › PLAY väljer BOTH, DRUMS eller SEQ) |
| REC | stegsinspelning av spår 1, REC igen spår 2, REC igen sparar: tangenterna skriver steg, SEL ger en paus och EDIT en bindning |
| SAVE | tryck SAVE, välj plats med PRESETS och tryck SAVE igen. Andra knappar avbryter. |
| OCT− / OCT+ | oktav |
| HOME | tillbaka till första sidan (VCO-1). Håll in för fm1-docks meny. |

Säkerhetsnät från fm1-dock:
- Håll **OCT−** när du slår på FM-1 för att starta USB-räddningen, där du kan installera vilken firmware som helst.
- [FM-1 Firmware Hub](https://fm1.designburgapps.com) tar dig tillbaka till originalfirmwaren.

## Bygga

Kompilatorn för chippet (JieLi:s clang) finns bara för Linux x86-64. GitHub bygger firmwaren:

1. Workflowen `.github/workflows/build.yml` bygger vid varje push med Firmware Hubbens delade workflow ([zvenson/fm1-build](https://github.com/zvenson/fm1-build)). fm1-dock hämtas på en fast commit.
2. Ladda ner artefakten **packages** från körningen under fliken Actions. Där ligger `uranus16.fwsc`. En tagg `v1.0` publicerar den också som release, med en build attestation.

## Installera

1. **Prova först i webbläsaren.** Öppna [fm1-emu](https://joakimeriksson.github.io/fm1-emu) och välj `uranus16.fwsc`. Emulatorn kör paketet oförändrat.
2. **Gör en backup och ha vägen tillbaka redo.** Ladda ner M-VAVE:s V15 från m-vave.com/download.
3. **Installera** med M-Flasher (välj `uranus16.fwsc` med CHOOSE FILE), eller kör `pip3 install mido python-rtmidi` och sedan `python3 tools/fm1_install.py uranus16.fwsc` från en fm1-dock-checkout. Skriptet frågar innan det skriver något. Du kan också installera fm1-dock från [dess sida](https://joakimeriksson.github.io/fm1-dock/#install) och släppa `uranus88.dock` på konsolen där.

## Status

Testad på en riktig FM-1: alla 16 röster med chorus på en stor pad ligger runt 40 % CPU (siffran syns på skärmens nedersta rad). Med VOICES AUTO tar firmwaren bort röster om den inte hinner med. Ljudmotorn, skärmen, MIDI-klockan och CC:erna testas också på en dator med AddressSanitizer och UBSan. Firmwaren är bara provad på FM-1:or med det äldre flashchippet.

## Tack

- **fm1-dock** (värden och modulgränssnittet): Joakim Eriksson.
- **Dinghy**: zvenson.
- **Felucca**: Leo Kuroshita / Hügelton Instruments.
- **SLOOP**: isod89.
