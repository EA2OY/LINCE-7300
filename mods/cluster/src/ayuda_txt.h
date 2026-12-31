/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de DX CLUSTER. Ver comun/ayuda.h */
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "Hace falta un ESP32 con LINCE Web, conectado a la radio y con Internet.\nArriba están las fuentes. Toca las que quieras: se suman.\nToca un spot: la radio va a su frecuencia y a su modo.\nMantén el dedo en un spot para ver más.\nEl dial sigue siendo tuyo. La app no transmite.",
    "You need an ESP32 with LINCE Web, connected to the radio and to the Internet.\nThe sources are at the top. Touch the ones you want: they add up.\nTouch a spot: the radio goes to its frequency and mode.\nHold a spot to see more.\nThe dial is still yours. The app does not transmit." } },
{ { "FUENTES", "SOURCES" }, {
    "#CLUSTERS\n`DXFN` (DXFUN), `URE`, `VE7C` (VE7CC), `RBN`, `NC7J` y `OTRO`, el que tú pongas en `MENU`. Dos a la vez como mucho. Entran con tu indicativo.\n#WEBS\n`POTA`, `SOTA`, `WWFF`, `DXSU` (DX Summit) y `HOLE` (Spothole). Se piden cada minuto y medio. `SOTA` también sale de Spothole.\n#COLORES\nVerde: funciona. Amarillo: en ello. Rojo: no contesta; prueba sola otra vez.",
    "#CLUSTERS\n`DXFN` (DXFUN), `URE`, `VE7C` (VE7CC), `RBN`, `NC7J` and `OTRO`, the one you set in `MENU`. Two at a time at most. They get your callsign.\n#WEBS\n`POTA`, `SOTA`, `WWFF`, `DXSU` (DX Summit) and `HOLE` (Spothole). Refreshed every minute and a half. `SOTA` comes from Spothole too.\n#COLORS\nGreen: it works. Yellow: connecting. Red: no answer; it tries again by itself." } },
{ { "LA LISTA", "THE LIST" }, {
    "Hora UTC, frecuencia, indicativo, modo, país y comentario. Lo nuevo, arriba. Se borra a la hora.\n#EL COLOR DEL INDICATIVO\nVerde: no está en tu log. Blanco: lo tienes en otra banda. Gris: ya lo tienes en esta.\nMira `FT8LOG.ADI` y `LINCELOG.ADI`.\n#EL MODO\nSi el spot no lo dice, se saca de la frecuencia. Puede fallar.",
    "UTC time, frequency, callsign, mode, country and comment. New ones on top. They go after an hour.\n#THE COLOR OF THE CALLSIGN\nGreen: not in your log. White: worked on another band. Grey: worked on this one.\nIt reads `FT8LOG.ADI` and `LINCELOG.ADI`.\n#THE MODE\nIf the spot does not give it, it comes from the frequency. It can be wrong." } },
{ { "FILTROS", "FILTERS" }, {
    "Toca `FILTROS`. Marca las bandas, los modos y los continentes que quieras ver. Sin nada marcado, salen todos.\n`ACTIVACIONES`: solo los que llevan referencia (POTA, SOTA, WWFF).\n`NO HECHOS`: quita los que ya tienes en esa banda.",
    "Touch `FILTERS`. Mark the bands, modes and continents you want. With nothing marked, you see all.\n`ACTIVATIONS`: only those with a reference (POTA, SOTA, WWFF).\n`NOT WORKED`: hides those you already have on that band." } },
{ { "MANDAR UN SPOT", "SEND A SPOT" }, {
    "Toca `SPOT`. Escribe el indicativo y, si quieres, un comentario.\nVa con la frecuencia que tenga la radio. Te lo enseña antes y te pregunta.\nHace falta un cluster en verde. El `RBN` no admite spots.",
    "Touch `SPOT`. Type the callsign and, if you want, a comment.\nIt goes with the frequency of the radio. You see it first and it asks you.\nYou need a cluster in green. The `RBN` does not take spots." } },
{ { 0 }, { 0 } } };
