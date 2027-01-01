/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de VOACAP. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Enseña la propagación HF por bandas con VOACAP real, hacia cualquier país del mundo.\n"
    "Toca un país en el mapa, o pulsa `BUSCAR` o la tecla `MULTI`.\n"
    "El dial de la radio funciona como siempre. La app no transmite.\n"
    "#TU ESTACIÓN\n"
    "Pon tu grilla, potencia, antena y modo en `ESTACIÓN`, o tocando la pastilla de arriba.\n"
    "La hora UTC usa `HORA - UTC` de FT8, o la hora de Internet.",
    "Shows HF band propagation from real VOACAP, to any country in the world.\n"
    "Touch a country on the map, or press `FIND` or the `MULTI` key.\n"
    "The radio dial works as usual. The app does not transmit.\n"
    "#YOUR STATION\n"
    "Set your grid, power, antenna and mode in `STATION`, or touch the top badge.\n"
    "UTC time uses `UTC OFFSET` from FT8, or the Internet clock." } },
{ { "EL MAPA", "THE MAP" }, {
    "Claro, de día. Oscuro, de noche. El círculo amarillo marca dónde está el sol.\n"
    "Los puntos claros son entidades DXCC. Tu punto es verde; el destino, rojo.\n"
    "Arrastra el mapa para moverlo. `ZOOM` cambia entre 1, 2 y 4.\n"
    "#EL CAMINO\n"
    "Amarillo: camino corto. Naranja: camino largo. El camino elegido sale continuo.\n"
    "Abajo salen las 9 bandas, de 80m a 10m, para la hora UTC actual.",
    "Light: day. Dark: night. The yellow circle shows where the sun is highest.\n"
    "Light dots are DXCC entities. Your dot is green; the target is red.\n"
    "Drag the map to move it. `ZOOM` cycles between 1, 2 and 4.\n"
    "#THE PATH\n"
    "Yellow: short path. Orange: long path. The chosen path is drawn solid.\n"
    "Below are the 9 bands, 80m to 10m, for the current UTC hour." } },
{ { "ESTACION", "STATION" }, {
    "Toca `ESTACIÓN` para elegir grilla, potencia, antena, modo y camino.\n"
    "Potencias: 5, 10, 25, 50, 100, 500 y 1000 W. Por defecto, 100 W.\n"
    "Antenas: Dipolo, Vertical, Yagi, L invertida, V inclinada e Isotrópica.\n"
    "Modos: SSB, CW, FT8, FT4, RTTY, WSPR y AM.\n"
    "Los ajustes se guardan en `VOACAP.SET`. Al cambiar uno, la predicción se actualiza sola.",
    "Touch `STATION` to set grid, power, antenna, mode and path.\n"
    "Power: 5, 10, 25, 50, 100, 500 and 1000 W. Default is 100 W.\n"
    "Antennas: Dipole, Vertical, Yagi, Inverted L, Sloper and Isotropic.\n"
    "Modes: SSB, CW, FT8, FT4, RTTY, WSPR and AM.\n"
    "Settings are saved in `VOACAP.SET`. Changing one updates the forecast at once." } },
{ { "24 HORAS", "24 HOURS" }, {
    "Toca `24 HORAS`, una tarjeta de banda o la tecla `M.SCOPE`.\n"
    "El cuadro muestra las 9 bandas en las 24 horas UTC del día.\n"
    "Toca cualquier columna para ver sus porcentajes exactos a la derecha.\n"
    "Verde: 60% o más. Amarillo: 30 a 59%. Naranja: 10 a 29%. Gris: menos de 10%.\n"
    "Toca `CORTO` o `LARGO` para cambiar el camino. `MAPA` o `EXIT` vuelve al mapa.",
    "Touch `24 HOURS`, any band card, or the `M.SCOPE` key.\n"
    "The grid shows all 9 bands across the 24 UTC hours of the day.\n"
    "Touch any column to read its exact percentages on the right.\n"
    "Green: 60% or more. Yellow: 30 to 59%. Orange: 10 to 29%. Grey: under 10%.\n"
    "Touch `SHORT` or `LONG` to switch path. `MAP` or `EXIT` returns to the map." } },
{ { "INTERNET Y AVISOS", "INTERNET, CREDITS" }, {
    "Hace falta un ESP32 con LINCE Web conectado a Internet.\n"
    "Sin conexión, el mapa día y noche sigue funcionando.\n"
    "#DATOS Y CRÉDITOS\n"
    "La predicción viene del servidor público `ohb.hamclock.app`, con `fetchBandConditions.pl`.\n"
    "Idea inspirada en OpenHamClock (`accius/openhamclock`) y `openhamclock/voacap-service`.\n"
    "Todo el código y el dibujo de esta app son propios de LINCE 7300.",
    "Requires an ESP32 running LINCE Web with Internet access.\n"
    "Without Internet, the day and night world map still works.\n"
    "#DATA AND CREDITS\n"
    "Forecasts come from the public `ohb.hamclock.app` server via `fetchBandConditions.pl`.\n"
    "Idea inspired by OpenHamClock (`accius/openhamclock`) and `openhamclock/voacap-service`.\n"
    "All code and graphics in this app are original to LINCE 7300." } },
{ { 0 }, { 0 } } };
