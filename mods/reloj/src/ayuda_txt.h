/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de RELOJ. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Toca una frecuencia de arriba. La app pone la radio y escucha.\n`CHU` es de Canadá. Da la hora en digital cada minuto, del segundo 31 al 39.\n`WWV` es de Estados Unidos. Su código va despacio: tarda uno o dos minutos.\nDe noche prueba las frecuencias bajas; de día, las altas.\nSi no se oye nada, no hay propagación con ellas ahora.",
    "Touch a frequency above. The app sets the radio and listens.\n`CHU` is in Canada. It sends the time in digital form every minute, from second 31 to 39.\n`WWV` is in the United States. Its code is slow: it takes one or two minutes.\nAt night try the low frequencies; by day, the high ones.\nIf nothing is heard, there is no propagation to them now." } },
{ { "QUÉ DICE", "WHAT IT SHOWS" }, {
    "`+0.42 s`: el reloj de la radio adelanta 0,42 segundos. Con `-`, atrasa.\nEl resultado sale con dos tramas seguidas que cuadran. Con una sola no se dice nada.\n`CONFIANZA` llega al máximo cuando dos estaciones dicen lo mismo. Prueba con `CHU` y con `WWV`.\nYa se descuenta lo que tarda la onda, según tu locator. Lo que tarda la radio por dentro no se sabe: cuenta con unas centésimas de error.",
    "`+0.42 s`: the radio clock is 0.42 seconds fast. With `-`, it is slow.\nThe result needs two consecutive frames that agree. With only one, nothing is shown.\n`CONFIDENCE` is highest when two stations say the same. Try `CHU` and `WWV`.\nThe travel time of the wave is already removed, using your grid. The delay inside the radio is not known: expect an error of some hundredths." } },
{ { "PONER EN HORA", "SET THE CLOCK" }, {
    "La app nunca cambia el reloj. Se pone en los ajustes de la radio: `SET`, `Time Set`.\nPrepara el minuto siguiente y confirma justo cuando empiece, mirando la `HORA PATRÓN`.\nFT8 y JS8 se ajustan solas con las estaciones que oyen: no hace falta clavarlo.",
    "The app never changes the clock. Set it in the radio settings: `SET`, `Time Set`.\nPrepare the next minute and confirm exactly when it starts, looking at the `STANDARD TIME`.\nFT8 and JS8 adjust themselves with the stations they hear: it does not need to be exact." } },
{ { 0 }, { 0 } } };
