/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de PANELES. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "La app cambia la cara de la radio. Hay cuatro apps, una por estilo.\n`PANEL Y`: los dos VFO, uno al lado del otro.\n`PANEL K`: medidor de aguja y cascada.\n`PANEL X`: dos medidores y frecuencia grande.\n`PANEL I`: dos VFO, medidores de barras y las teclas del espectro.\n"
    "`MENU` (estilo `K`) y `FUNC` (los demás) llevan a todo lo demás.\nEn `AJUSTES` eliges si ves uno o dos VFO.\nCon uno, la frecuencia o el filtro son más grandes. Con `SPLIT` siempre salen los dos.\nLos botones y los mandos de la radio manejan el panel: mira `BOTONES Y MANDOS`.\nPuedes transmitir con el micro o el manipulador. La app no transmite.\n"
    "Mientras transmites, los botones de la pantalla no cambian nada. Las barras de nivel sí.\n"
    "#CERRAR\nAbre `MENU` o `FUNC` y toca `CERRAR`.",
    "The app changes the face of the radio. There are four apps, one for each style.\n`PANEL Y`: the two VFOs, side by side.\n`PANEL K`: needle meter and waterfall.\n`PANEL X`: two meters and a large frequency.\n`PANEL I`: two VFOs, bar meters and the scope keys.\n"
    "`MENU` (style `K`) and `FUNC` (the others) lead to everything else.\nIn `SETTINGS` you choose one or two VFOs.\nWith one, the frequency or the filter is larger. With `SPLIT`, both always show.\nThe buttons and knobs of the radio control the panel: see `BUTTONS AND KNOBS`.\nYou can transmit with the microphone or the key. The app does not transmit.\n"
    "While you transmit, the screen buttons change nothing. The level bars still work.\n"
    "#CLOSE\nOpen `MENU` or `FUNC` and touch `CLOSE`." } },
{ { "BOTONES Y MANDOS", "BUTTONS, KNOBS" }, {
    "`P.AMP`, `NB`, `NR`, `NOTCH` y `VOX`: ponen y quitan lo suyo. Si mantienes `P.AMP`, pones `ATT`. Si mantienes `NB`, `NR` o `NOTCH`, sale su nivel.\n"
    "`MULTI`: gíralo para cambiar el nivel que ves. Apriétalo para pasar al nivel siguiente. Mantenlo apretado para el nivel de referencia del espectro.\n"
    "`MENU` y `FUNCTION`: los menús del panel. Otra vez, o `EXIT`, los cierra.\n`M.SCOPE`: cambia el espectro. Mantenida, sus ajustes.\n`QUICK`: los niveles. Mantenida, la lista de apps.\n"
    "El dial, `TWIN PBT`, `A/B`, `SPLIT`, `RIT`, `V/M` y las flechas de memoria hacen lo mismo que en la radio.",
    "`P.AMP`, `NB`, `NR`, `NOTCH` and `VOX`: turn their function on and off. Hold `P.AMP` for `ATT`. Hold `NB`, `NR` or `NOTCH` for the level.\n"
    "`MULTI`: turn it to change the level that you see. Push it to go to the next level. Hold it for the reference level of the scope.\n"
    "`MENU` and `FUNCTION`: the menus of the panel. Again, or `EXIT`, closes them.\n`M.SCOPE`: changes the scope. Hold it for its settings.\n`QUICK`: the levels. Hold it for the app list.\n"
    "The dial, `TWIN PBT`, `A/B`, `SPLIT`, `RIT`, `V/M` and the memory arrows work as on the radio." } },
{ { "FRECUENCIA", "FREQUENCY" }, {
    "Toca la mitad de arriba de una cifra: sube. Toca la mitad de abajo: baja.\nSi mantienes el dedo, sigue.\n"
    "Toca el espectro para ir a esa señal.\nToca la frecuencia pequeña para cambiar entre el VFO A y el B.\n"
    "`BANDA` va a la última frecuencia que usaste en esa banda.\n"
    "#TECLEAR\nToca `BANDA`, `TECLEAR`. En los estilos `Y`, `X` e `I` también vale tocar los Hz.\n Escribe `7.074` o `7074`. Toca `IR`.\n`PASO` cambia lo que avanza el dial.\n"
    "#BLOQUEO\nEstá en `AJUSTES`. Con el bloqueo puesto, el dedo no cambia la frecuencia.",
    "Touch the top half of a digit: it goes up. Touch the bottom half: it goes down.\nHold your finger to continue.\n"
    "Touch the scope to go to that signal.\nTouch the small frequency to change between VFO A and VFO B.\n"
    "`BAND` goes to the last frequency that you used on that band.\n"
    "#KEYPAD\nTouch `BAND`, `KEYPAD`. In styles `Y`, `X` and `I` you can also touch the Hz.\n Type `7.074` or `7074`. Touch `GO`.\n`STEP` changes how far the dial moves.\n"
    "#LOCK\nIt is in `SETTINGS`. With the lock on, your finger does not change the frequency." } },
{ { "RECEPCION", "RECEIVE" }, {
    "En el estilo `K`, los botones de la derecha cambian con cada toque.\nEn el `X` y en el `Y` con un VFO, toca una casilla y elige en la ventana. `NB` y `DNR` se ponen y se quitan con un toque.\nEn el `Y` con dos VFO, toca la fila de lo que está puesto.\nEn el `I`, toca la casilla: `AGC` y `NOTCH` abren una ventana; las demás cambian con cada toque.\n"
    "Toca el modo para cambiarlo. Ahí están también `DATA` y el filtro. En FM el ancho es fijo.\n"
    "#EL FILTRO\nEn los estilos `Y` y `X`, toca su dibujo. En el `I`, toca `FIL`.\n`SHIFT` lo mueve. `WIDTH` lo estrecha. `NOTCH` quita un pitido. `INNER` mueve un solo borde.\n"
    "#RECEPCION\n`PBT INTERIOR` y `EXTERIOR`: mueven los bordes del filtro. El dibujo enseña lo que queda. `PBT A 0` lo quita.\n"
    "`NOTCH`: automático o manual. Con el manual, la barra lo coloca.\n`T. AGC`: lo que tarda en recuperarse.\n`FILTRO`: `SHARP` corta más; `SOFT` suena más suave.\n`TWIN PK`: realza los dos tonos de RTTY.\n`IP+`: ayuda con señales vecinas fuertes.\n"
    "#ECUALIZADOR\nGraves y agudos al oír y al hablar. Cada modo guarda los suyos. En CW y RTTY solo hay cortes.",
    "In style `K`, the buttons on the right change with each touch.\nIn `X`, and in `Y` with one VFO, touch a cell and choose in the window. `NB` and `DNR` turn on and off with one touch.\nIn `Y` with two VFOs, touch the row that shows what is on.\nIn `I`, touch the cell: `AGC` and `NOTCH` open a window; the others change with each touch.\n"
    "Touch the mode to change it. `DATA` and the filter are there too. In FM the width is fixed.\n"
    "#THE FILTER\nIn styles `Y` and `X`, touch its picture. In `I`, touch `FIL`.\n`SHIFT` moves it. `WIDTH` makes it narrower. `NOTCH` removes a whistle. `INNER` moves only one edge.\n"
    "#RECEIVE\n`PBT INNER` and `OUTER`: move the filter edges. The picture shows what is left. `CLEAR PBT` removes it.\n"
    "`NOTCH`: automatic or manual. With manual, the bar moves it.\n`AGC TIME`: the recovery time.\n`FILTER`: `SHARP` cuts more; `SOFT` sounds smoother.\n`TWIN PK`: raises the two RTTY tones.\n`IP+`: helps with strong signals near you.\n"
    "#EQUALIZER\nBass and treble for receive and transmit. Each mode keeps its own. CW and RTTY only have the cuts." } },
{ { "TRANSMISION Y CW", "TRANSMIT, CW" }, {
    "#TRANSMISION\nCompresor, ancho de transmisión, monitor, `VOX` y acoplador. Las barras ajustan sus niveles.\n"
    "Para sintonizar el acoplador, mantén la tecla `TUNER` de la radio.\n"
    "Ajusta el micro para que el ALC no pase a rojo.\n"
    "#SONIDO AL HABLAR\nToca `SONIDO` en la hoja de transmisión.\n`WIDE`, `MID` y `NAR`: el ancho de tu voz. `CORTA BAJO` y `CORTA SOBRE` cambian los cortes del que está puesto. Solo en SSB.\n`ESSB`: de 100 a 2900 Hz y sin compresor. Es lo más ancho que da la radio.\n`GRAVES`, `AGUDOS`, `MICRO` y `COMPRESOR`: arrastra la barra.\n"
    "#CW\nVelocidad, tono, retardo y tipo de `BK-IN`, y potencia.\n"
    "#FM Y TONOS\n`TONO TX`: manda el tono que piden los repetidores.\n`TSQL`: solo abre con ese tono.",
    "#TRANSMIT\nCompressor, transmit width, monitor, `VOX` and tuner. The bars set their levels.\n"
    "To tune, hold the radio's `TUNER` key.\n"
    "Set the microphone so that the ALC does not go into the red.\n"
    "#TRANSMIT AUDIO\nTouch `AUDIO` on the transmit sheet.\n`WIDE`, `MID` and `NAR`: the width of your voice. `CUT BELOW` and `CUT ABOVE` change the edges of the one in use. Only in SSB.\n`ESSB`: 100 to 2900 Hz, no compressor. It is the widest that the radio has.\n`BASS`, `TREBLE`, `MIC GAIN` and `COMP LEVEL`: drag the bar.\n"
    "#CW\nSpeed, pitch, `BK-IN` type and delay, and power.\n"
    "#FM, TONES\n`TX TONE`: sends the tone that repeaters need.\n`TSQL`: opens only with that tone." } },
{ { "SPLIT Y RIT", "SPLIT AND RIT" }, {
    "`SPLIT`: transmite en el otro VFO.\n`+1`, `+5` y `-5 kHz`: ponen el otro VFO a esa distancia y activan `SPLIT`.\n`A/B` cambia de VFO. `A=B` copia la frecuencia.\n"
    "`RIT`: mueve solo la recepción.\n`XIT`: mueve solo la transmisión.\n`-` y `+` cambian los dos. `A CERO` los quita.\nAbajo ves dónde recibes y dónde transmites.",
    "`SPLIT`: transmits on the other VFO.\n`+1`, `+5` and `-5 kHz`: set the other VFO at that distance and turn `SPLIT` on.\n`A/B` changes the VFO. `A=B` copies the frequency.\n"
    "`RIT`: moves only the receiver.\n`XIT`: moves only the transmitter.\n`-` and `+` change both. `CLEAR` sets them to zero.\nBelow you see where you receive and where you transmit." } },
{ { "MEMORIAS, BARRIDO", "MEMORIES, SCAN" }, {
    "Toca una memoria para ir a ella. `VFO` vuelve. `M > VFO` la copia al VFO.\n"
    "#GUARDAR\nToca `GUARDAR` y el sitio. Si está ocupado, la app pide otro toque.\n"
    "#BARRIDO\nSube el `SQUELCH` hasta que calle.\n`P1 A P2`: entre las memorias `P1` y `P2`. Están en la última página.\n`CERCA`: a los dos lados de donde estás. Elige cuánto.\n`MEMORIAS`: solo las guardadas.\n"
    "`SEGUIR`: tras una señal, continúa. `QUEDARSE`: se para en ella.\nPara terminar, toca `PARAR` o mueve el dial.",
    "Touch a memory to go to it. `VFO` goes back. `M > VFO` copies it to the VFO.\n"
    "#SAVE\nTouch `SAVE` and the place. If it is in use, the app asks for another touch.\n"
    "#SCAN\nTurn the `SQUELCH` up until the noise stops.\n`P1 TO P2`: between memories `P1` and `P2`. They are on the last page.\n`AROUND`: to both sides of your frequency. Choose the span.\n`MEMORIES`: only the saved ones.\n"
    "`RESUME`: continues after a signal. `STAY`: stops on it.\nTo end, touch `STOP` or turn the dial." } },
{ { "ESPECTRO", "SCOPE" }, {
    "Al abrir, la app enciende el espectro de la radio. Al cerrar, lo deja como estaba.\nToca `SPAN` para cambiarlo. Los números son el ancho a cada lado.\n`3D` (estilos `Y` y `X`): en relieve, o curva y cascada.\n`CASCADA` (estilo `K`): la pone o la quita.\n`EXPAND` (estilo `X`) y `EXTEND` (estilo `K`, con `MORE`): el espectro, más grande.\n`MULTI`: enseña el sonido, su onda y sus tonos. Toca cada dibujo para cambiar su escala.\n"
    "#TECLAS DEL ESTILO I\n`CENT` y `HOLD`: seguir al dial y congelar. `AUDIO`: la onda y los tonos. `DUAL`: uno o dos VFO. `EXPD`: el espectro, más grande.\n#SEÑALES\n`GAIN`, o `SEÑALES` en `MAS`: agranda las señales por 2 o por 4. El ruido se queda donde está. Es solo el dibujo.\n"
    "`CENTER` o `FIJO`: sigue al dial o se queda en la banda.\n`CONGELAR`: lo para.\n`NIVEL DE REFERENCIA`: sube o baja la señal en el dibujo.\n"
    "`MAS`: velocidad, detalle, centro, bordes y si se ve al transmitir.\nLa zona clara es lo que deja pasar el filtro.",
    "The app turns the radio's scope on when it opens. When it closes, it puts the scope back as it was.\nTouch `SPAN` to change it. The numbers are the span to each side.\n`3D` (styles `Y` and `X`): relief, or trace and waterfall.\n`WATERF.` (style `K`): turns it on or off.\n`EXPAND` (style `X`) and `EXTEND` (style `K`, with `MORE`): a larger scope.\n`MULTI`: shows the audio, its wave and its tones. Touch each picture to change its scale.\n"
    "#STYLE I KEYS\n`CENT` and `HOLD`: follow the dial, and stop the scope. `AUDIO`: the wave and the tones. `DUAL`: one or two VFOs. `EXPD`: a larger scope.\n#SIGNALS\n`GAIN`, or `SIGNALS` in `MORE`: makes the signals 2 or 4 times higher. The noise stays where it is. Only the picture changes.\n"
    "`CENTER` or `FIX`: follows the dial or stays on the band.\n`HOLD`: stops it.\n`REFERENCE LEVEL`: raises or lowers the signal in the picture.\n"
    "`MORE`: speed, detail, center, edges and show on transmit.\nThe light area is what the filter lets through." } },
{ { "MEDIDORES, RADIO", "METERS, RADIO" }, {
    "Toca el medidor de señal para verlos todos: potencia, `SWR`, ALC, compresión, corriente y tensión.\nEn el `Y`, el `X` y el `I` eliges la segunda escala: toca el medidor de la derecha.\n`dBm`: en `FUNC` o en `ESPECTRO`, `MAS`, toca `MEDIDOR S`. En el `I`, toca el medidor S. Es aproximado: sale del medidor de la radio.\n`OVF` en rojo: entra demasiada señal. Pon `ATT` o quita el preamplificador.\n"
    "#VER LA RADIO\nMantén pulsada la tecla `MENU` de la radio.\nPara volver, toca `PANEL`, arriba.\n"
    "Ahí están la temperatura, las memorias de voz y de CW, los mensajes de RTTY y el menú `SET`.",
    "Touch the signal meter to see them all: power, SWR, ALC, compression, current and voltage.\nIn `Y`, `X` and `I` you choose the second scale: touch the meter on the right.\n`dBm`: in `FUNC`, or in `SCOPE`, `MORE`, touch `S METER`. In `I`, touch the S meter. It is approximate: it comes from the meter of the radio.\n`OVF` in red: too much signal comes in. Turn `ATT` on or the preamplifier off.\n"
    "#SEE THE RADIO\nHold the radio's `MENU` key.\nTo go back, touch `PANEL` at the top.\n"
    "There you find the temperature, the voice and CW memories, the RTTY messages and the `SET` menu." } },
{ { "VENTANAS Y FUNC", "WINDOWS, FUNC" }, {
    "Muchas teclas abren una ventana encima del espectro.\nToca una opción: se aplica y la ventana se cierra.\nPara cerrarla sin cambiar nada, toca fuera o pulsa `EXIT`.\n"
    "#FUNC (Y, X, I)\nTodas las funciones de la radio, con su valor. Son tres páginas. `SIGUE` pasa a la siguiente.\nLas que están puestas llevan marco.\n"
    "Si tocas un nivel, sale su ventana con `-` y `+`. También puedes arrastrar la barra.\nEse nivel se queda en la casilla naranja, para volver a él con un toque.\n"
    "#PANTALLA (ESTILO Y)\nCada toque cambia: dos VFO a los lados, dos en alto o uno solo.\n"
    "#MORE (ESTILO K)\nCambia las teclas de abajo.",
    "Many keys open a window over the scope.\nTouch an option: it applies, and the window closes.\nTo close it with no change, touch outside it or press `EXIT`.\n"
    "#FUNC (Y, X, I)\nAll the radio functions, with their values. There are three pages. `FWD` goes to the next one.\nThe functions that are on have a frame.\n"
    "When you touch a level, its window opens with `-` and `+`. You can also drag the bar.\nThat level stays in the orange box, so one touch brings it back.\n"
    "#DISP (STYLE Y)\nEach touch changes the screen: two VFOs side by side, two up and down, or only one.\n"
    "#MORE (STYLE K)\nChanges the bottom keys." } },
{ { 0 }, { 0 } } };
