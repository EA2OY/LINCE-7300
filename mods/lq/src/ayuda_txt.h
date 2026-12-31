/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de LQ. Ver comun/ayuda.h */
#include "../../comun/ayuda_comun.h"
const Ay_Tema ay_temas[] = {
{ { "EL MODO LQ", "WHAT LQ IS" }, {
    "LQ es un modo nuevo de Luis Quesada, HB9IPH. Suena como FT8, pero un programa de FT8 no lo lee.\n"
    "Cada contacto usa menos mensajes. El primero que manda quien contesta lleva ya el informe:\n"
    "`CQ EA1ABC IN73`\n`EA1ABC EA2XYZ IN91 -03`\n`EA2XYZ EA1ABC R+05`\n`EA1ABC EA2XYZ 73`\n"
    "La página del modo es lq8.org. Está en pruebas: puede cambiar.\n`LQ16` es el más lento. Oye señales 3 dB más débiles que `LQ8`.",
    "LQ is a new mode by Luis Quesada, HB9IPH. It sounds like FT8, but an FT8 program does not read it.\n"
    "Each contact uses fewer messages. The first one from the answering station has the report:\n"
    "`CQ EA1ABC IN73`\n`EA1ABC EA2XYZ IN91 -03`\n`EA2XYZ EA1ABC R+05`\n`EA1ABC EA2XYZ 73`\n"
    "The page of the mode is lq8.org. It is experimental: it can change.\n`LQ16` is the slowest. It hears signals 3 dB weaker than `LQ8`." } },
{ { "EMPEZAR", "START HERE" }, {
    "1. Pon la radio en hora.\n2. Abre `MENU`, `BANDA` y toca una banda. La app pone la frecuencia y `USB`.\nLa radio va sola al abrir la app y al elegir modo. Se quita en `BANDA`.\n"
    "3. Espera un turno: 30 s en LQ16, 15 s en LQ8, 7,5 s en LQ4 y 3,75 s en LQ2.\n4. Las estaciones salen en la lista.\n"
    "Toca la lista para verla entera. `VOLVER` la cierra. La app sigue recibiendo.\nEl botón `LQ8` cambia a `LQ4`, `LQ2` y `LQ16`.\n"
    "Para salir: `MENU`, `CERRAR APP`.",
    "1. Set the radio's clock.\n2. Open `MENU`, `BAND` and touch a band. The app sets the frequency and `USB`.\nThe radio tunes itself when you open the app or choose a mode. Turn it off in `BAND`.\n"
    "3. Wait one slot: 30 s in LQ16, 15 s in LQ8, 7.5 s in LQ4 and 3.75 s in LQ2.\n4. The stations appear in the list.\n"
    "Touch the list to see all of it. `BACK` closes it. The app keeps receiving.\nThe `LQ8` button changes to `LQ4`, `LQ2` and `LQ16`.\n"
    "To leave: `MENU`, `CLOSE APP`." } },
{ { "LLAMAR", "CALLING" }, {
    "Pon tu indicativo en `MENU`, `INDICATIVO`. Sin él no se transmite.\n"
    "#LLAMAR A UNA ESTACION\nToca su línea dos veces. La lista espera 6 s para que des el segundo toque.\nLa app hace el contacto y lo apunta en el log.\n"
    "#LLAMAR CQ\nToca `CQ`. La app contesta a quien te llame.\n#PARAR\nToca `PARAR TX`.\n"
    AY_AJUSTE_ES "En `LQ16` transmites 25 s seguidos. Baja la potencia.\nLa app usa la memoria de voz T8 y la devuelve al cerrar.\n" AY_AVISOS_ES,
    "Set your callsign in `MENU`, `CALLSIGN`. The app does not transmit without it.\n"
    "#CALL A STATION\nTouch its line twice. The list waits 6 s for the second touch.\nThe app makes the contact and logs it.\n"
    "#CALL CQ\nTouch `CQ`. The app answers the station that calls you.\n#STOP\nTouch `STOP TX`.\n"
    AY_AJUSTE_EN "In `LQ16` you transmit for 25 s without a stop. Lower the power.\nThe app uses voice memory T8 and puts it back when you close.\n" AY_AVISOS_EN } },
{ { "COLORES Y LISTA", "COLORS AND LIST" }, {
    "Naranja: es para ti.\nRosa: estación vigilada.\nAzul claro: llama CQ.\nGris: ya trabajada en esta banda y modo.\nAmarillo con *: país nuevo.\n"
    "A la derecha salen el país y la distancia.\n#QUE SE VE\n`MENU`, `VER` cambia la lista:\n`TODO`\n`SOLO CQ`\n`CQ NUEVOS`: los que no has trabajado.\n"
    "Lo que es para ti sale siempre.",
    "Orange: it is for you.\nPink: watched station.\nLight blue: calls CQ.\nGrey: worked on this band and mode.\nYellow with *: new country.\n"
    "The country and the distance are on the right.\n#WHAT YOU SEE\n`MENU`, `SHOW` changes the list:\n`ALL`\n`CQ ONLY`\n`NEW CQ`: stations that you have not worked.\n"
    "Messages for you always appear." } },
{ { "AJUSTES", "SETTINGS" }, {
    "Abre `MENU`, `AJUSTES`. `MAS` cambia de página. `GUARDAR` aplica los cambios.\n"
    "`HORA - UTC`: en la península, 1 en invierno y 2 en verano.\n`TONO TX HZ`: tu tono de audio.\n`BUSCAR HUECO`: elige un sitio libre cerca de tu tono.\n"
    "`REINTENTOS`: veces que llama si no contestan.\n`MAXIMO DE TX`: transmisiones seguidas como mucho.\n"
    "`CQ A`: a quién llamas. Vacío es a todos. También `DX`, `EU`, `POTA`, `SOTA`, `TEST`.\n`TURNO DEL CQ`: par, impar o automático.\n"
    "`AJUSTAR HORA`: ver el tema LA HORA.",
    "Open `MENU`, `SETTINGS`. `MORE` changes the page. `SAVE` applies the changes.\n"
    "`UTC OFFSET`: your clock minus UTC, in hours.\n`TX AUDIO HZ`: your audio tone.\n`FIND A FREE SPOT`: uses a free place near your tone.\n"
    "`RETRIES`: calls made when nobody answers.\n`MAX TX`: most transmissions in a row.\n"
    "`CQ TO`: who you call. Empty is everybody. Also `DX`, `EU`, `POTA`, `SOTA`, `TEST`.\n`CQ SLOT`: even, odd or automatic.\n"
    "`TIME SYNC`: see the topic THE CLOCK." } },
{ { "RESPONDER SOLO", "AUTO ANSWER" }, {
    "Está en la tercera página de `AJUSTES`. Se apaga cada vez que abres la app.\n"
    "Contesta a quien te llama y a los CQ que no has trabajado. Prefiere un país nuevo. Después, la señal más fuerte.\n"
    "`DEJARLA TRAS FALLOS`: contactos fallidos antes de dejar a esa estación.\n`CONTESTAR CQ DX`: contesta también a los CQ con destino, como CQ DX.\n"
    "`PARAR TRAS TX`: transmisiones sin que toques la pantalla. Después se apaga.\n"
    "Se apaga también con `PARAR TX` y al cambiar de banda o de modo.\nQuédate delante de la radio. Muchos países no permiten una estación sola.",
    "It is on the third page of `SETTINGS`. It is off each time you open the app.\n"
    "It answers who calls you and each CQ that you have not worked. A new country goes first. Then the strongest signal.\n"
    "`GIVE UP AFTER`: failed contacts before it leaves that station.\n`ANSWER CQ DX`: also answers a CQ with a target, like CQ DX.\n"
    "`STOP AFTER TX`: transmissions without a touch on the screen. Then it turns off.\n"
    "`STOP TX` or a change of band or mode also turns it off.\nStay with the radio. Many countries do not allow an unattended station." } },
{ { "VIGILAR Y OCULTAR", "WATCH AND HIDE" }, {
    "Edita `FT8VIG.TXT` en el ordenador. Está en la carpeta IC-7300 de la SD. Escribe una estación por línea, hasta 100.\n"
    "`EA8ABC`  vigila esa estación\n`EA8*`    vigila ese prefijo\n`-EA8ABC` oculta esa estación\n"
    "Las vigiladas salen en rosa con cualquier filtro. Van primero al responder solo.\nUna oculta sale solo si te llama.\nCierra la app y ábrela para leer el archivo.",
    "Edit `FT8VIG.TXT` on a computer. It is in the IC-7300 folder of the SD card. Write one station per line, up to 100.\n"
    "`EA8ABC`  watches that station\n`EA8*`    watches that prefix\n`-EA8ABC` hides that station\n"
    "Watched stations are pink with any filter. Auto answer takes them first.\nA hidden station appears only if it calls you.\nClose and open the app to read the file." } },
{ { "LA HORA", "THE CLOCK" }, {
    "LQ necesita la hora bien puesta. Pon el reloj de la radio con un segundo de error o menos.\n"
    "Con `AJUSTAR HORA`, la app corrige lo que falta. Compara tres estaciones o más. No toca el reloj de la radio.\n"
    "`DT` es el retraso medio de lo que oyes.\n`ADJ` es lo que la app ha corregido.\n`PON HORA`: tu reloj está mal. Ponlo a mano.\n"
    "En LQ2, empieza un minuto en LQ8 o LQ4. La app guarda la corrección.",
    "LQ needs the right time. Set the radio's clock to within one second.\n"
    "With `TIME SYNC`, the app corrects the rest. It compares three stations or more. It does not change the radio's clock.\n"
    "`DT` is the average delay of what you hear.\n`ADJ` is the correction of the app.\n`SET CLOCK`: your clock is wrong. Set it by hand.\n"
    "Before LQ2, use LQ8 or LQ4 for one minute. The app keeps the correction." } },
{ { "ARCHIVOS", "FILES" }, {
    "Están en la carpeta IC-7300 de la SD.\n`FT8LOG.ADI` tu log, el mismo de la app FT8. Puedes poner ahí el de otro programa: la app sabe así a quién has trabajado.\n"
    "`LQFREQ.TXT` las frecuencias. Se puede editar.\n`FT8VIG.TXT` estaciones vigiladas.\n`LQ.SET` los ajustes.",
    "They are in the IC-7300 folder of the SD card.\n`FT8LOG.ADI` your log, the same as in the FT8 app. You can put the log of another program there: the app then knows who you have worked.\n"
    "`LQFREQ.TXT` the frequencies. You can edit it.\n`FT8VIG.TXT` watched stations.\n`LQ.SET` the settings." } },
{ { "COLOR E IDIOMA", "COLOR, LANGUAGE" }, {
    "Abre `MENU`, `IDIOMA`.\nToca `ENGLISH` o `ESPAÑOL`.\nToca `TEXTO VERDE` para ver el texto en verde sobre negro.",
    "Open `MENU`, `LANGUAGE`.\nTouch `ENGLISH` or `ESPAÑOL`.\nTouch `GREEN TEXT` to see the text in green on black." } },
{ { 0 }, { 0 } } };
