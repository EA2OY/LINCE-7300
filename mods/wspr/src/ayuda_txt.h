/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de WSPR, balizas y calibrar. Ver comun/ayuda.h */
#include "../../comun/ayuda_comun.h"
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "WSPR son balizas muy débiles. Sirven para saber hasta dónde llega tu señal.\n"
    "1. Pon la radio en hora, con 1 s de error o menos.\n2. Abre `MENU`, `BANDA` y toca una banda.\n3. Espera a un minuto par y dos minutos más. Entonces sale la lista.\nLa radio va sola al abrir la app y al elegir modo. Se quita en `BANDA`.\n"
    "El botón de la izquierda cambia entre `WSPR`, `CALIBRAR` y `BALIZAS`.",
    "WSPR stations are very weak beacons. They show how far your signal goes.\n"
    "1. Set the radio's clock to within 1 s.\n2. Open `MENU`, `BAND` and touch a band.\n3. Wait for an even minute and two minutes more. Then the list appears.\nThe radio tunes itself when you open the app or choose a mode. Turn it off in `BAND`.\n"
    "The left button changes between `WSPR`, `CALIBRATE` and `BEACONS`." } },
{ { "TRANSMITIR WSPR", "TRANSMIT WSPR" }, {
    "1. Pon en la radio una potencia de 5 W o menos.\n2. Toca `TX`. Pon en `ANUNCIA` esa misma potencia. Este dato no cambia la de la radio.\n3. Elige el tanto por ciento del tiempo. Con 20 % emite uno de cada cinco turnos.\n4. Toca `ACTIVAR`. Empieza en el siguiente minuto par y dura 111 s.\n"
    "`PARAR` la quita. Al abrir la app está siempre apagada.\nHacen falta indicativo y locator. No admite indicativos con barra.",
    "1. Set the radio's power to 5 W or less.\n2. Touch `TX`. Set the same power in `ANNOUNCES`. This item does not change the radio's power.\n3. Choose the percentage of time. With 20 % it sends in one of five slots.\n4. Touch `START`. It begins at the next even minute and takes 111 s.\n"
    "`STOP` turns it off. It is always off when you open the app.\nIt needs a callsign and a grid. A callsign with a slash is not valid." } },
AY_RADIO,
{ { "SALTOS DE BANDA", "BAND HOPPING" }, {
    "Abre `MENU`, `SALTOS Y RESUMEN`.\nToca cada banda hasta que ponga lo que quieres:\n`NO`: no la usa.\n`OYE`: solo recibe.\n`OYE Y EMITE`: recibe y transmite.\n"
    "La radio cambia de banda cada dos minutos.\nLa antena tiene que servir para todas las bandas en las que emites. La app no lo puede comprobar.\n"
    "`RESUMEN` dice cuántas estaciones has oído en cada banda, y la más lejana.",
    "Open `MENU`, `BAND HOPPING`.\nTouch each band until it shows what you want:\n`NO`: not used.\n`RX`: receives only.\n`RX AND TX`: receives and transmits.\n"
    "The radio changes band every two minutes.\nThe antenna must suit every band on which you transmit. The app cannot check it.\n"
    "`SUMMARY` tells how many stations you heard on each band, and the farthest one." } },
{ { "BALIZAS", "BEACONS" }, {
    "Hay 18 balizas NCDXF en el mundo. Transmiten por turnos en 14100, 18110, 21150, 24930 y 28200 kHz.\n"
    "1. Pon la radio en hora.\n2. Elige `BALIZAS` y una banda.\n3. La app dice qué baliza toca, si la oyes y su rumbo.\nEl cuadro enseña qué bandas están abiertas. Una baliza puede estar apagada.",
    "There are 18 NCDXF beacons in the world. They take turns on 14100, 18110, 21150, 24930 and 28200 kHz.\n"
    "1. Set the radio's clock.\n2. Choose `BEACONS` and a band.\n3. The app tells which beacon is on, if you hear it and its heading.\nThe chart shows which bands are open. A beacon can be off the air." } },
{ { "CALIBRAR", "CALIBRATE" }, {
    "Mide el error de frecuencia de la radio.\n1. Elige `CALIBRAR`.\n2. Elige en `BANDA` una emisora patrón, RWM o WWV.\n3. Espera a que salga el resultado en hercios.\n"
    "Para usar otra emisora, pon `USB` y el dial 1 kHz por debajo.\nLa app no corrige nada. Cambia el ajuste en el menú de la radio.",
    "It measures the frequency error of the radio.\n1. Choose `CALIBRATE`.\n2. In `BAND`, choose a standard station, RWM or WWV.\n3. Wait for the result in hertz.\n"
    "To use another station, set `USB` and the dial 1 kHz below it.\nThe app corrects nothing. Change the setting in the radio's menu." } },
AY_PANTALLA,
{ { "ARCHIVOS", "FILES" }, {
    "`WSPR.TXT`, en la carpeta IC-7300 de la SD, guarda lo que oyes.\nLa app no envía nada a WSPRnet: la radio no tiene internet.",
    "`WSPR.TXT`, in the IC-7300 folder of the SD card, keeps what you hear.\nThe app sends nothing to WSPRnet: the radio has no internet." } },
{ { 0 }, { 0 } } };
