# Scrambler 1.1 za F4HWN v7.0.0 Fusion

Samostojna aplikacija v C za **Quansheng UV-K1**. Zvočno inverzijo nastavi na
**OFF** ali na eno od **63 frekvenc od 1000 do 4100 Hz** v korakih po **50 Hz**.
Vsak zagon, tudi po samodejnem nadaljevanju izklopljene postaje, začne na OFF.

## Namestitev

1. Prenesi datoteko [Scrambler.app](Scrambler.app).
2. Postajo z nameščenim **F4HWN v7.0.0 Fusion** priklopi v običajnem načinu
   delovanja. V [UV Studio](https://armel.github.io/uvstudio/#apps) odpri
   **Apps** in namesti lokalno datoteko `Scrambler.app`.
3. Na postaji izberi FM-kanal ali VFO. Pritisni **F + 7**, izberi
   **Scrambler** in pritisni **MENU**.

## Uporaba

- **Levo/desno** spremeni nastavitev. Pridržanje tipke pohitri premikanje.
- **F** preklopi na OFF. V načinu OFF sta sprejem in oddaja brez inverzije.
- **PTT** oddaja na izbranem FM-kanalu ali VFO-ju med držanjem tipke. Aplikacija
  prekine oddajo po največ 60 sekundah. Za ponovni začetek spusti tipko.
- **EXIT** zapre aplikacijo. Fusion obnovi običajni radijski način in izklopi
  inverzijo.

Pri sprejemu vrstica prikazuje **S-meter** (S0–S9+40), med oddajo pa
**MIC**, merilnik mikrofonske amplitude. Merilnik se osvežuje vsakih 50 ms.

Aplikacija uporablja izbrani FM VFO oziroma pomnilniški kanal. Pri sprejemu
odpira zvočnik na podlagi zaznave nosilca (squelch). Sprejemno filtriranje
CTCSS/DCS v aplikaciji ni vključeno. Pri oddaji
uporablja nastavljene oddajne kode in moč VFO-ja ter preverja dovoljenje
za oddajo prek API-ja firmwarea in nastavitev BCL. Obe postaji morata za
razumljiv govor uporabiti isto frekvenco inverzije.

## Prevajanje

```bash
./build.sh
```

Potrebna sta Python 3 in ARM GNU Toolchain (`arm-none-eabi-gcc`,
`arm-none-eabi-objcopy`) ali Clang s podporo cilju `arm-none-eabi`.
Skripta sestavi `Scrambler.app` v mapi projekta. Priloženi binarni datoteki
ustreza gradnja z Apple Clang. Skripta preveri vstopno točko in odsotnost
relokacij pri gradnji s Clangom. Uradni pakirnik doda glavo FAP1 in CRC32.

Mapa `sdk/` vsebuje nespremenjene datoteke iz
[uradnega projekta F4HWN, oznaka v7.0.0](https://github.com/armel/uv-k1-k5v3-firmware-custom/releases/tag/v7.0.0).
Linkerska skripta sledi predlogi aplikacije Resistor iz iste oznake.
Aplikacija uporablja ABI 1, API 4, zahtevano zmožnost BEAM2 za branje VFO-ja
in naslov prekrivnega pomnilnika `0x20000280`.

Preizkus z nadomestnim API-jem je preveril vseh 63 nastavitev, OFF, prehod
čez mejo območja, uporabo PTT ter zavrnitev oddaje pri blokadi in zunaj
načina FM ter preklop med merilnikoma. Preizkus na fizičnem UV-K1 in medsebojna združljivost z IJV
še nista potrjena.
