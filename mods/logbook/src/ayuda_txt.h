/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de LOGBOOK. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Es tu cuaderno de contactos. Sirve para fonía, CW y activaciones.\nToca `ESCRIBIR` o aprieta el mando `MULTI`. Escribe el indicativo y toca `OK`.\nToca `APUNTAR`. El contacto queda guardado en la SD.\n"
    "La frecuencia, el modo y la hora salen de la radio.\nEl dial y el micro funcionan como siempre. La app no transmite.\n"
    "#LA HORA\nSe guarda en UTC. Pon la diferencia en la app FT8: `AJUSTES`, `HORA - UTC`.",
    "This is your logbook. Use it for voice, CW and activations.\nTouch `WRITE` or push the `MULTI` knob. Type the callsign and touch `OK`.\nTouch `LOG IT`. The contact is saved on the SD card.\n"
    "The frequency, the mode and the time come from the radio.\nThe dial and the microphone work as usual. The app does not transmit.\n"
    "#THE TIME\nIt is saved in UTC. Set the difference in the FT8 app: `SETTINGS`, `UTC OFFSET`." } },
{ { "TODO EN UNA LÍNEA", "ALL ON ONE LINE" }, {
    "Escribe primero el indicativo. Después, lo que quieras y en cualquier orden:\n`57`: el informe que te da.\n`59 57`: el que das y el que te da.\n`ES-0123`: su referencia.\n`IN80`: su locator.\n`1032`: la hora UTC, si lo apuntas más tarde.\nLo demás va a la nota.\n"
    "Ejemplo: `EA5TEST 59 57 ES-0123 Juan`\n"
    "Si no pones informe, la app pone `59`, o `599` en CW y RTTY.\nMientras escribes, arriba ves el país y si está repetido.",
    "Type the callsign first. Then add what you want, in any order:\n`57`: the report that you receive.\n`59 57`: the report that you give and the one that you receive.\n`ES-0123`: their reference.\n`IN80`: their grid.\n`1032`: the UTC time, if you log it later.\nThe rest goes to the note.\n"
    "Example: `EA5TEST 59 57 ES-0123 John`\n"
    "If you type no report, the app uses `59`, or `599` on CW and RTTY.\nWhile you type, the top line shows the country and any duplicate." } },
{ { "LA PANTALLA", "THE SCREEN" }, {
    "Toca un dato para cambiarlo.\nEn naranja, la hora, la frecuencia o el modo que has puesto a mano.\n`REPETIDO`: ya está apuntado hoy en esa banda y modo. Puedes apuntarlo igual.\n`Hablado el`: la última vez que hablaste con esa estación.\nTambién ves el país, los kilómetros y hacia dónde apuntar la antena.\n"
    "#LA LISTA\nEl último, arriba. Arrastra para ver más.\nToca un contacto para cambiarlo o borrarlo.",
    "Touch an item to change it.\nIn orange: the time, frequency or mode that you set by hand.\n`DUPE`: it is already in the log today on that band and mode. You can still log it.\n`Worked`: the last time that you worked that station.\nYou also see the country, the distance and the direction for the antenna.\n"
    "#THE LIST\nThe newest is at the top. Drag to see more.\nTouch a contact to edit it or delete it." } },
{ { "ACTIVACIONES", "ACTIVATIONS" }, {
    "Toca el botón de arriba a la izquierda.\nToca `MI REFERENCIA` y escríbela. La app conoce `POTA`, `SOTA`, `WWFF`, `LLOTA`, `WWBOTA`, `IOTA`, `DME`, `DVGE` y `DCE`.\nSi activas dos parques a la vez, separa las referencias con una coma.\n"
    "Pon `MI INDICATIVO` si llevas `/P`, y tu locator del sitio.\n"
    "#CUÁNTOS FALTAN\nLa barra de arriba cuenta los contactos de hoy, sin los repetidos. Se pone verde al llegar: 10 en POTA y LLOTA, 4 estaciones distintas en SOTA, 25 en WWBOTA y 44 en WWFF.\nEl día cambia a las 00:00 UTC. Entonces se cuenta de cero.\n"
    "`CONTAR FT8 Y OTRAS`: suma lo que apuntes hoy con las otras apps.",
    "Touch the button at the top left.\nTouch `MY REFERENCE` and type it. The app knows `POTA`, `SOTA`, `WWFF`, `LLOTA`, `WWBOTA`, `IOTA`, `DME`, `DVGE` and `DCE`.\nIf you activate two parks at once, put a comma between the references.\n"
    "Set `MY CALLSIGN` if you use `/P`, and the grid of the place.\n"
    "#HOW MANY\nThe top bar counts the contacts of today, without duplicates. It turns green when you have enough: 10 in POTA and LLOTA, 4 different stations in SOTA, 25 in WWBOTA and 44 in WWFF.\nThe day changes at 00:00 UTC. The count then starts from zero.\n"
    "`COUNT FT8, OTHERS`: adds what you log today with the other apps." } },
{ { "INTERNET", "INTERNET" }, {
    "Hace falta un ESP32 con LINCE Web. Sin él, todo lo demás va igual.\nToca la activación, arriba a la izquierda, y luego `INTERNET`.\n#BUSCAR INDICATIVOS\nAl escribir uno salen su nombre y su ciudad. Rellena el locator si está vacío. `HamDB` no pide cuenta y sabe sobre todo los de América. `HamQTH` y `QRZ.com` piden la tuya.\n"
    "#eQSL\nPon tu usuario y tu clave. `SUBIR A eQSL` manda los contactos de la lista. Los de 11 metros no los admiten.\n#LAS CLAVES\nSe guardan en la SD, en `LOGNET.SET`, sin cifrar.",
    "You need an ESP32 with LINCE Web. Without it, everything else works the same.\nTouch the activation, top left, and then `INTERNET`.\n#LOOK UP CALLSIGNS\nWhen you type one, you see the name and the city. It fills the grid if it is empty. `HamDB` needs no account and knows mostly the Americas. `HamQTH` and `QRZ.com` need yours.\n"
    "#eQSL\nSet your user and password. `SEND TO eQSL` sends the contacts of the list. They do not take 11 meters.\n#THE PASSWORDS\nThey are kept on the SD card, in `LOGNET.SET`, not encrypted." } },
{ { "EL ARCHIVO", "THE FILE" }, {
    "Toca `SACAR EL ARCHIVO ADIF`.\nQueda en la carpeta `IC-7300\\LOG` de la SD, con el nombre que pide POTA: indicativo, referencia y fecha.\nCon dos referencias salen dos archivos.\nSúbelo tú a la web del programa.\n"
    "Todo está además en `LINCELOG.ADI`, que comparte con las otras apps. `FT8LOG.ADI` es el de FT8.\nHaz copia de los dos de vez en cuando.",
    "Touch `MAKE THE ADIF FILE`.\nIt goes to the folder `IC-7300\\LOG` of the SD card, with the name that POTA wants: callsign, reference and date.\nTwo references make two files.\nYou upload it to the web page of the program.\n"
    "Everything is also in `LINCELOG.ADI`, shared with the other apps. `FT8LOG.ADI` is the FT8 log.\nCopy both files to a computer from time to time." } },
{ { 0 }, { 0 } } };
