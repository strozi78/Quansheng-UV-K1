# Roger Beep 1.2

Aplikacija za Quansheng UV-K1 z **F4HWN v7.0.0 Fusion** po spustu PTT odda
izbrani Roger beep na istem FM kanalu. Deluje med odprto aplikacijo. Po
izhodu Roger beep znova upravlja nastavitev v firmwareu.

## Namestitev in tipke

1. Prenesi [RogerBeep.app](RogerBeep.app?raw=true) in v
   [UV Studio → Apps](https://armel.github.io/uvstudio/#apps) namesti lokalno
   datoteko.
2. Na postaji izberi FM kanal, nato **F + 7 → Roger Beep → MENU**.
3. **Levo/desno** izbere vzorec. Prvi zagon izbere **1 Soft**. Aplikacija
   si zapomni zadnji izbor in ob posodobitvi ohrani prej izbrani vzorec.
4. **MENU** predvaja vzorec v zvočniku. S **PTT** govoriš in ob spustu tipke
   postaja odda ton. **EXIT** zapre aplikacijo.

Na zaslonu so prikazani trenutna radijska frekvenca, ime vzorca in frekvence
posameznih tonov. Med sprejemom je prikazana RX frekvenca, med oddajo pa TX,
kar je vidno pri repetitorskem zamiku. V isti vrstici je pri sprejemu
**S-meter** (S0–S9+40), med oddajo govora pa **MIC**, merilnik
mikrofonske amplitude. Merilnik se med delovanjem osveži vsakih 50 ms.

| Vzorec | Toni (Hz) | Trajanje tonov (ms) |
| --- | --- | --- |
| 1 Soft | 850 | 100 |
| 2 Mellow | 600 | 110 |
| 3 Apollo | 2475 | 85 |
| 4 Classic | 1540 → 1310 | 80 → 80 |
| 5 Drop | 1200 → 800 | 65 → 85 |
| 6 Fifth | 700 → 1050 | 65 → 80 |
| 7 Step | 700 → 880 → 1050 | 55 → 55 → 75 |
| 8 Fall | 1320 → 990 → 660 | 55 → 55 → 75 |
| 9 Chime | 880 → 1109 → 1319 | 55 → 55 → 75 |

Med zaporednimi toni je 12 ms premora. **Apollo** uporablja frekvenco
[zaključnega tona Quindar](https://rogerbeeps.com/) s krajšim trajanjem.
**Classic** povzema frekvenci iz
[gonilnika F4HWN v7.0.0](https://github.com/armel/uv-k1-k5v3-firmware-custom/blob/v7.0.0/App/driver/bk4819.c).
**Fifth** je vzpenjajoča se kvinta, **Chime** pa tri zaporedne note A-dura.

## Gradnja

V tej mapi zaženi `./build.sh`. Uporabi Python 3 in ARM GNU Toolchain ali
Clang s podporo cilju `arm-none-eabi`. Skripta uporablja SDK in pripomočke
iz nadrejene mape repozitorija.

Aplikacija uporablja izbrani FM VFO, nastavljeno oddajno moč, oddajne kode
in omejitve API-ja za oddajo. Pri sprejemu zvočnik odpira zaznava nosilca.
Po 60 sekundah neprekinjenega govora prekine oddajo brez zaključnega tona.
Predposlušanje in oddaja vseh devetih vzorcev, oba merilnika, prenos
izbire iz 1.0 in 1.1 ter blokade oddaje so bili preverjeni s simuliranim API-jem. Preizkus na fizičnem UV-K1 še ni
opravljen.
