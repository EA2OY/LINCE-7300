# LINCE 0.8: estado y relevo

Rama `feat/v0.8`. Empezada el 30-12-2026. Quien siga: leer antes `CLAUDE.md` y `docs/TECNICO.md`.
Nada se publica, ni se sube a `main`, ni se mueve una etiqueta sin el sí de EA2OY.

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
| 11b | SELCAL, reloj CHU/WWV, Feld-Hell y LQ8/LQ4/LQ2 | hecho y probado en el emulador. Sin hacer: MFSK y THOR (eran opcionales) y LQ16 (pide turnos de 30 s) |
| 12 | Neo Geo | el ensayo pasó el 60 % y se ha hecho la app, sin sonido. Probada en el emulador al paso de la radio |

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
| LQ | `mods/lq` (usa el código de `mods/ft8`) | `probar_lq.py LQ8 contesta`, `LQ4 llama`, `LQ2 contesta`...; antes, en el PC, `tests/test_lq.py` |
| EMULA NEO | `mods/neogeo` (usa el armazón de `mods/emula`) | `probar_neogeo.py JUEGO.neo`; en el PC, `tests/neogeo/ensayo.py` |

## Lo que solo se puede ver en la radio
- AUDIO LAB: si el notch cae donde se toca (la cuenta es -1040 a 4040 Hz en SSB) y si el audio que ve la app va detrás del notch.
- ESCÁNER: si 90 ms bastan para que el S-meter se asiente al cambiar de frecuencia.
- FONÍA: el volumen al oír lo grabado y el nivel al transmitir los WAV.
- APRS: 300 baudios en 30 m, y FM a 1200.
- SELCAL: que el aviso se oiga, y las frecuencias de cada zona.
- RELOJ: el retraso del audio (va restado a ojo) y WWV en AM, con sus 100 Hz.
- FELD-HELL y LQ: cruzarlos con otra estación o con sus programas del ordenador.
- EMULA NEO: si la tarjeta da abasto. El emulador no imita lo que tarda en leer.
