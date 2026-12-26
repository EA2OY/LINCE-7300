/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: los temas de ayuda que son iguales en varias apps. Ver ayuda.h */
#define AY_PANTALLA { { "PANTALLA E IDIOMA", "SCREEN, LANGUAGE" }, { \
    "Abre `MENU`, `IDIOMA / LANGUAGE`.\n" \
    "#PANTALLA GRANDE\nCaben 13 líneas en vez de 5. La frecuencia sale arriba, en pequeño. El dial funciona igual.\n" \
    "Para volver a la normal, toca la línea de arriba.\nAl transmitir sale la normal, para ver los medidores.\n" \
    "#TEXTO VERDE\nPone el texto en verde sobre negro.", \
    "Open `MENU`, `IDIOMA / LANGUAGE`.\n" \
    "#BIG SCREEN\nIt shows 13 lines instead of 5. The frequency is at the top, in small digits. The dial works as usual.\n" \
    "To go back, touch the top line.\nThe normal screen returns while you transmit, so that you can see the meters.\n" \
    "#GREEN TEXT\nIt shows the text in green on black." } }

#define AY_AVISOS_ES \
    "#AVISOS\n`TX NO PERMITIDA`: la radio no deja transmitir en esa frecuencia.\n`RADIO OCUPADA`: cierra los menús de la radio.\n" \
    "`TX CORTADA`: la radio paró la transmisión.\n`SD: NO PUEDO TX`: falta la SD, está llena o está protegida."
#define AY_AVISOS_EN \
    "#MESSAGES\n`TX NOT ALLOWED`: the radio cannot transmit on that frequency.\n`RADIO BUSY`: close the radio's menus.\n" \
    "`TX STOPPED`: the radio stopped the transmission.\n`SD: CANNOT TX`: the SD card is missing, full or locked."

#define AY_AJUSTE_ES \
    "#LA RADIO\nDeja el modo que pone `BANDA`. Quita `COMP`. Pon `TBW` ancho.\nEmpieza con la mitad de la potencia o menos. Baja más si el ALC se mueve.\nMira la temperatura en las transmisiones largas.\n"
#define AY_AJUSTE_EN \
    "#THE RADIO\nKeep the mode that `BAND` sets. Turn `COMP` off. Set `TBW` to wide.\nStart at half power or less. Lower it if the ALC moves.\nWatch the temperature on long transmissions.\n"

#define AY_VOZ_ES \
    "#LA MEMORIA DE VOZ\nLa app usa una memoria de voz vacía. Si no hay, aparta la T8 y la devuelve al cerrar la app.\n" \
    "`PREPARA SD`: la app escribe un archivo en la SD. Espera.\n"
#define AY_VOZ_EN \
    "#THE VOICE MEMORY\nThe app uses an empty voice memory. If there is none, it moves T8 away and puts it back when you close the app.\n" \
    "`PREPARING SD`: the app writes a file to the SD card. Wait.\n"

#define AY_RADIO { { "RADIO Y AVISOS", "RADIO, MESSAGES" }, { AY_AJUSTE_ES AY_VOZ_ES AY_AVISOS_ES, AY_AJUSTE_EN AY_VOZ_EN AY_AVISOS_EN } }

#define AY_TEXTOS { { "TEXTOS PREPARADOS", "READY TEXTS" }, { \
    "En el teclado, toca `TEXTOS`. Hay doce.\nToca uno y se escribe con los datos puestos. No se transmite hasta que tocas `ENVIAR`.\n" \
    "#CAMBIAR UN TEXTO\nToca `TEXTOS`, `CAMBIAR` y el texto.\nTambién puedes editar el archivo de textos de la SD en el ordenador.\n" \
    "#MARCAS\n`<MYCALL>` tu indicativo\n`<MYNAME>` tu nombre\n`<MYQTH>` tu población\n`<MYLOC>` tu locator\n`<CALL>` su indicativo\n`<NAME>` su nombre\n`<RST>` informe que le das\n`<NR>` tu número de concurso\n" \
    "#OTROS BOTONES\n`ULTIMO` escribe lo último que enviaste.\n`CQ REP` llama, espera y vuelve a llamar. Tú eliges la espera y las veces. Para con `PARA`.", \
    "On the keyboard, touch `TEXTS`. There are twelve.\nTouch one. The app writes it with the data filled in. Nothing is sent until you touch `SEND`.\n" \
    "#CHANGE A TEXT\nTouch `TEXTS`, `CHANGE` and the text.\nYou can also edit the text file of the SD card on a computer.\n" \
    "#MARKS\n`<MYCALL>` your callsign\n`<MYNAME>` your name\n`<MYQTH>` your town\n`<MYLOC>` your grid\n`<CALL>` other callsign\n`<NAME>` other name\n`<RST>` report you give\n`<NR>` your contest number\n" \
    "#OTHER BUTTONS\n`LAST` writes your last message.\n`CQ REP` calls, waits and calls again. You choose the wait and the count. Touch `STOP` to end." } }, \
    { { "DATOS Y LOG", "DATA AND LOG" }, { \
    "En el teclado, toca `DATOS`. Ahí están los datos del contacto: indicativo, nombre, informes y números.\n" \
    "Toca un dato para cambiarlo.\n`APUNTAR` guarda el contacto en `LINCELOG.ADI`. Ese archivo vale para los programas de log.\n" \
    "La hora se guarda en UTC. Pon la diferencia en la app FT8: `AJUSTES`, `HORA - UTC`. En la península: 1 en invierno, 2 en verano.\n" \
    "`MI NUMERO` sube uno con cada contacto que apuntas.", \
    "On the keyboard, touch `DATA`. It shows the contact: callsign, name, reports and numbers.\n" \
    "Touch an item to change it.\n`LOG IT` saves the contact in `LINCELOG.ADI`. Log programs can read that file.\n" \
    "The time is saved in UTC. Set the difference in the FT8 app: `SETTINGS`, `UTC OFFSET`.\n" \
    "Your contest number goes up by one with each contact that you log." } }
