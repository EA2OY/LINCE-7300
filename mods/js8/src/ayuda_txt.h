/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de JS8. Ver comun/ayuda.h */
#include "../../comun/ayuda_comun.h"
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "JS8 envía mensajes de teclado con señales muy débiles. Funciona con JS8Call.\n"
    "1. Pon la radio en hora, con 2 s de error o menos.\n2. Abre `MENU`, `BANDA` y toca una banda.\n3. Deja la velocidad en `NORMAL`. Es la que usa casi todo el mundo.\n4. Espera. Los mensajes salen en la lista.\nLa radio va sola al abrir la app y al elegir modo. Se quita en `BANDA`.\n"
    "La cifra de la izquierda es la señal en dB.",
    "JS8 sends keyboard messages with very weak signals. It works with JS8Call.\n"
    "1. Set the radio's clock to within 2 s.\n2. Open `MENU`, `BAND` and touch a band.\n3. Leave the speed at `NORMAL`. Most stations use it.\n4. Wait. The messages appear in the list.\nThe radio tunes itself when you open the app or choose a mode. Turn it off in `BAND`.\n"
    "The number on the left is the signal in dB." } },
{ { "LEER LA LISTA", "THE LIST" }, {
    "Amarillo: es para ti.\nAzul: lo envías tú.\nGris: aún está llegando.\n`[...]` falta un trozo.\n`[?]` el mensaje tiene algún fallo.\n"
    "Las flechas muestran los mensajes anteriores.\nSolo oyes a quien usa tu misma velocidad.",
    "Yellow: it is for you.\nBlue: you sent it.\nGrey: it is still arriving.\n`[...]` a part is missing.\n`[?]` the message has an error.\n"
    "The arrows show earlier messages.\nYou hear only stations that use your speed." } },
{ { "ESCRIBIR", "WRITING" }, {
    "Toca un mensaje para contestar. El teclado se abre con ese indicativo.\nToca `TX` para escribir a cualquiera.\nEscribe y toca `ENVIAR`.\n"
    "Un mensaje largo usa varios turnos. `TX 2 DE 5` dice por cuál va.\n`PARA` corta la transmisión.\n"
    "#TEXTOS CORTOS\n`CQ` llama a todos.\n`HB` dice que estás en el aire.\n`SNR` le dice a la otra estación cómo llega.\n`73` se despide.",
    "Touch a message to answer it. The keyboard opens with that callsign.\nTouch `TX` to write to anybody.\nType and touch `SEND`.\n"
    "A long message uses several slots. `TX 2 OF 5` tells which one is on the air.\n`STOP` ends the transmission.\n"
    "#SHORT TEXTS\n`CQ` calls everybody.\n`HB` says that you are on the air.\n`SNR` tells the other station its signal.\n`73` says goodbye." } },
{ { "OIDAS Y BUZON", "HEARD, INBOX" }, {
    "Abre `MENU`, `OIDAS Y BUZON`.\n#OIDAS\nCada fila es una estación: señal, tiempo y locator. Toca una para preguntarle.\n"
    "`SNR?` cómo te oye\n`GRID?` dónde está\n`INFO?` qué equipo usa\n`HEARING?` a quién oye\nLos diez primeros botones transmiten al tocarlos.\n"
    "#BUZON\nGuarda los mensajes que te envían con `MSG`. En amarillo, los que no has leído. Toca uno para leerlo.",
    "Open `MENU`, `HEARD, INBOX`.\n#HEARD\nEach row is a station: signal, time and grid. Touch one to ask it something.\n"
    "`SNR?` how it hears you\n`GRID?` where it is\n`INFO?` its equipment\n`HEARING?` who it hears\nThe first ten buttons transmit when you touch them.\n"
    "#INBOX\nIt keeps the messages sent to you with `MSG`. New ones are yellow. Touch one to read it." } },
{ { "CONTESTAR SOLO", "AUTO ANSWER" }, {
    "Toca `AUTO` en la página de oídas.\nLa app contesta a las preguntas que te hacen a ti. No contesta a las llamadas a todos.\n"
    "Se apaga al abrir la app, y también tras una hora sin tocar la pantalla.\nQuédate delante de la radio.",
    "Touch `AUTO` on the heard page.\nThe app answers questions sent to you. It does not answer calls to everybody.\n"
    "It is off when you open the app. It also turns off after one hour without a touch.\nStay with the radio." } },
{ { "TRANSMITIR", "TRANSMITTING" }, {
    AY_AJUSTE_ES AY_VOZ_ES AY_AVISOS_ES "\n`FALTA JS8.BIN`: copia ese archivo en la carpeta IC-7300 de la SD.\n`RELOJ MAL`: pon la radio en hora.\n`NO PUEDO ENVIAR`: JS8 no admite ese texto o tu indicativo.",
    AY_AJUSTE_EN AY_VOZ_EN AY_AVISOS_EN "\n`NO JS8.BIN`: copy that file to the IC-7300 folder of the SD card.\n`CLOCK IS OFF`: set the radio's clock.\n`CANNOT SEND`: JS8 does not accept that text or your callsign." } },
{ { "VELOCIDAD", "SPEED" }, {
    "Toca el botón de la izquierda.\n`NORMAL`: turnos de 15 s.\n`RAPIDO`: 10 s. Pide buena señal.\n`TURBO`: 6 s. Pide muy buena señal.\n`LENTO`: 30 s. Para señales muy débiles.\n"
    "Las dos estaciones deben usar la misma.",
    "Touch the left button.\n`NORMAL`: 15 s slots.\n`FAST`: 10 s. It needs a good signal.\n`TURBO`: 6 s. It needs a very good signal.\n`SLOW`: 30 s. For very weak signals.\n"
    "Both stations must use the same one." } },
AY_TEXTOS,
AY_PANTALLA,
{ { 0 }, { 0 } } };
