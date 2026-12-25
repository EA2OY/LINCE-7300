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
- La hora se ajusta con varias estaciones, nunca con una sola, y sin tocar el reloj de la radio.
- Los documentos se actualizan con cada cambio.

## Estado (25-12-2026)
- Seis apps, en español e inglés y con el mismo menú (`mods/comun/`): FT8/FT4/FT2, NAVTEX, SSTV/fax, JS8, CW/RTTY/PSK/Olivia y WSPR/calibración. Solo NAVTEX y el fax no transmiten.
- **26-12-2026: la 0.3 beta arranca en la IC-7300 real de EA2OY y las apps se abren.** Allí falta: recibir con antena, transmitir y volver a la oficial con `POWER`. Lo demás, en PC y emulador.
- Publicado el instalador `v0.3-beta` en GitHub (añade JS8 y el archivo `JS8.BIN` en la SD).
- En las notas de cada versión: antes de grabar hay que volver a la oficial (la versión debe poner `1.43`, sin `CFW`), o se borra la copia oficial.
- Para otra versión: `docs/TECNICO.md`, apartado Instalador. Solo se sube el ZIP que genera.

## Pendiente
1. Saber qué versión lleva la radio (`MENU > SET > Others > Information > Version`) y poner antes la 1.43 oficial si hace falta.
2. Grabar y probar primero sin transmitir; la primera transmisión, con carga artificial.
3. Cargar los canales CB cuando la radio esté conectada por USB (`docs/MEMORIAS-CB.md`).
4. JS8: cruzarlo con JS8Call de verdad, por radio o por cable.
