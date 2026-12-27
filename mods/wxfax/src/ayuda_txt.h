/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de WXFAX. Ver comun/ayuda.h. */
const Ay_Tema ay_temas[] = {
{ { "RECIBIR UN MAPA", "RECEIVE A MAP" }, {
    "Toca `EMISORAS` y elige una frecuencia. La app sintoniza la radio y pone USB.\nEspera. Al empezar un mapa, la emisora manda un tono. La app lo oye y empieza sola.\nAl acabar, el mapa se guarda en la tarjeta SD.\nLa app no transmite.",
    "Touch `STATIONS` and choose a frequency. The app tunes the radio and sets USB.\nWait. Each map starts with a tone. The app hears it and starts by itself.\nAt the end, the map is saved on the SD card.\nThe app does not transmit." } },
{ { "SINTONIZAR BIEN", "TUNING" }, {
    "Sin mapa, la pantalla enseña el sonido. El fax ocupa la zona entre `NEGRO` y `BLANCO`.\nSi está a un lado, gira el `DIAL`. Cada paso son 10 Hz.\nUsa el filtro ancho de SSB y quita `NR` y `NB`.",
    "With no map, the screen shows the sound. The fax fills the zone between `BLACK` and `WHITE`.\nIf it is to one side, turn the `DIAL`. One step is 10 Hz.\nUse the wide SSB filter and turn `NR` and `NB` off." } },
{ { "MAPA YA EMPEZADO", "MAP ALREADY STARTED" }, {
    "Toca `EMPEZAR`. El mapa puede salir partido.\nPara centrarlo, toca `CENTRAR` y arrastra el mapa a los lados. Toca `CENTRAR` otra vez para acabar.\nEl archivo guardado queda también centrado.",
    "Touch `START`. The map can be cut in two.\nTo align it, touch `ALIGN` and drag the map to the sides. Touch `ALIGN` again to finish.\nThe saved file is aligned too." } },
{ { "HORARIOS", "SCHEDULES" }, {
    "`HORARIOS` enseña lo que manda la emisora elegida, en hora UTC.\nToca un mapa para programarlo. A esa hora, la app sintoniza la emisora y espera el mapa, cada día.\nLa app tiene que estar abierta. Las emisoras cambian sus horarios sin avisar.",
    "`SCHEDULE` shows what the chosen station sends, in UTC time.\nTouch a map to set a timer. At that time the app tunes the station and waits for the map, every day.\nThe app must be open. Stations change their schedules without notice." } },
{ { "VER EL MAPA", "VIEW THE MAP" }, {
    "Toca el mapa para verlo en toda la pantalla. Arrastra para moverlo.\n`ZOOM` o el mando `MULTI`: más grande o más pequeño.\n`TWIN PBT`: arriba y abajo.\n`MAPAS`: los mapas de la tarjeta.",
    "Touch the map to see it on the full screen. Drag to move it.\n`ZOOM` or the `MULTI` knob: bigger or smaller.\n`TWIN PBT`: up and down.\n`MAPS`: the maps on the card." } },
{ { "LA HORA UTC", "UTC TIME" }, {
    "La app usa el reloj de la radio y la diferencia con UTC de los datos de LINCE.\nSi la hora UTC de arriba no es buena, corrígela en `AJUSTES`.",
    "The app uses the clock of the radio and the UTC offset in the LINCE data.\nIf the UTC time at the top is wrong, correct it in `SETTINGS`." } },
{ { 0, 0 }, { 0, 0 } } };
