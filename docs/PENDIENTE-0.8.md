# LINCE 0.8: estado y relevo

Rama `feat/v0.8`. Empezada el 30-12-2026. Quien siga: leer antes `CLAUDE.md` y `docs/TECNICO.md`.
**30-12-2026: EA2OY dice que funciona en su IC-7300,** sin detalle por app. Lleva una compilación suya, no la del ZIP.
**Publicada el 30-12-2026 como `v0.8-beta`,** con el sí de EA2OY.
Para la próxima: nada se publica, ni se sube a `main`, ni se mueve una etiqueta sin su sí.

## Lo pactado
| Nº | Qué | Estado |
|---|---|---|
| 1 | ANTENA: que transmita de verdad, temperatura, pestañas, hilo largo | hecho y probado en el emulador |
| 2 | FT8: locator y distancia montados, aviso de contacto guardado, `M.SCOPE` | hecho y probado en el emulador |
| 3 | CW: indicador de emisión, cambiar de modo con el dedo | hecho y probado en el emulador |
| 4 | Instalador en Windows 7 | hecho y probado en el emulador |
| 5 | Lista de apps: tope de 48 y `LINCE 0.8` arriba | hecho y probado en el emulador |
| 6 | Juegos, EMULA, DOOM y CARRERAS: silenciar el sonido de la radio | hecho y probado en el emulador |
| 7 | Paneles: dBm y espectro ×2 / ×4 | hecho y probado en el emulador |
| 8 | PANEL 7610, con la calidad de los otros tres | hecho y probado en el emulador |
| 9 | LOGBOOK (POTA, SOTA, WWFF...) y DX-MAP | hecho y probado en el emulador |
| 10 | FONÍA, AUDIO-LAB y ESCÁNER | hecho y probado en el emulador |
| 11 | APRS | hecho y probado en el emulador |
| 11b | SELCAL, reloj CHU/WWV, Feld-Hell y LQ8/LQ4/LQ2/LQ16 | hecho y probado en el emulador. Sin hacer: MFSK y THOR (eran opcionales) |
| 12 | Neo Geo | hecha, con sonido. 16 juegos arrancan en el emulador |
| 13 | LINCE-BUS (encargo 05): teclado, ratón, mandos y tarjeta por CI-V | lado de la radio, hecho y probado en el emulador. Falta el aparato de fuera |
| 14 | EMULA en 4:3 y pausa del espectro en los juegos | hecho y probado en el emulador |
| 15 | Encargo 06: JUEGOS para dos (nueve a la vez y siete por turnos), mandos cambiados en EMULA y EMULA NEO, LQ16 | hecho y probado en el emulador |

FreeDV: descartado por EA2OY.

## Apps nuevas y sus pruebas
| App | Carpeta | Prueba (`herramientas/`) |
|---|---|---|
| PANEL I | `mods/panel_i` | `probar_paneles.py i 1`, 2, 5, 6, 7, 10, 11; `probar_ayuda.py panel_i` |
| LOGBOOK | `mods/logbook` | `probar_logbook.py` 1, 2, 3; en el PC, `tests/test_logbook.c` |
| DX MAP | `mods/dxmap` | `probar_dxmap.py` |
| FONÍA PRO | `mods/fonia` | `probar_fonia.py` 1, 2 |
| AUDIO LAB | `mods/audiolab` | `probar_audiolab.py` 1, 2 |
| ESCÁNER | `mods/escaner` | `probar_escaner.py` 1, 2 |
| APRS | `mods/aprs` | `probar_aprs.py` 300, 1200; en el PC, `tests/test_aprs.py` |
| SELCAL | `mods/selcal` | `probar_selcal.py`; en el PC, `tests/test_reloj_selcal.py` |
| RELOJ | `mods/reloj` | `probar_reloj.py` chu, wwv; en el PC, `tests/test_reloj_selcal.py` |
| FELD-HELL | `mods/hell` | `probar_hell.py`; en el PC, `tests/test_hell.py` |
| LQ | `mods/lq` (usa el código de `mods/ft8`) | `probar_lq.py LQ8 contesta`, `LQ4 llama`, `LQ16 contesta`...; antes, en el PC, `tests/test_lq.py` |
| EMULA NEO | `mods/neogeo` (usa el armazón de `mods/emula`) | `probar_neogeo.py JUEGO.neo`; en el PC, `tests/neogeo/ensayo.py` |

