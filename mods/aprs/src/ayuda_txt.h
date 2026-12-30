/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de APRS. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Toca `FRECUENC.` y elige una. La app pone la radio y escucha.\nEn HF los paquetes van a 300 baudios, en `USB`. En FM, a 1200.\nEn HF hay pocos: deja la app un buen rato. El dial puede ir corrido hasta 90 Hz.\nEn FM, abre el `SQL` del todo.\nPara tu frecuencia: pon el dial y elige `Aquí mismo`.",
    "Touch `FREQ.` and choose one. The app sets the radio and listens.\nOn HF, packets use 300 baud, in `USB`. On FM, 1200.\nOn HF there are few: leave the app on for a good while. The dial can be up to 90 Hz off.\nOn FM, open the `SQL` fully.\nFor your own frequency: set the dial and choose `Here`." } },
{ { "OÍDAS", "HEARD" }, {
    "Cada línea: indicativo, qué es, kilómetros, rumbo, cuándo y su texto. En verde, las que llegan directas, sin repetidor.\nToca una para ver más o para escribirle.\nTodo lo recibido queda en `IC-7300\\LOG\\APRS.TXT`.\nPara la distancia hace falta tu locator: `MENU`, `Locator`.",
    "Each line: callsign, what it is, kilometers, bearing, when, and its text. In green, the direct ones, without a repeater.\nTouch one to see more or to write to it.\nAll that is received is saved in `IC-7300\\LOG\\APRS.TXT`.\nThe distance needs your grid: `MENU`, `Grid`." } },
{ { "MENSAJES", "MESSAGES" }, {
    "`ESCRIBIR MENSAJE`: el indicativo y el texto, hasta 67 letras.\nSe manda hasta 5 veces, cada vez más separadas, hasta que llegue el acuse. Entonces pone `ENTREGADO`.\nLos que recibes se contestan solos con un acuse. Se quita en `MENU`.\nNo hay secretos: todo el mundo puede leerlos.",
    "`WRITE A MESSAGE`: the callsign and the text, up to 67 characters.\nIt is sent up to 5 times, more and more apart, until the acknowledgement comes. Then it says `DELIVERED`.\nThe ones you receive are acknowledged automatically. Turn it off in `MENU`.\nThere are no secrets: everyone can read them." } },
{ { "TRANSMITIR Y BALIZA", "TRANSMIT AND BEACON" }, {
    "La app no transmite hasta que tocas `TX NO` y lo confirmas. Al abrirla está siempre apagado.\nAntes de transmitir espera a que no haya nadie.\n`MENU`, `Baliza`: manda tu sitio y tu texto cada 10 a 60 minutos. El sitio sale de tu locator: con 6 letras, a unos 4 km.\nTocar la pantalla al transmitir la corta y apaga la transmisión.\nHace falta tu indicativo: se pone en la app FT8. En HF usa `USB` sin DATA.",
    "The app does not transmit until you touch `TX OFF` and confirm it. It is always off when you open the app.\nBefore it transmits, it waits for a free channel.\n`MENU`, `Beacon`: sends your place and your text every 10 to 60 minutes. The place comes from your grid: with 6 characters, about 4 km.\nTouch the screen to stop a transmission and turn it off.\nYour callsign is necessary: set it in the FT8 app. On HF use `USB` without DATA." } },
{ { 0 }, { 0 } } };
