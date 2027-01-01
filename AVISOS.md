# Avisos y licencias

## Proyecto no oficial
LINCE 7300 no está hecho, aprobado ni apoyado por Icom Inc. «Icom» e «IC-7300» son marcas de Icom Inc. y se usan solo para
identificar la radio.

## Descargo de responsabilidad
LINCE 7300 se ofrece gratis, «tal cual» y **sin garantía de ningún tipo**, como dicen los apartados 15 y 16 de la [GPL v3](LICENSE).

- **Lo instalas y lo usas por tu cuenta y riesgo.** Grabar un firmware no oficial puede dejar la radio inutilizada, averiarla, borrar
  ajustes o memorias, o hacerte perder la garantía del fabricante.
- **Solo se ha probado en una radio real, la de EA2OY: se instala, arranca y funciona.** Lo demás está probado en un emulador. Nada de eso asegura que en la tuya funcione igual.
- **Transmitir es responsabilidad de quien opera:** la licencia, la frecuencia, la potencia, la antena, la temperatura del equipo y las
  interferencias. Que la radio deje transmitir en un sitio no significa que esté permitido.
- **No sirve para emergencias** ni para nada donde un fallo ponga en peligro a personas o bienes. Tampoco uses sus avisos NAVTEX para navegar.
- **En la medida en que lo permita la ley**, ni EA2OY, ni quienes colaboren, ni los autores de los proyectos en que se basa responden de
  daños directos o indirectos: averías, reparaciones, pérdida de datos o de garantía, interferencias o sanciones.

Si no estás de acuerdo o no puedes asumir el riesgo, no lo instales.

### Disclaimer
LINCE 7300 is provided free of charge, "as is", with **no warranty of any kind** (sections 15 and 16 of the [GPL v3](LICENSE)). You install and
use it **at your own risk**. Unofficial firmware can brick or damage your radio, erase settings or void its warranty. It has been
tested on one real radio only, and only that it installs, starts up and opens the apps. You alone are responsible for your transmissions and for following your licence. Do not rely on it for
emergencies or navigation. To the extent permitted by law, neither EA2OY, nor contributors, nor the authors of the projects it builds on
are liable for any direct or indirect damage arising from its use. If you do not accept this, do not install it.

## Sin firmware de Icom
Aquí no hay firmware de Icom, ni entero ni en parte, ni el archivo que se graba en la radio (`mod.dat`). Cada persona descarga el
oficial y le añade LINCE en su ordenador, compilando o con el instalador. El instalador lleva solo las apps, el cargador y los bytes que
cambian. **No adjuntes `.dat` ni `mod.dat` en Issues ni en Pull Requests**: se borrarán. En las capturas se ve la
interfaz de la radio, que es de Icom.

