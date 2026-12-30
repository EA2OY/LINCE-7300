/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de FONIA PRO. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "OÍR OTRA VEZ", "HEAR IT AGAIN" }, {
    "La app guarda siempre el último minuto de lo que se recibe.\n`-10 s` y `-30 s`: oír desde ahí. Mientras se oye, van más atrás.\nToca la onda para oír desde ese punto.\n`OÍR TODO`: el minuto entero.\nEl mando `MULTI` hace lo mismo que `-10 s`.\n"
    "Mientras oyes lo grabado, no oyes la radio. Lo que entra se sigue guardando.\nCon el VOX puesto no suena.",
    "The app always keeps the last minute of the reception.\n`-10 s` and `-30 s`: hear it from there. During playback, they go further back.\nTouch the wave to start from that point.\n`PLAY ALL`: the full minute.\nThe `MULTI` knob does the same as `-10 s`.\n"
    "During playback you do not hear the radio. The app keeps recording.\nThere is no sound with VOX on." } },
{ { "GUARDAR", "SAVE" }, {
    "`GUARDAR` hace un WAV en la carpeta `IC-7300\\CLIPS` de la SD. Elige 10 s, 30 s o el minuto.\nMientras oyes lo grabado, guarda desde ese punto hasta ahora.\nEl nombre lleva la fecha, la hora y los kHz.\nPara oírlo en la radio: app ARCHIVOS.",
    "`SAVE` makes a WAV file in the `IC-7300\\CLIPS` folder of the SD card. Choose 10 s, 30 s or the minute.\nDuring playback, it saves from that point to now.\nThe name has the date, the time and the kHz.\nTo hear it on the radio: FILES app." } },
{ { "MENSAJES DE VOZ", "VOICE MESSAGES" }, {
    "Copia tus WAV en la carpeta `IC-7300\\VOZ` de la SD. Hasta 40, de 40 s como mucho. Valen los de 8 a 48 kHz, 8 o 16 bits.\nLos que grabas con la radio salen también: `RADIO T1` a `RADIO T8`.\n"
    "Toca uno para transmitirlo. Toca la pantalla, o cualquier tecla, para parar.\nHace falta tu indicativo: se pone en la app FT8.\nUsa `USB` o `LSB` sin DATA.",
    "Copy your WAV files to the `IC-7300\\VOZ` folder of the SD card. Up to 40, 40 s maximum. 8 to 48 kHz, 8 or 16 bits.\nThe ones recorded with the radio are here too: `RADIO T1` to `RADIO T8`.\n"
    "Touch one to transmit it. Touch the screen, or push any key, to stop.\nYour callsign is necessary: set it in the FT8 app.\nUse `USB` or `LSB` without DATA." } },
{ { "CQ AUTOMÁTICO", "AUTOMATIC CQ" }, {
    "Toca `REPETIR` y elige la pausa: de 3 a 15 segundos.\nToca un mensaje. Se repite hasta que toques la pantalla, una tecla o el PTT.\nSe para solo a las 100 veces. No dejes la radio sola transmitiendo.",
    "Touch `REPEAT` and choose the pause: 3 to 15 seconds.\nTouch a message. It repeats until you touch the screen, a key or the PTT.\nIt stops after 100 times. Do not leave the radio transmitting alone." } },
{ { "EL NIVEL", "THE LEVEL" }, {
    "Al transmitir salen la potencia, el ALC y la ROE.\nSi el ALC pone `ALTO`, baja `NIVEL`. Si sale poca potencia, súbelo.",
    "During transmission you see the power, the ALC and the SWR.\nIf the ALC says `HIGH`, decrease `LEVEL`. If the power is low, increase it." } },
{ { 0 }, { 0 } } };
