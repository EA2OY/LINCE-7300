/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: la ayuda de SSTV y fax. Ver comun/ayuda.h */
#include "../../comun/ayuda_comun.h"
const Ay_Tema ay_temas[] = {
{ { "EMPEZAR", "START HERE" }, {
    "La app recibe fotos (SSTV) y mapas del tiempo (fax). Los guarda en la SD.\n"
    "1. Toca el botón de modo y elige `SSTV` o un `FAX`.\n2. Abre `MENU`, `BANDA` y toca una banda. La app pone la frecuencia y USB o LSB.\n3. Espera. La imagen empieza sola.\nLa radio va sola al abrir la app y al elegir modo. Se quita en `BANDA`.\n"
    "`VER` abre la imagen a pantalla completa. `EXIT` vuelve.",
    "The app receives pictures (SSTV) and weather maps (fax). It saves them on the SD card.\n"
    "1. Touch the mode button and choose `SSTV` or a `FAX`.\n2. Open `MENU`, `BAND` and touch a band. The app sets the frequency and USB or LSB.\n3. Wait. The picture starts by itself.\nThe radio tunes itself when you open the app or choose a mode. Turn it off in `BAND`.\n"
    "`OPEN` shows the picture on the full screen. `EXIT` goes back." } },
{ { "RECIBIR SSTV", "RECEIVE SSTV" }, {
    "Deja `AUTO`: la app reconoce el modo.\nSi la foto ya ha empezado, toca `AUTO` y elige el modo a mano.\n"
    "Lee Robot 36 y 72, Martin M1 y M2, Scottie S1, S2 y DX, PD 50 a 290 y SC2-180.\nGuarda `SSTV_fecha.BMP`.",
    "Leave `AUTO`: the app finds the mode.\nIf the picture has already started, touch `AUTO` and choose the mode by hand.\n"
    "It reads Robot 36 and 72, Martin M1 and M2, Scottie S1, S2 and DX, PD 50 to 290 and SC2-180.\nIt saves `SSTV_date.BMP`." } },
{ { "TRANSMITIR SSTV", "TRANSMIT SSTV" }, {
    "1. Abre `MENU`, `TRANSMITIR`.\n2. El primer botón elige la foto: la última recibida o una tuya.\n3. El segundo botón elige el modo.\n4. `TEXTO` elige lo que se escribe en la foto.\n5. Toca `EMITIR`. `PARAR` corta.\n"
    "Dura de 37 s (Robot 36) a casi 5 minutos (PD 290).\nCon esta página abierta, la app no recibe.\nEn 40 y 80 m, pon `LSB`. En las demás bandas, `USB`.",
    "1. Open `MENU`, `TRANSMIT`.\n2. The first button chooses the picture: the last one received or one of yours.\n3. The second button chooses the mode.\n4. `TEXT` chooses what is written on the picture.\n5. Touch `SEND`. `STOP` ends it.\n"
    "It takes from 37 s (Robot 36) to almost 5 minutes (PD 290).\nWith this page open, the app does not receive.\nOn 40 and 80 m, set `LSB`. On the other bands, `USB`." } },
AY_RADIO,
{ { "TUS FOTOS", "YOUR PICTURES" }, {
    "1. Abre la foto en el ordenador. En Paint, elige Guardar como, Imagen BMP, 24 bits.\n2. Llámala `SSTVTX1.BMP`. Valen los números del 1 al 9.\n3. Cópiala en la carpeta IC-7300 de la SD.\n"
    "La app recorta la foto por el centro si hace falta.",
    "1. Open the picture on a computer. In Paint, choose Save as, BMP picture, 24-bit.\n2. Name it `SSTVTX1.BMP`. Numbers 1 to 9 are valid.\n3. Copy it to the IC-7300 folder of the SD card.\n"
    "The app cuts the picture around its center if needed." } },
{ { "TEXTO Y FSKID", "TEXT AND FSKID" }, {
    "En `TRANSMITIR`, toca `TEXTO`.\nElige: CQ, contestar a una estación, su informe, 73 o un texto tuyo.\nAhí pones o quitas tu indicativo en la foto.\n"
    "`FSKID` envía tu indicativo en tonos al final. Otros programas lo leen solos.",
    "In `TRANSMIT`, touch `TEXT`.\nChoose: CQ, an answer, a report, 73 or your own text.\nThere you can also put your callsign on the picture or remove it.\n"
    "`FSKID` sends your callsign in tones at the end. Other programs read it." } },
{ { "GALERIA", "GALLERY" }, {
    "Abre `MENU`, `GALERIA`.\nSalen las últimas 64 imágenes con su hora y su frecuencia. También el indicativo, si vino con FSKID.\n"
    "`ANTERIOR` y `SIGUIENTE` pasan de una a otra.\n`ENVIAR` lleva la foto a la página de transmitir.",
    "Open `MENU`, `GALLERY`.\nIt shows the last 64 pictures with their time and frequency. Also the callsign, if it came with FSKID.\n"
    "`OLDER` and `NEWER` change the picture.\n`SEND THIS` takes the picture to the transmit page." } },
{ { "RECIBIR FAX", "RECEIVE FAX" }, {
    "Elige el modo `FAX 120`. Es el normal.\nElige la emisora en `BANDA`. A mano: `USB` y el dial 1,9 kHz por debajo de la frecuencia publicada.\n"
    "El mapa empieza y para solo. Si ya ha empezado, toca `VER` y `EMPEZAR`.\nSi el mapa sale partido, toca el borde para centrarlo.\n`AMPLIAR`: arrastra para ver los detalles.\nGuarda `FAX_fecha.BMP`. El fax no se transmite.",
    "Choose the mode `FAX 120`. It is the usual one.\nChoose the station in `BAND`. By hand: `USB` and the dial 1.9 kHz below the published frequency.\n"
    "The map starts and stops by itself. If it has already started, touch `OPEN` and `START`.\nIf the map is split, touch its edge to center it.\n`ZOOM`: drag to see the details.\nIt saves `FAX_date.BMP`. The app does not transmit fax." } },
{ { "HORARIOS DE FAX", "FAX SCHEDULES" }, {
    "En modo FAX, abre `MENU`, `HORARIOS DE FAX`.\nSalen los próximos mapas de Hamburgo (DWD) y Northwood (GYA), en hora UTC. En naranja, los que ya han empezado.\n"
    "Toca un mapa y después una frecuencia. La radio va a ella.\nSon horarios de 2022 y 2024 y pueden haber cambiado. Edita `FAXHORA.TXT` en el ordenador para corregirlos.",
    "In FAX mode, open `MENU`, `FAX SCHEDULES`.\nIt shows the next maps from Hamburg (DWD) and Northwood (GYA), in UTC. Orange: already started.\n"
    "Touch a map and then a frequency. The radio goes to it.\nThe schedules are from 2022 and 2024 and may be out of date. Edit `FAXHORA.TXT` on a computer to correct them." } },
{ { 0 }, { 0 } } };