## Licencias
| Parte | Licencia |
|---|---|
| El conjunto, las apps (`mods/`) y la documentación | [GPL-3.0-only](LICENSE) |
| `herramientas/*.py` y `tests/*.py` marcados `GPL-2.0-only`, que usan el emulador | [GPL-2.0-only](LICENSES/GPL-2.0-only.txt) |
| El instalador (`herramientas/instalador/`), que sigue el formato de [ic705-emulator](https://github.com/JJ1BBY/ic705-emulator) | [GPL-2.0-only](LICENSES/GPL-2.0-only.txt) |
| Los de `parches/` (`sdk-*.patch`) | La de los archivos que cambia, de [ic_cfw_apps](https://github.com/JJ1BBY/ic_cfw_apps) |

La licencia de cada archivo está en su primera línea (`SPDX`).

## Código de otros
| Qué | De quién | Licencia |
|---|---|---|
| App FT8 de partida ([detalle](mods/ft8/AVISO.md)) | JJ1BBY, `ic_cfw_apps` | [MIT](LICENSES/MIT-ic_cfw_apps.txt) |
| Tabla de países de FT8 (`mods/ft8/CTY.BIN`), sacada de [cty.dat](https://www.country-files.com/) | Jim Reisert, AD1C | [MIT](LICENSES/MIT-cty.txt) |
| Receptor de DSC (`mods/navtex/src/dsc*.c`), a partir de [x6100_gui](https://github.com/gdyuldin/x6100_gui) | Hany El Imam, 1KO125 | [LGPL-2.1 o posterior](LICENSES/LGPL-2.1-x6100.txt) |
| LQ8, LQ4, LQ2 y LQ16 (`mods/lq`): formato y tablas de [lq_lib](https://github.com/lquesada/lq_lib) | Luis Quesada, HB9IPH | [MIT](mods/lq/LICENSE-lq_lib.txt) |
| Mapa de DX MAP, simplificado de [Natural Earth](https://www.naturalearthdata.com/) | Natural Earth | Dominio público |
| ft8_lib | Kārlis Goba | [MIT](mods/ft8/LICENSE-ft8_lib.txt) |
| Datos del modo FT2 | Decodium 4 Core Shannon, IU8LMC | GPLv3 |
| Decodificadores de NAVTEX, SSTV, fax y CW | FÉNIX para mcHF, EA2OY | GPLv3 |
| WSPR, escrito siguiendo el método de `wsprd` | K9AN y K1JT, WSJT-X | GPLv3 |
| JS8: formato, tabla de corrección y diccionario (`mods/js8/JS8.BIN`) de [JS8Call](http://js8call.com/), reescrito en C | Jordan Sherer, KN4CRD, y colaboradores; parte de WSJT-X (K1JT) | GPLv3 |
| JTTY (`mods/jtty/src/jt_trama.c`), a partir de [OpenX6100](https://github.com/gdyuldin/x6100_gui); el receptor sigue su método. El formato es de WSJT-X | Kris, SP2KMO; Joe Taylor, K1JT, y el equipo de WSJT-X | GPL-3.0 o posterior |
| RSID: formato y números de modo, comprobados con fldigi; el código es propio | Patrick Lindecker, F6CTE; W1HKJ | Solo el formato |
| KISS FFT, en FT8 y JS8 | Mark Borgerding | BSD-3-Clause |
| Formato FSKID de SSTV, comprobado con MMSSTV y slowrx; el código es propio | Makoto Mori, JE3HHT; Oona Räisänen, OH2EIQ | Solo el formato |
| Horarios de fax de fábrica, y los de WXFAX | [NOAA/NWS](https://www.weather.gov/media/marine/rfax.pdf) | Dominio público |
| Melodías de Bloques: Kalinka (Ivan Larionov, 1860) y Troika (danza popular rusa); los arreglos y las demás son de EA2OY | — | Dominio público; arreglos, GPLv3 |
| Letra Aileron, en casi todas las apps (`mods/comun/letra2.h` y `mods/comun/panel/letra.h`) | Sora Sagano | CC0 |
| Ideas de pantallas para ANTENA: [NanoVNA-H4 Breeze](https://github.com/ozzysv/NanoVNA-H4-Breeze); el código y el dibujo son propios | ozzysv y otros | Solo ideas |
| EMULA y EMULA NEO: los procesadores y las consolas son código propio; no lleva ROM ni BIOS de nadie | — | GPLv3 |
| EMULA NEO: cómo funcionan el chip de sonido y los chips de protección, según [MAME](https://github.com/mamedev/mame); el código es propio | El equipo de MAME | BSD-3-Clause |
| DOOM (`mods/doom`): motor de [GBADoom](https://github.com/doomhack/GBADoom), que sale de PrBoom, adaptado a la radio. La app no lleva niveles, dibujos ni sonidos del juego: van en el WAD, que pone cada uno | id Software; Lee Killough, Jess Haas, Nicolas Kalkhof, Colin Phipps, Florian Schulze y otros (Boom, MBF, PrBoom); doomhack; adaptación, EA2OY | GPL-2.0 o posterior; la app, GPLv3 |
| CARRERAS: coches, paisajes, rótulos y música propios | EA2OY | GPLv3 |
| Tabla Varicode de PSK31 | Peter Martinez, G3PLX | Especificación pública |
| Olivia, a partir de fldigi | Pawel Jalocha, W1HKJ y otros | GPLv3 |
| VOACAP (`mods/voacap`): idea inspirada en [OpenHamClock](https://github.com/accius/openhamclock) y protocolo público `fetchBandConditions.pl` de [Open HamClock Backend](https://github.com/openhamclock/voacap-service) (`ohb.hamclock.app`); el código y el dibujo son propios | accius, equipo de Open HamClock Backend | Solo idea y protocolo público |

Al compilar se descargan aparte el cargador, el SDK y el emulador de JJ1BBY, y el compilador de Arm, cada uno con su licencia.
