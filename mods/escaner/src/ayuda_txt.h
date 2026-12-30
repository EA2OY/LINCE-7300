/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de ESCANER. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Elige un `RANGO` y toca `BUSCAR`. La app recorre las frecuencias y se queda donde haya señal.\nLa primera pasada mide el ruido de la banda.\n`SALTAR`, o el mando `MULTI`: sigue y no vuelve a esa hasta cerrar la app.\n`EXCLUIR`: no vuelve nunca. Se borran en `MENU`.\n"
    "Si mueves el dial o transmites, la app se para. Toca `SEGUIR`.\nAl cerrar, la radio vuelve a su frecuencia y a su modo.\nEn FM, abre el `SQL` de la radio o ponlo justo en el ruido.",
    "Choose a `RANGE` and touch `SCAN`. The app goes through the frequencies and stays where there is a signal.\nThe first pass measures the noise of the band.\n`SKIP`, or the `MULTI` knob: go on, and do not return to that one until you close the app.\n`LOCK OUT`: never return. Clear them in `MENU`.\n"
    "If you move the dial or transmit, the app pauses. Touch `RESUME`.\nWhen you close it, the radio returns to its frequency and mode.\nIn FM, open the `SQL` of the radio or set it just at the noise." } },
{ { "LOS AJUSTES", "THE SETTINGS" }, {
    "`SOBRE RUIDO`: cuánto más fuerte que el ruido tiene que ser una señal. Con muchas falsas, súbelo.\n`ESPERA`: los segundos que aguanta cuando la señal se va.\n`TOPE`: lo más que se queda en una frecuencia.\n`GRABA`: guarda cada señal en un WAV, en `IC-7300\\SCAN`. Hasta un minuto.",
    "`OVER NOISE`: how much stronger than the noise a signal must be. If there are many false ones, increase it.\n`WAIT`: the seconds it stays after the signal goes away.\n`MAX`: the longest time on one frequency.\n`REC`: saves each signal to a WAV file in `IC-7300\\SCAN`. Up to one minute." } },
{ { "LA PANTALLA", "THE SCREEN" }, {
    "Cada barra es una frecuencia. Verde: ha tenido señal. Marrón: no se mira.\nLa raya roja es el nivel que hace parar.\nToca una barra, o una línea de la lista, para ir allí.\nTodo lo oído queda en `IC-7300\\LOG\\ESCANER.CSV`.",
    "Each bar is a frequency. Green: it had a signal. Brown: not scanned.\nThe red line is the level that stops the scan.\nTouch a bar, or a line of the list, to go there.\nAll that is heard is saved in `IC-7300\\LOG\\ESCANER.CSV`." } },
{ { "TU LISTA", "YOUR LIST" }, {
    "Haz en el PC un archivo de texto, `SCAN.TXT`, y ponlo en la carpeta `IC-7300` de la SD.\nUna frecuencia por línea: los kHz, el modo y un nombre corto.\n`27185 AM CANAL 19`\n`7074 USB FT8`\nTambién vale `Mi rango`: desde, hasta y paso, en kHz. Usa el modo que tenga la radio.",
    "On the PC, make a text file, `SCAN.TXT`, and put it in the `IC-7300` folder of the SD card.\nOne frequency per line: the kHz, the mode and a short name.\n`27185 AM CHAN 19`\n`7074 USB FT8`\nOr use `My range`: from, to and step, in kHz. It uses the mode of the radio." } },
{ { 0 }, { 0 } } };
