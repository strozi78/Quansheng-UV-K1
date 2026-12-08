# Quansheng UV-K1

Overlay apps for the Quansheng UV-K1 running **F4HWN v7.0.0 Fusion**.

## English

| App | Features | Download |
| --- | --- | --- |
| [F4HWN Scrambler](F4HWN-scrambler/) | Adjustable voice inversion, RX S-meter and TX microphone meter | [Scrambler.app](F4HWN-scrambler/Scrambler.app?raw=true) |
| [F4HWN Roger Beep](F4HWN-roger-beep/) | Nine end-of-transmission tones, speaker preview, RX S-meter and TX microphone meter | [RogerBeep.app](F4HWN-roger-beep/RogerBeep.app?raw=true) |
| [CB Radio](CB-Radio/) | CB reception and scanning in FM, AM and USB, with direct access to CH 9 | [CBRadio.app](CB-Radio/CBRadio.app?raw=true) |

### Install and run

1. Download the `.app` file from the table.
2. Connect the radio in normal operating mode and open [UV Studio → Apps](https://armel.github.io/uvstudio/#apps). Install the file as a local overlay app.
3. On the radio, select an FM channel or VFO, press **F + 7**, choose the app and press **MENU**.

### Build from source

Install Python 3 and either the ARM GNU Toolchain (`arm-none-eabi-gcc` and `arm-none-eabi-objcopy`) or Clang with `arm-none-eabi` target support. Keep the shared `sdk/` directory alongside the app folders. From the repository root, run the script for the app you want to build.

```bash
./F4HWN-scrambler/build.sh
./F4HWN-roger-beep/build.sh
./CB-Radio/build.sh
```

Each script writes the `.app` file to its own app folder. The apps target overlay ABI 1 and API level 4. Scrambler and Roger Beep also require BEAM2. Software checks have passed. Testing on a physical UV-K1 is still pending.

### License and credits

The repository includes the [Apache License 2.0](LICENSE). The shared SDK headers and packer come from [F4HWN v7.0.0 by Armel F4HWN and contributors](https://github.com/armel/uv-k1-k5v3-firmware-custom/releases/tag/v7.0.0). The linker script is adapted from the upstream Resistor app.

## Slovenščina

| Aplikacija | Funkcije | Prenos |
| --- | --- | --- |
| [F4HWN Scrambler](F4HWN-scrambler/) | Nastavljiva zvočna inverzija, S-meter pri sprejemu in merilnik mikrofona pri oddaji | [Scrambler.app](F4HWN-scrambler/Scrambler.app?raw=true) |
| [F4HWN Roger Beep](F4HWN-roger-beep/) | Devet zaključnih tonov, predposlušanje, S-meter pri sprejemu in merilnik mikrofona pri oddaji | [RogerBeep.app](F4HWN-roger-beep/RogerBeep.app?raw=true) |
| [CB Radio](CB-Radio/) | Sprejem in skeniranje CB v FM, AM in USB ter hitri dostop do CH 9 | [CBRadio.app](CB-Radio/CBRadio.app?raw=true) |

### Namestitev in zagon

1. Prenesi datoteko `.app` iz tabele.
2. Postajo priklopi v običajnem načinu delovanja in odpri [UV Studio → Apps](https://armel.github.io/uvstudio/#apps). Datoteko namesti kot lokalno aplikacijo.
3. Na postaji izberi FM-kanal ali VFO, pritisni **F + 7**, izberi aplikacijo in pritisni **MENU**.

### Prevajanje izvorne kode

Namesti Python 3 in ARM GNU Toolchain (`arm-none-eabi-gcc` in `arm-none-eabi-objcopy`) ali Clang s podporo cilju `arm-none-eabi`. Skupna mapa `sdk/` naj bo poleg map z aplikacijama. Iz korena repozitorija zaženi skripto za aplikacijo, ki jo želiš prevesti.

```bash
./F4HWN-scrambler/build.sh
./F4HWN-roger-beep/build.sh
./CB-Radio/build.sh
```

Vsaka skripta ustvari datoteko `.app` v mapi ustrezne aplikacije. Aplikacije uporabljajo overlay ABI 1 in API 4. Scrambler in Roger Beep potrebujeta tudi BEAM2. Programski preizkusi so uspešno opravljeni. Preizkus na fizičnem UV-K1 še ni opravljen.

### Licenca in zasluge

Repozitorij vključuje [licenco Apache 2.0](LICENSE). Skupne glave SDK in pakirnik izvirajo iz [projekta F4HWN v7.0.0 avtorja Armela F4HWN in sodelavcev](https://github.com/armel/uv-k1-k5v3-firmware-custom/releases/tag/v7.0.0). Povezovalna skripta je prilagojena iz aplikacije Resistor.
