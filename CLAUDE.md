# LINCE 7300: notas para retomar el proyecto

Apps en la SD para la Icom IC-7300 **original** (no MK2), sobre el firmware oficial 1.43 y el cargador de JJ1BBY.
Quien retome esto, empiece por aquí. Responder en español sencillo.

## Dónde está cada cosa
- `docs/TECNICO.md`: cómo funciona, decisiones, qué se ha probado, cómo compilar y cómo probar en el emulador.
- `docs/USO.md`, `docs/INSTALACION.md`, `docs/DUDAS.md`: manuales. `docs/LINCE-7300-Manual.pdf` sale de ellos con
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

## Estado (24-12-2026)
- Cinco apps: FT8/FT4/FT2, NAVTEX, SSTV/fax, CW/Olivia y WSPR/calibración. Transmiten FT8/FT4/FT2, Olivia/Contestia, SSTV y WSPR.
- Probado en PC y emulador. **Nada probado todavía en una radio real.**

## Pendiente
1. Saber qué versión lleva la radio (`MENU > SET > Others > Information > Version`) y poner antes la 1.43 oficial si hace falta.
2. Grabar y probar primero sin transmitir; la primera transmisión, con carga artificial.
3. Cargar los canales CB cuando la radio esté conectada por USB (`docs/MEMORIAS-CB.md`).
4. Después de probarlo en la radio, publicar el instalador como versión en GitHub (`docs/TECNICO.md`, apartado Instalador) y actualizar el README.
5. Posible: JS8.
