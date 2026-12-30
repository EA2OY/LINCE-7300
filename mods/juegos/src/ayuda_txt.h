/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de JUEGOS. Ver comun/ayuda.h. La de cada juego va con el juego. */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "1. Elige un grupo arriba: `ACCION`, `MESA`, `PENSAR` o `RADIO`.\n2. Toca un juego.\n3. Lee cómo se juega y toca la pantalla.\n"
    "En la barra de arriba:\n`NUEVA` empieza otra partida.\nEl altavoz cambia el volumen.\n`SALIR` vuelve a la lista.\nToca el nombre del juego para la pausa.\n"
    "Los juegos no transmiten.\nQuita el `VOX` de la radio: con VOX no hay sonido.",
    "1. Choose a group at the top: `ACTION`, `BOARD`, `PUZZLE` or `RADIO`.\n2. Touch a game.\n3. Read how to play and touch the screen.\n"
    "On the top bar:\n`NEW` starts another game.\nThe speaker changes the volume.\n`QUIT` goes back to the list.\nTouch the name of the game to pause.\n"
    "The games do not transmit.\nTurn the radio's `VOX` off: with VOX there is no sound." } },
{ { "TECLAS Y MANDOS", "KEYS AND KNOBS" }, {
    "#MANO IZQUIERDA\n`MENU` y `FUNCTION`: izquierda y derecha.\n`M.SCOPE`: acción, elegir.\n`QUICK`: acción fuerte.\n`TWIN PBT`: izquierda y derecha.\n"
    "#MANO DERECHA\n`DIAL`: el movimiento principal.\n`MULTI`: arriba y abajo. Al apretarlo, acción fuerte.\nFlechas: arriba y abajo.\n`XFC`: pausa.\n`EXIT`: vuelve a la lista.\n"
    "La acción fuerte es caer en Bloques, bandera en Buscaminas y deshacer en Sokoban.\n"
    "En los juegos de mesa, el dial mueve un marco rosa. `M.SCOPE` elige.\n`DIAL 1` a `DIAL 5`, en la lista: la sensibilidad del dial.\nToca `QUICK` y suelta. Si la mantienes, se abre la lista de apps.",
    "#LEFT HAND\n`MENU` and `FUNCTION`: left and right.\n`M.SCOPE`: action, choose.\n`QUICK`: strong action.\n`TWIN PBT`: left and right.\n"
    "#RIGHT HAND\n`DIAL`: the main movement.\n`MULTI`: up and down. Push it for the strong action.\nArrows: up and down.\n`XFC`: pause.\n`EXIT`: back to the list.\n"
    "The strong action is drop in Blocks, flag in Mines and undo in Sokoban.\n"
    "In board games, the dial moves a pink frame. `M.SCOPE` chooses.\n`DIAL 1` to `DIAL 5`, in the list: dial sensitivity.\nPress `QUICK` and release it. If you hold it, the list of apps opens." } },
{ { "DOS JUGADORES", "TWO PLAYERS" }, {
    "Dieciséis juegos tienen `2 JUGADORES` en su portada. Tócalo para empezar.\n"
    "#JUGADOR 1, IZQUIERDA\n`TWIN PBT`, `MENU`, `FUNCTION`: a los lados.\n`P.AMP` y `NOTCH`: arriba y abajo.\n`M.SCOPE`: botón.\n`QUICK`: acción fuerte.\n"
    "#JUGADOR 2, DERECHA\n`DIAL`, `RIT`, `CLEAR`: a los lados.\n`MULTI` y flechas: arriba y abajo.\n`A/B`: botón.\n`SPLIT`: acción fuerte.\n"
    "#CON EL DEDO\nEn los de acción, media pantalla para cada uno.\n#MANDOS USB\nUno para cada jugador, por LINCE-BUS.",
    "Sixteen games have `2 PLAYERS` on their cover. Touch it to start.\n"
    "#PLAYER 1, LEFT\n`TWIN PBT`, `MENU`, `FUNCTION`: sideways.\n`P.AMP` and `NOTCH`: up and down.\n`M.SCOPE`: button.\n`QUICK`: strong action.\n"
    "#PLAYER 2, RIGHT\n`DIAL`, `RIT`, `CLEAR`: sideways.\n`MULTI` and arrows: up and down.\n`A/B`: button.\n`SPLIT`: strong action.\n"
    "#BY TOUCH\nIn action games, half a screen for each one.\n#USB PADS\nOne for each player, through LINCE-BUS." } },
{ { "BLOQUES", "BLOCKS" }, {
    "Llena filas enteras. Las filas llenas se borran. Cada diez filas sube el nivel y las piezas caen más rápido.\n"
    "#LA PANTALLA\nArrastra la pieza para moverla. Un toque la gira. También hay botones.\n#LOS MANDOS\n`DIAL`, `MENU`, `FUNCTION`: a los lados.\n`M.SCOPE`: girar.\n`MULTI`: bajar.\n`QUICK`, o apretar `MULTI`: caer.\n"
    "#MODO\n`CONTINUO`: el pozo sigue igual al subir de nivel.\n`NORMAL`: el pozo se vacía al subir de nivel.\n"
    "#PUNTOS\n1, 2, 3 o 4 filas: 100, 300, 500 u 800, por el nivel.",
    "Fill whole rows. Full rows disappear. Every ten rows the level goes up and the pieces fall faster.\n"
    "#THE SCREEN\nDrag the piece to move it. A tap turns it. There are also buttons.\n#THE KNOBS\n`DIAL`, `MENU`, `FUNCTION`: sideways.\n`M.SCOPE`: turn.\n`MULTI`: down.\n`QUICK`, or push `MULTI`: drop.\n"
    "#MODE\n`CONTINUOUS`: the well stays as it is when the level goes up.\n`NORMAL`: the well is cleared when the level goes up.\n"
    "#POINTS\n1, 2, 3 or 4 rows: 100, 300, 500 or 800, times the level." } },
{ { "TU MUSICA", "YOUR MUSIC" }, {
    "Bloques usa tus canciones si están en la carpeta IC-7300 de la SD.\n`BLOQUES1.WAV` a `BLOQUES4.WAV`: niveles.\n`BLOQINI.WAV`: portada.\n`BLOQFASE.WAV`: nivel superado.\n`BLOQBAIL.WAV`: a las 30 y a las 50 filas.\n`BLOQFIN.WAV`: fin de la partida.\n"
    "Formato: WAV sin comprimir, mono, 8000 Hz, 8 o 16 bits. MP3 no vale.\nLa canción que falta es la de fábrica.",
    "Blocks plays your songs if they are in the IC-7300 folder of the SD card.\n`BLOQUES1.WAV` to `BLOQUES4.WAV`: levels.\n`BLOQINI.WAV`: cover.\n`BLOQFASE.WAV`: level completed.\n`BLOQBAIL.WAV`: at 30 and at 50 rows.\n`BLOQFIN.WAV`: game over.\n"
    "Format: uncompressed WAV, mono, 8000 Hz, 8 or 16 bits. MP3 is not valid.\nA missing song is replaced by the original one." } },
{ { "RECORDS", "RECORDS" }, {
    "Se guardan en `JUEGOS.REC`, en la SD. La cifra amarilla de cada juego es tu récord.\n"
    "Gana el número más alto. En Buscaminas, Sudoku, Quince, Colores y Parejas gana el más bajo.\nPara borrarlos, borra ese archivo en el ordenador.",
    "They are saved in `JUEGOS.REC`, on the SD card. The yellow number of each game is your record.\n"
    "The highest number wins. In Mines, Sudoku, Fifteen, Colour code and Pairs the lowest wins.\nTo delete them, delete that file on a computer." } },
{ { 0 }, { 0 } } };
