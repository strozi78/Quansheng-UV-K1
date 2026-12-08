# F4HWN Roger Beep 1.2

## English

Roger Beep sends a short tone sequence on the same FM channel when you release PTT. It runs on the Quansheng UV-K1 with **F4HWN v7.0.0 Fusion** while the overlay is open.

1. Download [RogerBeep.app](RogerBeep.app?raw=true) and install it as a local app in [UV Studio → Apps](https://armel.github.io/uvstudio/#apps).
2. Select an FM channel or VFO on the radio, then open **F + 7 → Roger Beep → MENU**.
3. Use **Left/Right** to choose a preset. The initial setting is **1 Soft**. Later launches restore your choice, including choices saved in versions 1.0 and 1.1.
4. Press **MENU** to preview a preset through the speaker. Hold **PTT** to talk, then release it to send the tone. Press **EXIT** to close the app.

On RX, the display shows the receive frequency and **S-meter** (S0–S9+40). During voice TX, it shows the transmit frequency and **MIC** level. The meter refreshes every 50 ms. Consecutive tones are separated by 12 ms. A 60-second timeout ends TX without a beep.

| Preset | Tones (Hz) | Tone durations (ms) |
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

To build, run `./build.sh` in this folder. See the [toolchain requirements](../README.md#build-from-source). The presets, meters and configuration migration have been checked with a simulated overlay API. Testing on a physical UV-K1 is still pending.

## Slovenščina

Roger Beep ob spustu PTT odda kratko zaporedje tonov na istem FM-kanalu. Na postaji Quansheng UV-K1 s firmwareom **F4HWN v7.0.0 Fusion** deluje med odprto aplikacijo.

1. Prenesi [RogerBeep.app](RogerBeep.app?raw=true) in jo namesti kot lokalno aplikacijo v [UV Studio → Apps](https://armel.github.io/uvstudio/#apps).
2. Na postaji izberi FM-kanal ali VFO in odpri **F + 7 → Roger Beep → MENU**.
3. Z **levo/desno** tipko izberi vzorec. Ob prvem zagonu je izbran **1 Soft**. Naslednji zagoni obnovijo izbiro, tudi če je bila shranjena v različicah 1.0 ali 1.1.
4. Z **MENU** vzorec predposlušaš v zvočniku. Za govor drži **PTT** in ga spusti za oddajo tona. Z **EXIT** zapreš aplikacijo.

Pri sprejemu zaslon kaže sprejemno frekvenco in **S-meter** (S0–S9+40), med oddajo govora pa oddajno frekvenco in raven **MIC**. Merilnik se osvežuje vsakih 50 ms. Med zaporednimi toni je 12 ms premora. Po 60 sekundah se oddaja prekine brez zaključnega tona.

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

Za prevajanje v tej mapi zaženi `./build.sh`. Glej [zahteve za orodja](../README.md#prevajanje-izvorne-kode). Vzorci, merilnika in prenos shranjenih nastavitev so preverjeni s simuliranim API-jem. Preizkus na fizičnem UV-K1 še ni opravljen.
