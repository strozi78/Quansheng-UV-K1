# CB Radio 1.0 · S56ZMS

## English

CB receive and scan overlay for the Quansheng UV-K1 running **F4HWN v7.0.0 Fusion**.

Download [CBRadio.app](CBRadio.app?raw=true), install it as a local overlay in [UV Studio → Apps](https://armel.github.io/uvstudio/#apps), then open **F + 7 → CB Radio → MENU** on the radio.

### Controls

| Key | Action |
| --- | --- |
| Left/Right | Previous/next channel. Hold to repeat. |
| `*` | Start or stop scanning. |
| MENU | Open settings. Select **Mode** or **Scan** with Left/Right, then press MENU to change it. EXIT closes the settings. |
| 1 / 7 | Lower or raise the squelch threshold by 2 dB above the measured noise. |
| 3 | Toggle the 5 kHz and 0 kHz channel rasters. |
| 5 | Toggle skipping the current channel during scans. |
| 8 | Return to the last received channel within the selected scope. |
| 9 | Stop scanning and tune directly to **CH 09 · 27.065 MHz**, restoring the standard 5 kHz raster. |
| 0 | Toggle monitor and pause scan advancement while the speaker is open. |
| EXIT | Close the overlay from the main screen. |

On first launch, the app opens at **CH 19 · AM · CB · 5 kHz raster**, with a squelch threshold of 10 dB above noise. **CB** scans the 40 channels from **26.965 to 27.405 MHz** on that raster. **ALL CB** covers 360 channels from **25.165 to 29.205 MHz** in nine 40-channel blocks. The Excel plan supplies the center block, four lower blocks and three upper blocks. The fourth upper block extends the same 450 kHz spacing. The display adds a block label only outside the center block.

Mode choices are **FM, AM and USB**. The app reloads the last settings and the skip list for the center block. The eight other skip lists last for the current session. Scanning pauses on a signal and resumes after about two seconds of silence. The app is receive-only because 27 MHz is outside the UV-K1's specified transmit range.

Build with `./build.sh` from this folder. See the [toolchain requirements](../README.md#build-from-source). The channel plan, tuning, menu, squelch and scan behavior have been checked with a simulated overlay API. Reception on a physical radio is still pending.

Adapted from [CB Skaner by Kriss80 Elektryczny SP6HAX](https://github.com/Kriss80/uv-k1-cb/tree/4e84d590d1603a96eff0e5187bd8a9376368d920), licensed under [Apache 2.0](../LICENSE).

## Slovenščina

Aplikacija za sprejem in skeniranje CB na postaji Quansheng UV-K1 s firmwareom **F4HWN v7.0.0 Fusion**.

Prenesi [CBRadio.app](CBRadio.app?raw=true), jo namesti kot lokalno aplikacijo v [UV Studio → Apps](https://armel.github.io/uvstudio/#apps) in na postaji odpri **F + 7 → CB Radio → MENU**.

### Tipke

| Tipka | Funkcija |
| --- | --- |
| Levo/desno | Prejšnji ali naslednji kanal. Pridrži za ponavljanje. |
| `*` | Zažene ali ustavi skeniranje. |
| MENU | Odpre nastavitve. Z levo/desno izbereš **Mode** ali **Scan**, z MENU spremeniš vrednost. Z EXIT zapreš nastavitve. |
| 1 / 7 | Zniža ali zviša prag squelcha za 2 dB glede na izmerjeni šum. |
| 3 | Preklopi med kanalnima rastroma 5 kHz in 0 kHz. |
| 5 | Doda ali odstrani trenutni kanal s seznama preskokov. |
| 8 | Vrne se na zadnji sprejeti kanal v izbranem obsegu. |
| 9 | Ustavi skeniranje in izbere **CH 09 · 27,065 MHz** s standardnim rastrom 5 kHz. |
| 0 | Vklopi stalno odprt zvočnik in začasno ustavi premikanje skenerja. |
| EXIT | Z glavnega zaslona zapre aplikacijo. |

Ob prvem zagonu je nastavljeno **CH 19 · AM · CB · raster 5 kHz**, s pragom 10 dB nad šumom. **CB** v tem rastru skenira 40 kanalov od **26,965 do 27,405 MHz**. **ALL CB** pokriva 360 kanalov od **25,165 do 29,205 MHz** v devetih pasovih po 40 kanalov. Iz Excelovega načrta so sredinski pas, štirje spodnji in trije zgornji pasovi. Četrti zgornji pas nadaljuje isti razmik 450 kHz. Oznaka pasu se na zaslonu prikaže zunaj sredinskega pasu.

Na voljo so **FM, AM in USB**. Aplikacija si zapomni zadnje nastavitve in seznam preskokov v sredinskem pasu. Seznami drugih pasov veljajo do izhoda. Ob signalu se skeniranje ustavi in se nadaljuje po približno dveh sekundah tišine. Aplikacija je sprejemna, saj je 27 MHz zunaj deklariranega oddajnega območja UV-K1.

Za prevajanje v tej mapi zaženi `./build.sh`. Glej [zahteve za orodja](../README.md#prevajanje-izvorne-kode). Kanalni načrt, uglaševanje, meni, squelch in skeniranje so preverjeni s simuliranim API-jem. Preizkus sprejema na fizični postaji še ni opravljen.

Prirejeno iz projekta [CB Skaner avtorja Kriss80 Elektryczny SP6HAX](https://github.com/Kriss80/uv-k1-cb/tree/4e84d590d1603a96eff0e5187bd8a9376368d920) pod [licenco Apache 2.0](../LICENSE).
