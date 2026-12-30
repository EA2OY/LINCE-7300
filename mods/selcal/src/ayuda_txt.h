/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de SELCAL. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Toca `FRECUENCIA`, elige una zona y una frecuencia. La app pone la radio en `USB`.\nLos controladores llaman a cada avión con cuatro tonos: dos juntos, una pausa y otros dos. La app los lee y enseña el código, como `AB-CD`.\nDesde España, prueba el Atlántico Norte: de día 8 y 13 MHz; de noche 3 y 5 MHz.\nLa app solo escucha.",
    "Touch `FREQUENCY`, choose an area and a frequency. The app sets the radio to `USB`.\nControllers call each aircraft with four tones: two together, a pause, and two more. The app reads them and shows the code, like `AB-CD`.\nFrom Spain, try the North Atlantic: 8 and 13 MHz by day; 3 and 5 MHz at night.\nThe app only listens." } },
{ { "LA LISTA", "THE LIST" }, {
    "Cada línea: hora, código, `32` si usa los tonos nuevos, frecuencia, nombre y las veces.\nToca una para ver más.\nTodo queda en `IC-7300\\LOG\\SELCAL.CSV`.\nVarios aviones pueden tener el mismo código.",
    "Each line: time, code, `32` if it uses the new tones, frequency, name and how many times.\nTouch one to see more.\nAll is saved in `IC-7300\\LOG\\SELCAL.CSV`.\nSeveral aircraft can have the same code." } },
{ { "PONER NOMBRES", "ADD NAMES" }, {
    "Crea en el PC el archivo `IC-7300\\SELCAL.TXT`. En cada línea, un código y su nombre:\n`ABCD EC-ABC A330`\n`GH-JK;Mi avión`\nCaben 23 letras de nombre. Sin acentos.",
    "Create the file `IC-7300\\SELCAL.TXT` on your PC. On each line, a code and its name:\n`ABCD EC-ABC A330`\n`GH-JK;My aircraft`\nThe name can have 23 characters. No accents." } },
{ { "EL AVISO", "THE BEEP" }, {
    "Con `AVISO: SÍ`, la radio da dos pitidos al oír un código. Mientras pita, no se oye la recepción.\nCon el `VOX` puesto no pita.",
    "With `BEEP: ON`, the radio beeps twice when it hears a code. During the beep, reception is not heard.\nIt does not beep with `VOX` on." } },
{ { 0 }, { 0 } } };
