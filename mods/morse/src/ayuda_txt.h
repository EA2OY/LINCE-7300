/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de MORSE. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "La app te enseña morse de oído. Suena por el altavoz. No transmite.\n1. Elige un ejercicio en la lista.\n2. Escucha.\n3. Escribe lo que oyes y toca `OK`.\n"
    "Si no sabes morse, empieza por `LETRAS`.\n`REPITE` manda el sonido otra vez.\n`SALIR` termina.\nQuita el `VOX` de la radio: con VOX no suena.\n"
    "La primera vez, la app crea `LINCESON.WAV` en la SD. Tarda unos segundos.",
    "The app teaches you Morse by ear. It sounds in the speaker. It does not transmit.\n1. Choose an exercise in the list.\n2. Listen.\n3. Type what you hear and touch `OK`.\n"
    "If you do not know Morse, start with `LETTERS`.\n`AGAIN` sends the sound again.\n`QUIT` ends.\nTurn the radio's `VOX` off: with VOX there is no sound.\n"
    "The first time, the app creates `LINCESON.WAV` on the SD card. It takes a few seconds." } },
{ { "LETRAS", "LETTERS" }, {
    "Empieza con dos letras. Toca la que oyes.\nCon 18 aciertos de 20, la app añade otras dos. Hay 40 signos.\n"
    "Las letras van a 15 palabras por minuto o más. Aprende el sonido entero. No cuentes puntos y rayas.\nPractica diez minutos al día.",
    "It starts with two letters. Touch the one that you hear.\nWith 18 right out of 20, the app adds two more. There are 40 signs.\n"
    "Letters go at 15 words per minute or more. Learn the whole sound. Do not count dots and dashes.\nPractice ten minutes a day." } },
{ { "GRUPOS Y PALABRAS", "GROUPS AND WORDS" }, {
    "`GRUPOS DE 5`: cinco letras al azar.\n`PALABRAS`: palabras y abreviaturas de radio.\n`INDICATIVOS`: como en un concurso.\n"
    "Son 25 seguidos. Si aciertas, sube 1 palabra por minuto. Si fallas, baja 2.\nToca `OK` sin escribir y suena otra vez. Entonces vale la mitad de puntos.",
    "`GROUPS OF 5`: five random letters.\n`WORDS`: radio words and abbreviations.\n`CALLSIGNS`: like in a contest.\n"
    "There are 25 in a row. A right answer adds 1 word per minute. A wrong one takes 2 away.\nTouch `OK` with nothing typed to hear it again. It is then worth half the points." } },
{ { "PILE-UP", "PILE-UP" }, {
    "Tres estaciones te llaman a la vez durante tres minutos.\n1. Escribe un trozo de un indicativo y toca `OK`. Solo contestan las que lo llevan.\n"
    "2. Escribe el indicativo entero y toca `OK`. La estación queda trabajada y llega otra.\nLos indicativos se inventan al azar.",
    "Three stations call you at once for three minutes.\n1. Type a part of a callsign and touch `OK`. Only the stations with that part answer.\n"
    "2. Type the whole callsign and touch `OK`. The station is worked and another one comes.\nThe callsigns are random." } },
{ { "AJUSTES", "SETTINGS" }, {
    "`VELOCIDAD AL EMPEZAR`: de 5 a 50 palabras por minuto.\n`PAUSAS LARGAS`: más tiempo entre letras.\n`TONO`: de 400 a 900 Hz.\n`VOLUMEN`: de 0 a 4. El mando de la radio también vale.\n`IDIOMA`: castellano o inglés.\n"
    "Los récords se guardan en `MORSE.REC`.",
    "`STARTING SPEED`: from 5 to 50 words per minute.\n`LONGER GAPS`: more time between letters.\n`TONE`: from 400 to 900 Hz.\n`VOLUME`: from 0 to 4. The radio's knob also works.\n`LANGUAGE`: Spanish or English.\n"
    "The records are saved in `MORSE.REC`." } },
{ { 0 }, { 0 } } };