## Lo que solo se puede ver en la radio
- AUDIO LAB: si el notch cae donde se toca (la cuenta es -1040 a 4040 Hz en SSB) y si el audio que ve la app va detrás del notch.
- ESCÁNER: si 90 ms bastan para que el S-meter se asiente al cambiar de frecuencia.
- FONÍA: el volumen al oír lo grabado y el nivel al transmitir los WAV.
- APRS: 300 baudios en 30 m, y FM a 1200.
- SELCAL: que el aviso se oiga, y las frecuencias de cada zona.
- RELOJ: el retraso del audio (va restado a ojo) y WWV en AM, con sus 100 Hz.
- FELD-HELL y LQ: cruzarlos con otra estación. LQ ya hace contactos con la biblioteca oficial `lq_lib` en el emulador.
- LINCE-BUS: el ritmo de verdad de los puertos, con la velocidad de CI-V que tenga puesta la radio.
- EMULA NEO: si la tarjeta da abasto. El emulador no imita lo que tarda en leer.

## Cómo se audita
La compilación y las pruebas están en `docs/TECNICO.md`, "Compilar" y "Pruebas en el emulador". Lo mínimo, en Git Bash desde la carpeta del proyecto:

```bash
powershell -ExecutionPolicy Bypass -File herramientas/compilar.ps1        # deja todo en work/out
export PYTHONIOENCODING=utf-8
base/venv/Scripts/python.exe herramientas/probar_todas.py work/out        # abre las treinta apps, dos vueltas
base/venv/Scripts/python.exe herramientas/probar_logbook.py 1 work/out    # y así cada app de la tabla
base/venv/Scripts/python.exe herramientas/probar_logbook.py 2 work/out en
```

- El último argumento es la carpeta de la compilación. Las fotos quedan en `work/prueba/`: hay que mirarlas, no basta con `PASS`.
- Variables, con la ruta completa: `ROMS` (cartuchos de `roms_prueba.py`), `WAD` (un `DOOM1.WAD`), `FT8PC` y `PCBIN` (programas del PC, ver TECNICO).
- Se pueden lanzar cinco o seis a la vez, pero nunca la misma prueba dos veces.
- El emulador corre más que la radio. Para juegos, `INSNS_PER_TICK` a 5; `probar_neogeo.py` ya lo hace.
- `construir.sh` borra las apps que hubiera en la carpeta. Las apps y el `mod.dat` tienen que salir de la misma compilación.
- Quien audite no arregla: apunta lo que vea en `docs/AUDITORIA-0.8.md`, con los pasos y la foto.
- No van a Git: firmware, `mod.dat`, ROM, WAD, grabaciones, ni fotos con dibujos de esos juegos.

## Lo que ya se ha pasado (30-12-2026, compilación final)
Todas con `PASS`: las treinta apps, dos vueltas, y su apertura con la lista en pantalla; contactos completos en FT8 y en los cuatro LQ; transmisión de Olivia, SSTV, WSPR, JS8 y JTTY; las doce apps nuevas; paneles, ANTENA, EMULA, DOOM, JUEGOS y CARRERAS; y arranque con tarjetas malas.
En esa ronda salió un fallo de verdad, ya corregido: DOOM se quedaba sin memoria y no encontraba el WAD.

También: grabar el `mod.dat` desde la oficial, con un corte de luz a mitad, y volver a la oficial con `POWER`.

**Sin probar:** el instalador en un Windows 7 de verdad.

## Límites que ya se saben
- **LQ16:** probado contra la biblioteca oficial, también a -21 dB. No contra una estación por radio.
- **JUEGOS para dos:** si las dos manos caben a gusto en los mandos, y si TWIN PBT corre como el dial, solo se ve en la radio.
- **EMULA NEO:** los juegos grandes no llegan a la velocidad completa. Metal Slug 4, sin probar jugando.
- **LINCE-BUS:** no se apaga app por app, y falta probarlo con un aparato de verdad.
- **Pausa del espectro:** con un corte de luz a mitad de un juego se queda apagado.
- **DX MAP:** el sitio de un contacto sin locator es el centro de su país.

## Cómo se publicó
1. Compilar en un clon limpio, `herramientas/hacer_instalador.py`, y probar el ZIP.
2. En las notas: si se graba encima de LINCE, se pierde la copia oficial de dentro.
3. Cambia el cargador: hay que grabar `mod.dat`.
