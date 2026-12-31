/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de LINCE WEB. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Esta app maneja un ESP32 con el programa LINCE Web. Se conecta a la toma `REMOTE` o por USB.\nAbre antes los puertos: `ARCHIVOS`, `MENU`, puertos de LINCE-BUS.\nSin el ESP32, lo demás de LINCE funciona igual.\n#EL CÓDIGO QR\nEnfócalo con el móvil: abre la página web de la radio. Tócalo para ver el de su WiFi.",
    "This app controls an ESP32 with the LINCE Web firmware. It connects to the `REMOTE` socket or by USB.\nOpen the ports first: `FILES`, `MENU`, LINCE-BUS ports.\nWithout the ESP32, the rest of LINCE works the same.\n#THE QR CODE\nPoint the phone at it: it opens the web page of the radio. Touch it to see the one for its WiFi." } },
{ { "PONER LA WIFI", "SET THE WIFI" }, {
    "Toca `WIFI` y espera la lista. Toca tu red y escribe la clave. El ESP32 la guarda.\nEn verde, las guardadas. Toca una para borrarla.\nLa clave viaja solo por el cable. La radio no la guarda.",
    "Touch `WIFI` and wait for the list. Touch your network and type the key. The ESP32 keeps it.\nThe saved ones are in green. Touch one to delete it.\nThe key only travels on the cable. The radio does not keep it." } },
{ { "AJUSTES", "SETTINGS" }, {
    "`LAS DOS`: tu red y la suya a la vez. Es lo más cómodo.\nCambia la clave de su WiFi y la de la web: las de fábrica las sabe todo el mundo.\n#HORA DE INTERNET\nPone en hora las apps de LINCE: FT8, WSPR y las demás. El reloj de la radio se pone en hora en RELOJ.\nLa hora local sigue siendo la que tenga la radio. Se corrigen los minutos y los segundos.",
    "`BOTH`: your network and its own at the same time. It is the easiest.\nChange the key of its WiFi and the one of the web page: everybody knows the factory ones.\n#INTERNET TIME\nIt sets the time of the LINCE apps: FT8, WSPR and the rest. Set the clock of the radio in TIME CHECK.\nThe local hour is still the one of the radio. Minutes and seconds are corrected." } },
{ { "REMOTO", "REMOTE" }, {
    "Son las puertas del ESP32 para manejar la radio desde otro equipo. Apaga las que no uses.\nEl aviso de abajo dice si desde fuera se puede transmitir.\nNo abras esas puertas a Internet en tu router.",
    "These are the ports of the ESP32 to control the radio from another device. Turn off the ones you do not use.\nThe notice below says if remote transmission is allowed.\nDo not open these ports to the Internet in your router." } },
{ { 0 }, { 0 } } };
