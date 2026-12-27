# Pendiente de la 0.7 (pedido por EA2OY, 26 y 27-12-2026)

1. Idioma: todas las apps empiezan en inglés; el botón dice IDIOMA / LANGUAGE; se guarda en `LINCE.SET`.
2. PANELES: una app por panel (`mods/panel_y`, `panel_k`, `panel_x`; lo común, en `mods/comun/panel`). Medidores con las escalas de la radio. Nada cortado. Botones de arriba más fáciles de tocar.
3. Paneles: cada botón y cada mando de la radio hace lo que le toca.
4. ANTENA: corregir la medida.
5. Repasar y pulir todas las apps.
6. Bloques: estudiar el juego que pasó EA2OY. Caída gradual y tiempo extra para girar la pieza antes de que se fije.
7. App de archivos completa, al estilo de las de Android: navegar por la SD, cortar, copiar, pegar, renombrar, borrar, carpetas, varios a la vez. Visores: fotos, ADIF, audio de la radio, texto, CSV y lo que generan las apps.
8. Emuladores de NES y Mega Drive, y otros si caben. Ajustes completos y gestor de ROM. Controles táctiles y físicos que no frustren: mirar cómo lo hacen los de móvil. Las ROM las pone cada uno; no se reparten.
9. DOOM con controles táctiles y físicos, si cabe y va fluido.
10. WXFAX fácil de encontrar (lo pidió un amigo). Otros modos o apps útiles.

## Carpetas de la SD: lo averiguado
Peticiones del firmware 1.43. Las de carpeta esperan con el código 0x44; las de archivo, con 0x46.
- `0x200BC2D0(ruta, &asa, opciones)` abre una carpeta, `0x200BC400(asa, &entrada)` lee la siguiente y `0x200BC328(asa)` la cierra. Probado en el emulador.
- Entrada: +8 puntero al nombre, +12 sitio que tiene (16 bits), +14 tipo (1 archivo, 2 carpeta, 3 nombre largo de la siguiente), +20 tamaño, +24 fecha, +36 atributos, +44 posición (hay que ponerla con la de +48 de la anterior).
- `0x200BC118(ruta, 0, opciones)` crea una carpeta.
- `0x200BC560(de, a)` cambia el nombre de un archivo (código 0x46; probado). `0x200BC1C8(ruta)` borra un archivo o una carpeta vacía. `0x200BC170(ruta, opciones)` borra una carpeta: si no está vacía, contesta -20.

## Pedido el 27-12-2026
11. Juego de carreras de coches: estudiar cuál es el libre más potente y bonito que se pueda llevar a la radio (mirar su licencia). Controles táctiles y físicos, el dial como volante. Música y efectos cuidados, con volumen aparte para cada uno.
12. ANTENA: que toda la app funcione sin errores de medida. Dos idiomas en todas las apps, inglés de fábrica.

## Cómo está (27-12-2026)
Hechos los puntos 1 a 8 y 10 a 12, probados en la radio emulada. Falta grabarlos en la radio y publicar, con el sí de EA2OY.

**DOOM (punto 9): parece viable, sin empezar.** GBADoom (https://github.com/doomhack/GBADoom, GPL) sale de PrBoom y funciona en una consola con 256 kB de memoria. Una app de aquí tiene 152 kB para programa y datos, más 1 MB y 256 kB de memoria aparte.
El WAD iría en la SD, leído a trozos, y lo pone cada uno; Freedoom es libre. Falta: permiso para bajar el código, pasar a Thumb-2 lo que esté en ensamblador, y ver si el programa cabe en 152 kB.

En la radio de verdad, mirar: el toque que abre cada app, el sonido de CARRERAS y EMULA, si EMULA va a su velocidad con Mega Drive, un fax de una emisora, y ANTENA con carga artificial.
