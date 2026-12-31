# LINCE 7300: notas para retomar el proyecto

Apps en la SD para la Icom IC-7300 **original** (no MK2), sobre el firmware oficial 1.43 y el cargador de JJ1BBY.
Quien retome esto, empiece por aquí. Responder en español sencillo.

## Dónde está cada cosa
- `docs/TECNICO.md`: cómo funciona, decisiones, qué se ha probado, cómo compilar y cómo probar en el emulador.
- `docs/USO.md` (y su resumen en inglés, `USAGE.en.md`), `docs/INSTALACION.md`, `docs/DUDAS.md`: manuales. `docs/LINCE-7300-Manual.pdf` sale de ellos con
  `herramientas/manual_pdf.py`: rehacerlo cuando cambien.
- `CHANGELOG.md`: cambios. `AVISOS.md`: licencias y autores.
- `mods/`: las apps. `herramientas/`: compilar y probar. `tests/`: pruebas en el PC. `memorias/`: canales CB por USB.
- `base/`, `firmware/` y `work/` no están en Git; `herramientas/compilar.ps1` prepara `base/`.

## Reglas
- No subir nunca firmware de Icom ni `mod.dat`. Las apps (`.ICM`) solo se reparten dentro del instalador, no en Git.
- No poner indicativos ni locators reales de fábrica. Sin indicativo no se transmite.
- No limitar bandas ni potencia: avisar, nunca bloquear.
- Cada cambio se prueba en el emulador. En la radio graba siempre su dueño.
- La hora se ajusta con varias estaciones, nunca con una sola, y sin tocar el reloj de la radio. Única excepción, pedida por EA2OY: el botón `PONER EN HORA` de RELOJ, con la hora de Internet y solo al tocarlo.
- Los documentos se actualizan con cada cambio.
- Los textos (pantalla y manuales), con las reglas de `docs/TECNICO.md`, "Los textos": frases cortas, una orden por frase, sin tono de IA.

## Estado (31-12-2026)
- **31-12-2026: publicada la `v0.9.1-beta`:** RELOJ pone en hora la radio. Cambia el cargador. Probada en el emulador; falta en la radio.
- **31-12-2026: publicada la `v0.9-beta`, con el sí de EA2OY. EA2OY la ha grabado y dice que funciona**, también con el ESP32 conectado, sin detalle por app. Su radio lleva la misma compilación que el ZIP. Treinta y tres apps. Cambia el cargador: hay que grabar `mod.dat`. Qué falta: `docs/PENDIENTE-0.9.md`.
- Nuevas en la 0.9: DX CLUSTER, NAVEGADOR y LINCE WEB. Internet por un ESP32 con LINCE Web (otro repositorio de EA2OY; `docs/LINCE-BUS.md`). LOGBOOK, DX MAP, APRS y RELOJ lo usan si está. Sin él, todo lo demás funciona.
- También en la 0.9: frecuencia automática al abrir una app digital o al elegir modo. Una vez; el dial queda libre. En los 11 metros no salta fuera.
- La memoria de las apps va justa: cada vez que crece el cargador hay que ver si caben EMULA y DOOM.
- **30-12-2026: publicada la `v0.8-beta`, con el sí de EA2OY.** EA2OY la ha grabado y dice que funciona, sin detalle por app. Qué falta y cómo se prueba: `docs/PENDIENTE-0.8.md`. Cambia el cargador: hay que grabar `mod.dat`.
- No mezclar nunca apps y `mod.dat` de compilaciones distintas.
- Nuevas en la 0.8: LQ, FELD-HELL, APRS, FONÍA, LOGBOOK, DX MAP, ESCÁNER, SELCAL, RELOJ, AUDIO LAB, PANEL I y EMULA NEO (en pruebas). Con ellas son treinta. Transmiten LQ, FELD-HELL, APRS, FONÍA y AUDIO LAB. FreeDV, descartado.
- También en la 0.8: LINCE-BUS (teclado, ratón, mandos y tarjeta por CI-V; `docs/LINCE-BUS.md`). Apagado de fábrica. El aparato de fuera es un ESP32 con LINCE Web. EMULA NEO ya tiene sonido y no pide BIOS.
- También en la 0.8 (encargo 06): JUEGOS para dos (dieciséis juegos), LQ16 y mandos USB cambiados en EMULA y EMULA NEO. La revisión, en `bugs-mejoras/specs/07-revision-del-encargo-06.md` (no está en Git).
- Las otras dieciocho apps, en inglés (de fábrica) y español: FT8/FT4/FT2, CW/RTTY/PSK/Olivia, JS8, SSTV/fax, WXFAX, WSPR/balizas/calibración, JTTY, NAVTEX/DSC, MORSE, JUEGOS, CARRERAS, EMULA, DOOM, ARCHIVOS, PANEL Y, PANEL K, PANEL X y ANTENA. De esas transmiten FT8, CW/RTTY/PSK/Olivia, JS8, SSTV, WSPR, JTTY y ANTENA; las demás, no.
- **27-12-2026: publicada la `v0.7-beta`, sin grabar aún en la radio de EA2OY.** Lo pedido está en `docs/PENDIENTE-0.7.md`. Probada solo en el emulador. En la SD va también `COCHES.BIN`; las ROM de EMULA las pone cada uno en `IC-7300\ROMS`, y no van nunca a Git ni al instalador.
- 27-12-2026: hecha la app DOOM (motor GBADoom), **sigue siendo la 0.7** (EA2OY no quiere subir la versión por DOOM). El mismo día se cambió el ZIP de la `v0.7-beta` por uno con DOOM, con su permiso, y se movió la etiqueta. El WAD lo pone cada uno en `IC-7300\DOOM`; no va nunca a Git ni al instalador, ni fotos con sus dibujos. En la SD va también `DOOM.BIN`.
- 27-12-2026: puesta en la SD de EA2OY la 0.7 con DOOM (la misma del ZIP publicado), con `DOOM1.WAD` y sus ROM. Grabada y probada.
- **27-12-2026: EA2OY prueba la 0.7 en su radio:** EMULA iba lento y el sonido se cortaba; en CARRERAS el dial va muy bien, pero el coche se veía girar al revés; faltaban botones físicos. Corregido y publicado el mismo día en la misma `v0.7-beta`, cambiando el ZIP con su permiso: EMULA más rápido, botones en el bloque de la derecha (`RIT`, `ΔTX`, `CLEAR`, `SPLIT`, `A/B`, `V/M`), pedales y freno de mano. Cambia el cargador (`parches/sdk-rapida.patch`): hay que grabar `mod.dat`. Falta que lo pruebe en la radio.
- La pantalla solo ve un dedo: en los juegos, pulgar izquierdo en la pantalla y derecho en las teclas de la derecha.
- **26-12-2026: EA2OY confirma que la 0.4 funciona en su IC-7300 real.** Da por buenas las versiones siguientes; aun así, decir siempre qué se ha probado en radio y qué solo en el emulador.
- Publicada la `v0.4-beta` en GitHub: todo lo de `docs/PENDIENTE-0.4.md` hasta el punto 29. En la SD van también `JS8.BIN` y `FT8\CTY.BIN`.
- En las notas de cada versión: decir que, si se graba encima de LINCE, se pierde la copia oficial de dentro.
- Para otra versión: `docs/TECNICO.md`, apartado Instalador. Solo se sube el ZIP que genera.

