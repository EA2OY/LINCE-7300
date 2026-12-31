/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de NAVTEX y DSC. Ver comun/ayuda.h */
#include "../../comun/ayuda_comun.h"
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "La app recibe avisos para los barcos. No transmite.\n1. Abre `MENU`, `BANDA`.\n2. Toca una frecuencia de `NAVTEX` o de `DSC`. La app pone la radio.\n3. Espera. Los avisos salen en la pantalla.\nLa radio va sola al abrir la app y al elegir modo. Se quita en `BANDA`.\n"
    "Las flechas muestran los anteriores.\nEsta app no sustituye al equipo de seguridad de un barco. Si oyes un socorro real, avisa a Salvamento Marítimo.",
    "The app receives messages for ships. It does not transmit.\n1. Open `MENU`, `BAND`.\n2. Touch a `NAVTEX` or a `DSC` frequency. The app sets the radio.\n3. Wait. The messages appear on the screen.\nThe radio tunes itself when you open the app or choose a mode. Turn it off in `BAND`.\n"
    "The arrows show earlier messages.\nThis app does not replace the safety equipment of a ship. If you hear a real distress call, tell the coastguard." } },
{ { "NAVTEX", "NAVTEX" }, {
    "518 kHz: en inglés.\n490 kHz: en el idioma del país.\n4209,5 kHz: para zonas lejanas.\nCada estación emite diez minutos cada cuatro horas. De noche se oyen más.\n"
    "Naranja: salvamento.\nAmarillo: temporal o peligro.\nUn aviso repetido sale una sola vez.\nA mano: `USB` y el dial 1,7 kHz por debajo. Para 518, pon 516,3.",
    "518 kHz: in English.\n490 kHz: in the local language.\n4209.5 kHz: for distant areas.\nEach station transmits ten minutes every four hours. You hear more at night.\n"
    "Orange: rescue.\nYellow: gale or danger.\nA repeated message appears only once.\nBy hand: `USB` and the dial 1.7 kHz below. For 518, set 516.3." } },
{ { "ELEGIR AVISOS", "CHOOSE MESSAGES" }, {
    "Abre `MENU`, `FILTROS`.\nToca los tipos de aviso que quieres ver.\n`ESTACIONES` elige las emisoras por su letra.\n"
    "Los avisos de seguridad (A, B, D y L) salen siempre.\nLo que no se ve también se guarda en la SD.",
    "Open `MENU`, `FILTERS`.\nTouch the message types that you want to see.\n`STATIONS` chooses the stations by letter.\n"
    "Safety messages (A, B, D and L) always appear.\nHidden messages are also saved on the SD card." } },
{ { "DSC", "DSC" }, {
    "DSC son llamadas digitales de barcos y de estaciones de tierra.\nLa app dice quién llama, su país, el motivo y la posición.\n"
    "Casi todo lo que oyes son pruebas.\nElige la frecuencia en `BANDA`: 2187,5, 4207,5, 6312, 8414,5, 12577 o 16804,5 kHz.",
    "DSC messages are digital calls from ships and shore stations.\nThe app tells who calls, the country, the reason and the position.\n"
    "Most of what you hear are tests.\nChoose the frequency in `BAND`: 2187.5, 4207.5, 6312, 8414.5, 12577 or 16804.5 kHz." } },
AY_PANTALLA,
{ { "ARCHIVOS", "FILES" }, {
    "Están en la carpeta IC-7300 de la SD.\n`NAVTEX.TXT`: los avisos, también los incompletos.\n`DSC.TXT`: las llamadas.\n`MENU`, `BORRAR TEXTO` limpia la pantalla. No borra los archivos.",
    "They are in the IC-7300 folder of the SD card.\n`NAVTEX.TXT`: the messages, also incomplete ones.\n`DSC.TXT`: the calls.\n`MENU`, `CLEAR TEXT` clears the screen. It does not delete the files." } },
{ { 0 }, { 0 } } };
