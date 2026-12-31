/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de DX MAP. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Enseña dónde está una estación y hacia dónde apuntar la antena.\nToca `BUSCAR`, o aprieta `MULTI`, y escribe un indicativo, un prefijo o un locator.\nTambién puedes tocar el mapa.\n"
    "Tu sitio sale de tu locator. Para cambiarlo: `MENU`, `Mi locator`.\nEl dial de la radio funciona como siempre. La app no transmite.\n"
    "#LA HORA\nLa línea gris depende de la hora UTC. Pon la diferencia en la app FT8: `AJUSTES`, `HORA - UTC`.",
    "It shows where a station is and where to aim the antenna.\nTouch `FIND`, or push `MULTI`, and type a callsign, a prefix or a grid.\nYou can also touch the map.\n"
    "Your place comes from your grid. To change it: `MENU`, `My grid`.\nThe dial of the radio works as usual. The app does not transmit.\n"
    "#THE TIME\nThe grey line needs the UTC time. Set the difference in the FT8 app: `SETTINGS`, `UTC OFFSET`." } },
{ { "MAPA PLANO", "FLAT MAP" }, {
    "Claro, de día. Oscuro, de noche. Entre los dos está la línea gris: allí las bandas bajas suelen ir mejor.\nEl círculo amarillo es el sitio donde el sol está más alto.\nArrastra el mapa para moverlo. `ZOOM` lo agranda.\n"
    "#EL CAMINO\nAmarillo: el corto. Naranja, a trozos: el largo.",
    "Light: day. Dark: night. Between them is the grey line, where the low bands often work better.\nThe yellow circle is the place where the sun is highest.\nDrag the map to move it. `ZOOM` makes it larger.\n"
    "#THE PATH\nYellow: the short path. Orange, in pieces: the long path." } },
{ { "MAPA DE ANTENA", "AERIAL MAP" }, {
    "Toca `ANTENA`, o la tecla `M.SCOPE`.\nTú estás en el centro y el norte queda arriba. La dirección en que ves un punto es el rumbo de la antena.\nEl círculo de dentro es la mitad de la distancia.\n`ZOOM`: 20000, 10000 o 5000 km.\n"
    "A la derecha, el rumbo y los kilómetros de los dos caminos, su hora y cuándo sale y se pone el sol.\nLa hora de allí es la de invierno.",
    "Touch `AERIAL`, or the `M.SCOPE` key.\nYou are in the center and north is up. The direction of a point is the direction for the antenna.\nThe inner circle is half the distance.\n`ZOOM`: 20000, 10000 or 5000 km.\n"
    "On the right: bearing and distance for both paths, the local time, and sunrise and sunset.\nThe local time is the winter time." } },
{ { "TUS CONTACTOS", "YOUR CONTACTS" }, {
    "Los puntos son los últimos 600 contactos de `FT8LOG.ADI` y `LINCELOG.ADI`. Cada banda tiene su color.\nToca un punto para ver quién es.\n`BANDAS` enseña solo una banda. Toca otra vez para pasar a la siguiente.\n"
    "El sitio sale del locator del contacto. Si no lo hay, del país: es aproximado.",
    "The points are your last 600 contacts from `FT8LOG.ADI` and `LINCELOG.ADI`. Each band has its color.\nTouch a point to see who it is.\n`BANDS` shows only one band. Touch again for the next one.\n"
    "The place comes from the grid of the contact. If there is none, it comes from the country: it is approximate." } },
{ { "INTERNET", "INTERNET" }, {
    "Con un ESP32 y LINCE Web hay dos cosas más. Sin él, el mapa va como siempre.\n#QUIÉN ME OYE\nEn `MENU`. Enseña las estaciones que te han oído en dos horas, según PSK Reporter: FT8, FT4, JS8, CW y otros. Se pone al día cada cinco minutos.\nPara volver: `MENU`, `Mis contactos`.\n#EL SOL\nArriba salen el flujo solar y los índices `A` y `K`, de la NOAA.",
    "With an ESP32 and LINCE Web there are two more things. Without it, the map works as always.\n#WHO HEARS ME\nIn `MENU`. It shows the stations that heard you in two hours, from PSK Reporter: FT8, FT4, JS8, CW and others. Updated every five minutes.\nTo go back: `MENU`, `My contacts`.\n#THE SUN\nAt the top: solar flux and the `A` and `K` indices, from NOAA." } },
{ { 0 }, { 0 } } };
