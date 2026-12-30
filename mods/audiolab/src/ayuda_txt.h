/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de AUDIO LAB. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "AUDIO Y NOTCH", "AUDIO AND NOTCH" }, {
    "La onda es lo que se recibe, por frecuencias. La raya amarilla, lo más alto de hace un momento.\n#QUITAR UN PITO\nToca el pito en la gráfica, o `AL PICO`.\nToca `NOTCH AQUÍ`. La app pone el notch manual de la radio y mira si el pito baja.\nSi no baja, muévelo con `-20` y `+20`.\n`QUITAR` lo apaga.\n"
    "#NIVELES\n`RMS`: el nivel medio. `PICO`: el más alto. `CLIP`: el audio está recortado; baja `RF GAIN`.",
    "The wave shows the reception, by frequency. The yellow line is the highest level of the last moments.\n#TO REMOVE A TONE\nTouch the tone on the graph, or `TO PEAK`.\nTouch `NOTCH HERE`. The app sets the manual notch of the radio and looks if the tone goes down.\nIf it does not, move it with `-20` and `+20`.\n`OFF` removes it.\n"
    "#LEVELS\n`RMS`: the average level. `PEAK`: the highest. `CLIP`: the audio is clipped; decrease `RF GAIN`." } },
{ { "TONOS", "TONES" }, {
    "Transmite uno o dos tonos limpios. Conecta una carga artificial.\nCon dos tonos se ve si el transmisor o un amplificador distorsiona: míralo en otro receptor o en un SDR.\nBaja `NIVEL` si el ALC pone `ALTO`.\nToca la pantalla o cualquier tecla para parar.\nUsa `USB` o `LSB`, sin DATA. Hace falta tu indicativo.",
    "It transmits one or two clean tones. Connect a dummy load.\nTwo tones show if the transmitter or an amplifier has distortion: look at it on another receiver or an SDR.\nDecrease `LEVEL` if the ALC says `HIGH`.\nTouch the screen or push any key to stop.\nUse `USB` or `LSB`, without DATA. Your callsign is necessary." } },
{ { "COMPARAR ANTENAS", "COMPARE ANTENNAS" }, {
    "Busca una señal que no pare: una baliza o una emisora.\nToca `MEDIR ANTENA A` y espera.\nCambia de antena con tu conmutador. Toca `MEDIR ANTENA B`.\nRepite A y B varias veces: las lecturas se suman y el resultado es más seguro.\n`BORRAR` empieza otra vez.\nLos dBm salen del S-meter: valen para comparar.",
    "Find a signal that does not stop: a beacon or a broadcast station.\nTouch `MEASURE ANTENNA A` and wait.\nChange the antenna with your switch. Touch `MEASURE ANTENNA B`.\nDo A and B some more times: the readings add up and the result is more reliable.\n`CLEAR` starts again.\nThe dBm values come from the S-meter: use them to compare." } },
{ { "SEÑAL EN EL TIEMPO", "SIGNAL IN TIME" }, {
    "Dibuja la señal: la media, y lo que sube y baja.\n`CADA`: un punto cada 1, 5, 10 o 60 segundos.\n`GRABAR EN LA SD` hace un CSV en `IC-7300\\LOG`, para abrirlo en una hoja de cálculo.\nGraba solo con la app abierta en esta pantalla.",
    "It draws the signal: the average, and how it goes up and down.\n`EVERY`: one point every 1, 5, 10 or 60 seconds.\n`SAVE TO SD CARD` makes a CSV file in `IC-7300\\LOG`, for a spreadsheet.\nIt saves only while this page is open." } },
{ { 0 }, { 0 } } };
