/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de ANTENA. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "ANTES DE NADA", "FIRST OF ALL" }, {
    "Esta app TRANSMITE para medir. Solo lo hace si tocas `EMITIR Y MEDIR`.\n"
    "#LA PRIMERA VEZ\n1. Pon la radio en RTTY, con 10 W y una carga artificial.\n2. Abre `OPCIONES`, `MEDIDORES`. Ahí la app no transmite: solo lee.\n3. Transmite tú unos segundos.\n4. Si pone que coincide con la radio, ya puedes medir.\n5. Haz la primera medida también con la carga.\n"
    "#SIEMPRE\nQuita el amplificador.\nMira que la antena esté conectada.\nHace falta tu indicativo. Se pone en `OPCIONES`.",
    "This app TRANSMITS to measure. It does so only if you touch `TRANSMIT, MEASURE`.\n"
    "#THE FIRST TIME\n1. Set the radio to RTTY, with 10 W and a dummy load.\n2. Open `OPTIONS`, `METERS`. There the app does not transmit: it only reads.\n3. Transmit for a few seconds.\n4. If it agrees with the radio, you can measure.\n5. Make the first measurement with the dummy load too.\n"
    "#ALWAYS\nDisconnect the amplifier.\nMake sure that the antenna is connected.\nThe app needs your callsign. Set it in `OPTIONS`." } },
{ { "MEDIR UNA BANDA", "MEASURE A BAND" }, {
    "1. En `BANDA`, toca `BANDA` y elige.\n2. Toca `MEDIR`.\n3. Lee lo que va a hacer y toca `EMITIR Y MEDIR`.\n"
    "La radio manda un tono corto en cada punto. Para parar, toca la pantalla o pulsa `EXIT`.\n"
    "#LA CURVA\nCuanto más abajo, mejor. Verde: menos de 1,5. Rojo: más de 3.\nEl triángulo marca el mínimo.\nUna `x`: ahí había alguien y no se midió.\n"
    "#LAS MARCAS\nArrastra `A` y `B` con el dedo. A la derecha está la ROE de cada una.\n"
    "#TRAMO\n`TODA` mide la banda entera. Con otro valor, mide alrededor de la marca elegida.\n`DIAL` mide donde está el dial.",
    "1. In `BAND`, touch `BAND` and choose.\n2. Touch `MEASURE`.\n3. Read what it is going to do and touch `TRANSMIT, MEASURE`.\n"
    "The radio sends a short tone at each point. To stop, touch the screen or press `EXIT`.\n"
    "#THE CURVE\nLower is better. Green: less than 1.5. Red: more than 3.\nThe triangle shows the minimum.\nAn `x`: someone was there, and it was not measured.\n"
    "#THE MARKERS\nDrag `A` and `B` with your finger. The SWR of each one is on the right.\n"
    "#SPAN\n`WHOLE` measures the whole band. Other values measure around the chosen marker.\n`DIAL` measures where the dial is." } },
{ { "TODAS LAS BANDAS", "ALL THE BANDS" }, {
    "Mide tres puntos en cada banda y enseña el mejor.\nToca `BANDAS` para elegir cuáles.\nToca una columna para ver esa banda entera.\n"
    "Una `x`: había alguien. `NO`: la radio no transmite en esa banda.\nSi una antena no sirve para una banda, saldrá alta. Es normal.\nCon dos puntos seguidos por encima del corte, la medida para. Quita esas bandas y repite.",
    "It measures three points in each band and shows the best one.\nTouch `BANDS` to choose which ones.\nTouch a column to see that band whole.\n"
    "An `x`: someone was there. `NO`: the radio does not transmit on that band.\nIf an antenna does not work on a band, the SWR is high. This is normal.\nWith two points in a row above the limit, it stops. Remove those bands and try again." } },
{ { "AJUSTAR LA ANTENA", "ADJUST THE ANTENNA" }, {
    "1. Mide la banda en `BANDA`.\n2. Abre `AJUSTE`. `FRECUENCIA` elige dónde quieres el mínimo.\n3. La app dice cuánto alargar o acortar.\n4. Corta menos de lo que dice, y mide otra vez.\n"
    "La cuenta es para un hilo recto y despejado. Con bobinas o trampas no vale.\n"
    "#ROE EN GRANDE\n`MEDIR` da un golpe tras otro, 40 como mucho. Sirve para tocar el acoplador o un condensador.\n"
    "No toques la antena mientras emite.",
    "1. Measure the band in `BAND`.\n2. Open `ADJUST`. `FREQUENCY` chooses where you want the minimum.\n3. The app shows how much to lengthen or shorten.\n4. Cut less than it says, and measure again.\n"
    "The sum is for a straight wire in the clear. It is not valid with coils or traps.\n"
    "#LARGE SWR\n`MEASURE` sends one burst after another, 40 at most. Use it to adjust a tuner or a capacitor.\n"
    "Do not touch the antenna while it transmits." } },
{ { "CUIDAR LA RADIO", "CARE FOR THE RADIO" }, {
    "La app mide con 10 W. Puedes poner 5, 20 o 30.\nEl primer punto va siempre con 5 W. Si la ROE pasa de 3, no usa más de 10.\n"
    "Cada tono dura menos de un segundo. Luego descansa el doble.\n"
    "#PARA SOLA\nSi la ROE pasa del corte dos veces seguidas.\nSi no sale potencia, o sale de más.\nSi la radio se calienta.\nSi tocas el micro.\n"
    "#AL ACABAR\nVuelven la potencia, el modo, la frecuencia, `SPLIT` y el acoplador.\nSi se va la luz a medias, abre la app otra vez: los devuelve.",
    "The app measures with 10 W. You can set 5, 20 or 30.\nThe first point always uses 5 W. If the SWR is above 3, it does not use more than 10.\n"
    "Each tone is shorter than one second. Then it rests twice as long.\n"
    "#IT STOPS BY ITSELF\nIf the SWR is above the limit twice in a row.\nIf no power comes out, or too much.\nIf the radio gets hot.\nIf you use the microphone.\n"
    "#AT THE END\nPower, mode, frequency, `SPLIT` and tuner go back.\nIf the power fails, open the app again: it restores them." } },
{ { "OPCIONES", "OPTIONS" }, {
    "`CORTA CON ROE`: 3, 5 o 10. Con `NO`, mide con 10 W como mucho.\n"
    "`ESCUCHA ANTES`: si la señal pasa de S9, salta ese punto.\n"
    "`ACOPLADOR`: con `QUITAR` se mide la antena sola. Con `DEJAR`, el conjunto.\n"
    "`ANTENA`: para saber cuánto alargar o acortar.\n"
    "`MEDIDORES`: comprueba que la app lee lo mismo que la radio. `GUARDAR EN LA SD` escribe `ANTSONDA.CSV`.",
    "`STOP AT SWR`: 3, 5 or 10. With `NO`, it uses 10 W at most.\n"
    "`LISTEN FIRST`: if the signal is above S9, it skips that point.\n"
    "`TUNER`: with `BYPASS` you measure the antenna alone. With `KEEP`, all together.\n"
    "`ANTENNA`: to know how much to lengthen or shorten.\n"
    "`METERS`: checks that the app reads the same as the radio. `SAVE TO THE SD` writes `ANTSONDA.CSV`." } },
{ { "GUARDAR, COMPARAR", "SAVE, COMPARE" }, {
    "En `TARJETA` hay ocho sitios.\n`GUARDAR` escribe la última curva. `VER` la trae.\n`COMPARAR` la pone en gris debajo de la de ahora.\n"
    "Son archivos `ANTENA1.CSV` a `ANTENA8.CSV`. Se abren con una hoja de cálculo.",
    "`CARD` has eight places.\n`SAVE` writes the last curve. `VIEW` brings it back.\n`COMPARE` shows it in grey under the present one.\n"
    "They are files `ANTENA1.CSV` to `ANTENA8.CSV`. A spreadsheet opens them." } },
{ { "LO QUE NO MIDE", "WHAT IT CANNOT DO" }, {
    "La radio sabe cuánta potencia vuelve, pero no la fase.\nPor eso no hay resistencia, reactancia ni carta de Smith.\nTampoco mide el largo de un cable ni filtros. Para eso hace falta un NanoVNA.\n"
    "Un cable largo pierde potencia y hace que la ROE parezca mejor. Lo exacto es medir junto a la antena.",
    "The radio knows how much power comes back, but not the phase.\nSo there is no resistance, reactance or Smith chart.\nIt cannot measure cable length or filters. For that you need a NanoVNA.\n"
    "A long cable loses power and makes the SWR look better. The exact place to measure is at the antenna." } },
{ { 0 }, { 0 } } };
