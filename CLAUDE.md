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

## Estado (26-12-2026)
- Nueve apps, en español e inglés y con el mismo menú (`mods/comun/`): FT8/FT4/FT2, NAVTEX, CW/RTTY/PSK/Olivia, JS8, SSTV/fax, WSPR/balizas/calibración, JTTY, NAVTEX/DSC, MORSE y JUEGOS. No transmiten NAVTEX, DSC, el fax, MORSE ni JUEGOS.
- **26-12-2026: EA2OY confirma que la 0.4 funciona en su IC-7300 real.** Da por buenas las versiones siguientes; aun así, decir siempre qué se ha probado en radio y qué solo en el emulador.
- Publicada la `v0.4-beta` en GitHub: todo lo de `docs/PENDIENTE-0.4.md` hasta el punto 29. En la SD van también `JS8.BIN` y `FT8\CTY.BIN`.
- En las notas de cada versión: antes de grabar hay que volver a la oficial (la versión debe poner `1.43`, sin `CFW`), o se borra la copia oficial.
- Para otra versión: `docs/TECNICO.md`, apartado Instalador. Solo se sube el ZIP que genera.

- La 0.5 añade MORSE y JUEGOS, con sonido por el altavoz (`parches/sdk-sonido.patch`). Cambia el cargador: hay que grabar `mod.dat`.

## Pendiente
1. Oír en la radio real el sonido de MORSE y JUEGOS (el emulador no lo puede confirmar).
2. Medir la transmisión de cada modo con carga artificial.
3. Cargar los canales CB cuando la radio esté conectada por USB (`docs/MEMORIAS-CB.md`).
4. JS8 y JTTY: cruzarlos con JS8Call y WSJT-X de verdad, por radio o por cable.
5. Juegos que faltan, DOOM y ports: `docs/PENDIENTE-0.4.md`, puntos 31 a 34.
