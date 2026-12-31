/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de JTTY. Ver comun/ayuda.h */
#include "../../comun/ayuda_comun.h"
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "JTTY envía texto de teclado con señales débiles. Es un modo nuevo de WSJT-X y aún puede cambiar.\n"
    "1. Abre `MENU`, `BANDA` y toca una banda. La app pone `USB`.\n2. Espera. El texto sale en la lista.\nNo necesita la radio en hora.\nLa radio va sola al abrir la app y al elegir modo. Se quita en `BANDA`.\n"
    "14090 y 7090 kHz son las frecuencias de WSJT-X. Las demás las propone LINCE.",
    "JTTY sends keyboard text with weak signals. It is a new WSJT-X mode and it can still change.\n"
    "1. Open `MENU`, `BAND` and touch a band. The app sets `USB`.\n2. Wait. The text appears in the list.\nIt does not need the radio's clock.\nThe radio tunes itself when you open the app or choose a mode. Turn it off in `BAND`.\n"
    "14090 and 7090 kHz are the WSJT-X frequencies. LINCE suggests the others." } },
{ { "LEER LA LISTA", "THE LIST" }, {
    "Amarillo: es para ti.\nAzul: lo envías tú.\nLa cifra de la izquierda es la señal en dB.\nLas flechas muestran el texto anterior.\n"
    "#QUE SE VE\nToca el botón de la izquierda:\n`TODO`: todas las estaciones.\n`CQ Y PARA MI`: llamadas y lo tuyo.\n`MENU`, `BORRAR LISTA` limpia la pantalla.",
    "Yellow: it is for you.\nBlue: you sent it.\nThe number on the left is the signal in dB.\nThe arrows show earlier text.\n"
    "#WHAT YOU SEE\nTouch the left button:\n`ALL`: all stations.\n`CQ AND MINE`: calls and your messages.\n`MENU`, `CLEAR LIST` clears the screen." } },
{ { "CONTESTAR", "ANSWERING" }, {
    "1. Toca un indicativo de la lista.\n2. Elige un texto preparado.\n3. Toca `ENVIAR`.\nPara escribir otra cosa, toca `TX`. Caben 80 letras.\n"
    "El texto libre va a 5 letras cada 2 s. Los indicativos, CQ y los informes van más rápido.\n`PARA` corta la transmisión.",
    "1. Touch a callsign in the list.\n2. Choose a ready text.\n3. Touch `SEND`.\nTo write something else, touch `TX`. The limit is 80 letters.\n"
    "Free text goes at 5 letters every 2 s. Callsigns, CQ and reports go faster.\n`STOP` ends the transmission." } },
AY_RADIO,
AY_TEXTOS,
AY_PANTALLA,
{ { "ARCHIVOS", "FILES" }, {
    "Están en la carpeta IC-7300 de la SD.\n`JTTY.TXT`: el texto recibido.\n`TEXTJTTY.TXT`: tus textos preparados. Bórralo para volver a los de fábrica.\n`LINCELOG.ADI`: el log.",
    "They are in the IC-7300 folder of the SD card.\n`JTTY.TXT`: the received text.\n`TEXTJTTY.TXT`: your ready texts. Delete it to restore the originals.\n`LINCELOG.ADI`: the log." } },
{ { 0 }, { 0 } } };
