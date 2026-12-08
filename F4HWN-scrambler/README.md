# F4HWN Scrambler 1.1

## English

Scrambler adds voice inversion to the Quansheng UV-K1 running **F4HWN v7.0.0 Fusion**. The app starts with inversion **OFF**. Select one of 63 settings from **1000 to 4100 Hz** in **50 Hz steps**.

1. Download [Scrambler.app](Scrambler.app?raw=true) and install it as a local app in [UV Studio → Apps](https://armel.github.io/uvstudio/#apps).
2. On the radio, select an FM channel or VFO, then open **F + 7 → Scrambler → MENU**.
3. Use **Left/Right** to change the setting. Hold a key to scroll faster. Press **F** to return to **OFF**.
4. Hold **PTT** to transmit. Use the same inversion frequency on both radios. Press **EXIT** to close the overlay and return to normal radio operation.

The display shows an **S-meter** (S0–S9+40) on RX and a **MIC** level meter on TX, refreshed every 50 ms. The overlay uses carrier squelch on RX and applies the VFO's configured TX power and tones or codes. Transmissions time out after 60 seconds.

To build, run `./build.sh` in this folder. See the [toolchain requirements](../README.md#build-from-source). The app has been checked with a simulated overlay API. Physical radio and IJV compatibility testing are pending.

## Slovenščina

Scrambler doda zvočno inverzijo postaji Quansheng UV-K1 s firmwareom **F4HWN v7.0.0 Fusion**. Aplikacija se zažene z inverzijo na **OFF**. Na voljo je 63 nastavitev od **1000 do 4100 Hz** v korakih po **50 Hz**.

1. Prenesi [Scrambler.app](Scrambler.app?raw=true) in jo namesti kot lokalno aplikacijo v [UV Studio → Apps](https://armel.github.io/uvstudio/#apps).
2. Na postaji izberi FM-kanal ali VFO in odpri **F + 7 → Scrambler → MENU**.
3. Z **levo/desno** tipko spremeni nastavitev. Pridržanje tipke pohitri premikanje. S tipko **F** se vrneš na **OFF**.
4. Za oddajo drži **PTT**. Na obeh postajah nastavi isto frekvenco inverzije. Z **EXIT** zapreš aplikacijo in se vrneš v običajni radijski način.

Prikaz med sprejemom kaže **S-meter** (S0–S9+40), med oddajo pa raven **MIC**. Osvežuje se vsakih 50 ms. Pri sprejemu se zvočnik odpre na podlagi zaznave nosilca, pri oddaji pa aplikacija uporabi moč in kode iz VFO-ja. Oddaja se prekine po 60 sekundah.

Za prevajanje v tej mapi zaženi `./build.sh`. Glej [zahteve za orodja](../README.md#prevajanje-izvorne-kode). Aplikacija je preverjena s simuliranim API-jem. Preizkus na postaji in združljivost z IJV še nista potrjena.
