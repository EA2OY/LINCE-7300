/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de CW, RTTY, PSK y Olivia. Ver comun/ayuda.h */
#include "../../comun/ayuda_comun.h"
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "1. Toca el botón de la izquierda y elige el modo.\n2. Abre `MENU`, `BANDA` y toca una banda. La app pone la frecuencia y el modo de la radio.\nLa radio va sola al abrir la app y al elegir modo. Se quita en `BANDA`.\n"
    "3. El texto recibido sale en la pantalla. También se guarda en la SD.\n4. Las flechas muestran el texto anterior.\n"
    "`MENU`, `BORRAR TEXTO` limpia la pantalla. No borra el archivo.",
    "1. Touch the left button and choose the mode.\n2. Open `MENU`, `BAND` and touch a band. The app sets the frequency and the radio's mode.\nThe radio tunes itself when you open the app or choose a mode. Turn it off in `BAND`.\n"
    "3. The received text appears on the screen. It is also saved on the SD card.\n4. The arrows show earlier text.\n"
    "`MENU`, `CLEAR TEXT` clears the screen. It does not delete the file." } },
{ { "VARIAS ESTACIONES", "SEVERAL STATIONS" }, {
    "En CW, RTTY y PSK la app lee hasta seis estaciones a la vez.\n#LA LISTA\nEn CW sale siempre. En RTTY y PSK, toca los `Hz` de arriba.\n"
    "Cada fila es una estación: tono, velocidad y texto. En gris, la que ha callado.\n#ELEGIR UNA\nEn RTTY y PSK, toca su texto.\n"
    "#CENTRARLA\nToca sus `Hz`. La app mueve el dial y deja la señal en el centro del filtro.",
    "In CW, RTTY and PSK the app reads up to six stations at once.\n#THE LIST\nIn CW it is always there. In RTTY and PSK, touch the `Hz` at the top.\n"
    "Each row is a station: tone, speed and text. A silent station is grey.\n#CHOOSE ONE\nIn RTTY and PSK, touch its text.\n"
    "#CENTER IT\nTouch its `Hz`. The app moves the dial and puts the signal in the center of the filter." } },
{ { "CONTESTAR", "ANSWERING" }, {
    "1. Toca un indicativo en el texto recibido.\n2. Salen los textos preparados para esa estación. Toca uno.\n3. Cambia lo que quieras con el teclado.\n4. Toca `ENVIAR`.\n"
    "Para escribir sin textos, toca `TX`. Caben 240 letras.\n`PARA` corta la transmisión.\nRTTY, PSK y Olivia salen en el tono de la última estación oída.",
    "1. Touch a callsign in the received text.\n2. The texts for that station appear. Touch one.\n3. Change it with the keyboard if you want.\n4. Touch `SEND`.\n"
    "To type without texts, touch `TX`. The limit is 240 letters.\n`STOP` ends the transmission.\nRTTY, PSK and Olivia use the tone of the last station heard." } },
{ { "TRANSMITIR CW", "SENDING CW" }, {
    "1. Pon la radio en `CW`.\n2. Pon `BK-IN`.\n3. Toca `TX`, escribe y toca `ENVIAR`.\nLa radio manipula a la velocidad de `KEY SPEED`.\n"
    "`PON CW Y BK-IN`: falta uno de los dos.\nPara recibir CW, la radio puede estar en `CW` o en `USB`.",
    "1. Set the radio to `CW`.\n2. Turn `BK-IN` on.\n3. Touch `TX`, type and touch `SEND`.\nThe radio keys at the `KEY SPEED` that you have set.\n"
    "`SET CW + BK-IN`: one of them is missing.\nTo receive CW, the radio can be in `CW` or `USB`." } },
{ { "RTTY, PSK, OLIVIA", "RTTY, PSK, OLIVIA" }, {
    AY_AJUSTE_ES "En RTTY usa `USB`, no el modo RTTY de la radio. La app transmite AFSK.\nEn PSK el ALC no debe moverse. Con ALC la señal se ensancha.\n"
    "#MODOS\nRTTY: 45,45 baudios y 170 Hz.\nPSK: PSK31 y PSK63.\nOlivia y Contestia: elige los mismos tonos y ancho que la otra estación.\n" AY_VOZ_ES AY_AVISOS_ES,
    AY_AJUSTE_EN "For RTTY use `USB`, not the RTTY mode of the radio. The app sends AFSK.\nIn PSK the ALC must not move. With ALC the signal becomes wide.\n"
    "#MODES\nRTTY: 45.45 baud and 170 Hz.\nPSK: PSK31 and PSK63.\nOlivia and Contestia: use the same tones and width as the other station.\n" AY_VOZ_EN AY_AVISOS_EN } },
{ { "RSID", "RSID" }, {
    "RSID es un aviso corto antes de una transmisión. Dice el modo y el tono. Lo usa fldigi.\nToca `RSID` en `MENU`:\n`NO`: no lo usa.\n"
    "`OIR`: al oírlo, la app pasa a ese modo y a ese tono.\n`OIR Y TX`: además lo envía antes de tus transmisiones. En CW no se envía.",
    "RSID is a short signal before a transmission. It tells the mode and the tone. fldigi uses it.\nTouch `RSID` in `MENU`:\n`OFF`: not used.\n"
    "`RX`: when it is heard, the app changes to that mode and tone.\n`RX + TX`: the app also sends it before your transmissions. Not in CW." } },
AY_TEXTOS,
AY_PANTALLA,
{ { "ARCHIVOS", "FILES" }, {
    "Están en la carpeta IC-7300 de la SD.\n`CW.TXT`, `RTTY.TXT`, `PSK.TXT` y `OLIVIA.TXT`: el texto recibido.\n`TEXTOS.TXT`: tus textos preparados. Bórralo para volver a los de fábrica.\n`LINCELOG.ADI`: el log.",
    "They are in the IC-7300 folder of the SD card.\n`CW.TXT`, `RTTY.TXT`, `PSK.TXT` and `OLIVIA.TXT`: the received text.\n`TEXTOS.TXT`: your ready texts. Delete it to restore the originals.\n`LINCELOG.ADI`: the log." } },
{ { 0 }, { 0 } } };