- 26-12-2026: publicada la `v0.5-beta`. Las grabaciones que ponga cada uno en su SD no van nunca a Git ni al instalador.
- La 0.5 añade MORSE y JUEGOS, con sonido por el altavoz (`parches/sdk-sonido.patch`) y JUEGOS con teclas y mandos (`parches/sdk-marco.patch`). Cambia el cargador: hay que grabar `mod.dat`.

- 26-12-2026: la primera compilación de la 0.5 arrancó en la radio de EA2OY y JUEGOS guardó allí un récord (`JUEGOS.REC`). Lo de después (mandos, WAV y perro) va en la 0.6.
- **26-12-2026: la 0.6 funciona en la radio de EA2OY, y el gesto de `POWER` para volver a la oficial, también.** No ha dicho si ha medido una antena con ANTENA. Publicada la `v0.6-beta`.
- Se puede grabar encima de LINCE. Volver antes a la oficial solo sirve para conservar su copia dentro de la radio: recomendarlo, no exigirlo.
- 26-12-2026: al ir a grabar la 0.6, la radio se quedó en `Mounting SD Card`. La SD estaba bien y en el emulador no se repite. Luego grabó sin problema; causa sin saber.
- La radio de EA2OY llevaba con la 0.6 una compilación suya, no la del ZIP publicado: las apps de una no abren con el `mod.dat` de la otra.
- Nuevo en la 0.6: pantalla grande, texto verde, ayuda en cada app (`mods/comun/ayuda.inc`) y Bloques con portada y modos.
- También en la 0.6: PANELES (manejar la radio al estilo de otros equipos: tres estilos, ventanas y rejilla `FUNC`; cómo son los de verdad, en `docs/PANELES-DISENO.md`), con `ic_civ` e `ic_scope` en el cargador (`parches/sdk-mando.patch`): hay que grabar `mod.dat`.
- También en la 0.6: ANTENA (analizador; **transmite para medir**), con `ic_meter` en el cargador (`parches/sdk-medidor.patch`). Autorizada por EA2OY.

## Pendiente
1. En la radio real: oír el sonido de MORSE y JUEGOS, ver si la sensibilidad del dial (`DIAL 3`) está bien y si la SD da abasto con los WAV de Bloques. En PANELES: el espectro de verdad, si va suelta y los medidores al transmitir.
2. Medir la transmisión de cada modo con carga artificial.
3. Cargar los canales CB cuando la radio esté conectada por USB (`docs/MEMORIAS-CB.md`).
4. JS8 y JTTY: cruzarlos con JS8Call y WSJT-X de verdad, por radio o por cable.
5. App CI-V para aparatos externos: conmutador de antenas con Arduino y memorias de CW desde fuera (`docs/PENDIENTE-0.4.md`, punto 35). Viable. **En espera del escrito del amigo: no programar nada antes.**
6. Juegos que faltan y ports: `docs/PENDIENTE-0.4.md`, puntos 31 a 34.
7. ANTENA en la radio, con carga artificial: primero `OPCIONES`, `MEDIDORES` a 5, 10, 30 y 50 W en RTTY (solo lee; guarda `ANTSONDA.CSV`); luego una medida de la app con 10 W. Con esos datos, ajustar esperas y topes de `medir.c`.
