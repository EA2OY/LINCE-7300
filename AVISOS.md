# Avisos y licencias

## Proyecto no oficial
LINCE 7300 no está hecho, aprobado ni apoyado por Icom Inc. «Icom» e «IC-7300» son marcas de Icom Inc. y se usan solo para
identificar la radio.

## Sin firmware de Icom
Aquí no hay firmware de Icom, ni entero ni en parte, ni archivos para grabar en la radio (`mod.dat`, `.ICM`). Cada persona descarga el
oficial y compila en su ordenador. **No adjuntes esos archivos en Issues ni en Pull Requests**: se borrarán. En las capturas se ve la
interfaz de la radio, que es de Icom.

## Licencias
| Parte | Licencia |
|---|---|
| El conjunto, las apps (`mods/`) y la documentación | [GPL-3.0-only](LICENSE) |
| `herramientas/*.py` y `tests/*.py` marcados `GPL-2.0-only`, que usan el emulador | [GPL-2.0-only](LICENSES/GPL-2.0-only.txt) |
| `parches/sdk-voz-larga.patch` | La de los archivos que cambia, de [ic_cfw_apps](https://github.com/JJ1BBY/ic_cfw_apps) |

La licencia de cada archivo está en su primera línea (`SPDX`).

## Código de otros
| Qué | De quién | Licencia |
|---|---|---|
| App FT8 de partida ([detalle](mods/ft8/AVISO.md)) | JJ1BBY, `ic_cfw_apps` | [MIT](LICENSES/MIT-ic_cfw_apps.txt) |
| ft8_lib | Kārlis Goba | [MIT](mods/ft8/LICENSE-ft8_lib.txt) |
| Datos del modo FT2 | Decodium 4 Core Shannon, IU8LMC | GPLv3 |
| Decodificadores de NAVTEX, SSTV, fax y CW | FÉNIX para mcHF, EA2OY | GPLv3 |
| WSPR, escrito siguiendo el método de `wsprd` | K9AN y K1JT, WSJT-X | GPLv3 |
| Olivia, a partir de fldigi | Pawel Jalocha, W1HKJ y otros | GPLv3 |

Al compilar se descargan aparte el cargador, el SDK y el emulador de JJ1BBY, y el compilador de Arm, cada uno con su licencia.
