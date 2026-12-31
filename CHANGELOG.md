# Cambios

## 0.9.1 beta (31-12-2026)
**El cargador cambia: hay que grabar el `mod.dat` nuevo.** Lo de la 0.9 funciona en una IC-7300 real. Lo de esta lista está probado en la radio emulada.

- **RELOJ pone en hora la radio,** con la hora de Internet. Toca `PONER EN HORA`, mira que la fecha y la hora sean las tuyas y toca `PONER`.
  - Espera al cambio de minuto para clavar los segundos.
  - Sirve también si la radio ha perdido la fecha.
  - Solo cambia el reloj cuando se lo pides. Hace falta el ESP32 con [LINCE Web](https://github.com/EA2OY/Lince-Web).
  - El horario de verano lo cambias tú, con los botones de las horas.
- **LINCE WEB:** el aviso de versión nueva entiende números como `0.9.1`.
- **El cargador** deja que las apps cambien la fecha y la hora por CI-V (`parches/sdk-reloj.patch`).

## 0.9 beta (31-12-2026)
La radio, con Internet. Tres apps nuevas (ya son treinta y tres), y cada modo va solo a su frecuencia. **El cargador cambia: hay que grabar el `mod.dat` nuevo.**

**Funciona en una IC-7300 real, la de EA2OY.** También con el ESP32 y LINCE Web conectados.

Internet llega por un ESP32 con [LINCE Web](https://github.com/EA2OY/Lince-Web), conectado a `REMOTE` o por USB. **No es obligatorio:** sin él, las demás apps funcionan igual que antes. Solo DX CLUSTER, LINCE WEB y NAVEGADOR lo necesitan.

### Apps nuevas
- **DX CLUSTER.** Los spots de varias fuentes a la vez, en una sola lista.
  - Clusters: DXFUN, URE, VE7CC, RBN, NC7J y el que tú pongas. Dos a la vez. Webs: POTA, SOTA, WWFF, DX Summit y Spothole.
  - Toca un spot y la radio va a su frecuencia y a su modo.
  - Filtros por banda, modo, continente, activaciones y contactos que ya tienes. También manda spots, y pregunta antes.
- **NAVEGADOR.** Páginas web en la pantalla de la radio.
  - Entiende HTML5: títulos, listas, tablas, enlaces, formularios sencillos y fotos JPEG, PNG y BMP.
  - Siete tamaños de letra. El texto se reparte siempre a lo ancho. Se arrastra con el dedo y sigue solo, como en un móvil. Doble toque para ampliar.
  - Favoritos, historial, búsqueda y versión simplificada de las páginas grandes, con FrogFind.
  - No tiene JavaScript, ni vídeo, ni sesiones con clave. El ESP32 da los primeros 64 KB de cada página.
- **LINCE WEB.** Maneja el ESP32 desde la radio: red WiFi, claves, teclado y ratón, y puertas para el mando a distancia. Enseña un código QR para abrir su página en el móvil. Dice si hay una versión nueva de LINCE.

### Internet en las apps que ya estaban
- **La hora.** FT8, WSPR, JS8 y las demás apps toman la hora de Internet. El reloj de la radio no se toca. Se quita en LINCE WEB, `AJUSTES`.
- **LOGBOOK.** Busca el nombre y la ciudad de un indicativo en HamDB, HamQTH o QRZ. Sube los contactos a eQSL, y pregunta antes. Los de 11 metros no se suben.
- **DX MAP.** Enseña en el mapa quién te ha oído, según PSK Reporter. Y el estado del sol: flujo solar, A y K.
- **APRS.** Suma las estaciones de APRS-IS a las que oye la radio. Solo mira: no manda nada a Internet.
- **RELOJ.** Los datos del sol y la hora de Internet.

### La frecuencia, sola
- **Al abrir una app digital, o al elegir otro modo, la radio va a la frecuencia de trabajo más cercana.** Vale en FT8, FT4, FT2, LQ, JS8, JTTY, CW, RTTY, PSK, Olivia, SSTV, fax, WSPR, NAVTEX, FELD-HELL y APRS.
- Pasa una sola vez. Después el dial es tuyo. Si ya estás en una frecuencia del modo, no se mueve. De los 11 metros no te saca. NAVTEX va siempre a 518 kHz.
- Se quita en `MENU`, `BANDA`, `FRECUENCIA AUTOMATICA`.

### Arreglos
- **El dial quedaba parado al abrir algunas apps** (APRS, FELD-HELL, LOGBOOK, DX MAP y otras) hasta el primer toque en la pantalla. Ahora va suelto desde el principio.
- **LINCE-BUS:** al abrir una app desde fuera con la lista de apps en pantalla, la app se cargaba y no se veía. Ahora la lista se cierra sola.

### El cargador
- La radio puede preguntar por LINCE-BUS, no solo contestar: `ic_red_state`, `ic_red_ask`, `ic_red_got` e `ic_red_clock`. Está en `parches/sdk-red.patch`.
- La lista de apps tiene nueve páginas. Arriba pone `LINCE 0.9`.

## 0.8 beta (30-12-2026)
Doce apps nuevas (ya son treinta), juegos para dos, un cuarto panel y muchos arreglos. **El cargador cambia: hay que grabar el `mod.dat` nuevo.**

**Funciona en una IC-7300 real, la de EA2OY.** Cada función se ha probado además en el PC y en la radio emulada. Las apps que transmiten, la primera vez con carga artificial.

### Apps nuevas: modos digitales
- **LQ8, LQ4, LQ2 y LQ16.** Son los modos de Luis Quesada, HB9IPH. Se manejan como FT8: contestan, llaman y apuntan en el mismo `FT8LOG.ADI`.
  - Los turnos son de 15, 7,5, 3,75 y 30 segundos.
  - LQ16 oye señales unos 3 dB más débiles que LQ8. Transmite 25 segundos seguidos: baja la potencia.
  - Probados con contactos completos en el emulador. En LQ16, la otra estación era la biblioteca oficial `lq_lib`, también con una señal de −21 dB.
- **FELD-HELL.** El texto llega dibujado punto a punto y lo lees tú. Se entiende con mucho ruido. Tiene ajuste de inclinación y textos preparados para transmitir.
- **APRS.** Paquetes AX.25 a 300 baudios en HF y a 1200 en FM.
  - Estaciones oídas con distancia y rumbo, mensajes con acuse de recibo (hasta 5 intentos) y baliza cada 10 a 60 minutos.
  - No transmite hasta que tocas `TX NO` y lo confirmas. Al abrirla está siempre apagado.
- **SELCAL.** Descifra las llamadas de los controladores a los aviones en HF, con frecuencias por zonas. Puedes poner nombre a cada código. Solo recibe.

### Apps nuevas: fonía, registro y medida
- **FONÍA.** Guarda siempre el último minuto recibido: lo repites, o lo grabas en un WAV. También transmite tus mensajes de voz, con CQ automático y pausa de 3 a 15 segundos. Se para solo a las 100 veces.
- **LOGBOOK.** Cuaderno de contactos y activaciones: POTA, SOTA, WWFF, LLOTA y WWBOTA. Se escribe todo en una línea. Avisa de los repetidos, cuenta los que faltan y saca el archivo ADIF.
- **DX MAP.** Mapa del mundo con la línea gris, el rumbo, la distancia y tus últimos 600 contactos. También se ve centrado en tu antena.
- **ESCÁNER.** Recorre un rango o tu lista y se para en lo que sobresale del ruido. Lo apunta en un CSV y, si quieres, lo graba.
- **RELOJ.** Compara el reloj de la radio con las emisoras de hora CHU y WWV. Enseña el error; no cambia la hora.
- **AUDIO LAB.** Espectro del audio, notch con el dedo, generador de uno o dos tonos (transmite), comparar dos antenas y registro de la señal en CSV.

### Apps nuevas: panel y juegos
- **PANEL I.** El cuarto panel: dos VFO, medidores de barras y ocho teclas para el espectro.
- **EMULA NEO, en pruebas.** Abre juegos de cartucho en archivos `.NEO`, con sonido (Z80 e YM2610). Los juegos los pones tú en `IC-7300\ROMS`. No hace falta BIOS: lleva una propia, escrita para LINCE. Los juegos grandes van algo lentos y puede que alguno no arranque.

### Mejoras
- **JUEGOS, para dos.** Dieciséis juegos tienen el botón `2 JUGADORES`.
  - A la vez: Bloques, Serpiente, Flappy Icom, Ladrillos, Pong, Invasores, Asteroides, Patos y Rana.
  - Por turnos: ajedrez, damas, reversi, 4 en raya, tres en raya, hundir la flota y Parejas.
  - El jugador 1 usa TWIN PBT y las teclas de la izquierda. El 2 usa el dial y las de la derecha.
- **Paneles (los cuatro).** La señal en S o en dBm (aproximado), señales ×2 y ×4 en el espectro, vistas de uno o dos VFO, y una hoja con el ancho, los cortes, los graves, los agudos y el compresor de tu voz.
- **ANTENA.** Nuevo tipo `HILO LARGO`, que dice cuánto cortar o alargar en tanto por ciento. Pestañas más fáciles de tocar.
- **FT8, FT4 y FT2.** Un aviso verde confirma que el contacto se ha guardado. Si la tarjeta falla, también lo dice.
- **CW, RTTY, PSK y Olivia.** Se ve `TX` también al transmitir con el manipulador o con una memoria de la radio. Se cambia de modo con el dedo.
- **EMULA.** Imagen en 4:3, como en una tele.
- **JUEGOS, CARRERAS, DOOM y emuladores.** Un ajuste calla el sonido de la radio mientras juegas. Además se apagan el espectro, `NB`, `NR` y el notch automático, y al salir vuelven como estaban.
- **DOOM.** El menú entero se maneja con las teclas.
- **LINCE-BUS.** La radio ya entiende teclado, ratón, dos mandos y acceso a la tarjeta por CI-V, por `REMOTE` o por USB. **Falta el aparato que va en medio: todavía no existe.** Sale apagado de fábrica. El protocolo está en [LINCE-BUS.md](docs/LINCE-BUS.md), para quien quiera hacerlo.

### Arreglos
- **ANTENA podía no transmitir al medir.** Usaba `USB-D`, y con DATA la radio no coge el sonido de las memorias de voz. Ahora mide en `USB` o `LSB`.
- **ANTENA quita el compresor y el VOX** mientras mide, y luego los deja como estaban.
- **ANTENA paraba por temperatura antes de tiempo.** El límite era la mitad del medidor, y una radio normal ya pasa de ahí. Ahora es el 80 %, y también para si sube deprisa.
- **FT8: el locator y la distancia se montaban** uno encima del otro en los mensajes largos.
- **Modos digitales: el espectro de la radio tapaba la app.** Ahora se quita al abrirla.
- **Modos digitales: aviso si está puesto DATA.** En ese modo no salía el audio al transmitir.
- **Instalador en Windows 7.** Ya no falla con las versiones antiguas de PowerShell: si falta algo, dice qué es. Los errores salen también en inglés. Sin probar en un Windows 7 de verdad.

### El cargador
- La lista de apps admite 48 y tiene ocho páginas. Arriba pone `LINCE 0.8`.
- Dos parches nuevos sobre el cargador de JJ1BBY: `sdk-lista.patch` y `sdk-bus.patch`.

### Para programadores
- Quince pruebas automáticas nuevas para el emulador, y pruebas en el PC para LQ, APRS, FELD-HELL, SELCAL, LOGBOOK, el reloj y el chip YM2610.
- `herramientas/lincebus_pc.py`: ejemplo de LINCE-BUS que funciona desde un ordenador.
- El detalle está en la [guía técnica](docs/TECNICO.md).

### Lo que falta por saber
- La potencia, el audio y la temperatura al transmitir, medidos en una radio real.
- LQ, FELD-HELL y APRS, con otra estación por radio.
- La velocidad de la tarjeta con EMULA NEO.
- Si se va la luz a mitad de un juego, el espectro puede quedarse apagado: enciéndelo con `M.SCOPE`.

### Si vienes de otra versión
Copia la carpeta `IC-7300` entera y graba el `mod.dat` nuevo: las apps de una versión no abren con el `mod.dat` de otra. Tus ajustes, registros y partidas se quedan. Se puede grabar encima de LINCE, pero se pierde la copia oficial de dentro de la radio.

## 0.7 beta (27-12-2026)
La primera 0.7 arranca en la radio real de EA2OY y los juegos funcionan. Lo cambiado después solo se ha probado en la radio emulada.

El ZIP se ha cambiado dos veces ese mismo día. La primera, para añadir DOOM y pasar `ROMS` dentro de `IC-7300`. La segunda, para mejorar los juegos. Si tienes uno anterior, copia la carpeta `IC-7300` entera y graba el `mod.dat` nuevo. Si tu carpeta `ROMS` está fuera, muévela dentro.

### Lo último, después de probarla en la radio
- **EMULA, más rápido:** en la radio los juegos iban lentos y el sonido se cortaba. Dibujar cuesta menos, se aprovechan los ratos en que el juego espera, y la app ya no descansa cuando va tarde. Si aun así falta tiempo, el sonido se estira en vez de cortarse.
- **EMULA y DOOM, botones nuevos:** los de jugar están ahora en las teclas de la derecha del todo, para el pulgar derecho. A la izquierda, `P.AMP`, `NOTCH`, `NB` y `NR` hacen de cruceta. Si habías cambiado las teclas, se respetan.
- **CARRERAS:** el coche salía dibujado hacia el lado contrario al girar. Corregido.
- **CARRERAS, pedales:** `SPLIT` frena, `V/M` es el freno de mano y `A/B` acelera si quitas el gas automático. También se puede invertir el dial.
- **El cargador cambia:** copia la imagen a la pantalla más deprisa. Hay que grabar el `mod.dat` nuevo.

### Novedades de la 0.7
- **Idioma:** todas las apps empiezan en inglés. El botón pone `IDIOMA / LANGUAGE`, vale para todas y se queda guardado.
- **WXFAX, app nueva:** receptor de mapas del tiempo por fax. 18 emisoras, horarios en UTC, mapas programados, ayuda para sintonizar, zoom, y centrar un mapa ya empezado. No transmite.
- **ARCHIVOS, app nueva:** gestor de archivos de la SD. Copiar, cortar, pegar, borrar, cambiar nombres, carpetas y buscar. Abre fotos, grabaciones, registros ADIF, tablas y textos.
- **EMULA, app nueva:** emulador de NES, Game Boy, Game Boy Color, Master System, Game Gear y Mega Drive, con pantalla y con las teclas de la radio. Los juegos los pone cada uno en la carpeta `IC-7300\ROMS`.
- **CARRERAS, app nueva:** juego de coches con el dial como volante. Viaje por etapas y carreras, seis paisajes, cuatro canciones, y volumen aparte para la música y los efectos.
- **DOOM, app nueva:** el juego de 1993, con palanca y botones en la pantalla y con las teclas y el dial de la radio. El archivo WAD del juego lo pone cada uno en la carpeta `IC-7300\DOOM`: vale el de la versión de prueba, que es gratis, y los de Freedoom. Cuatro partidas por WAD, música, efectos y brillo. Probada en la radio emulada; en una radio real, todavía no.
- **PANELES, ahora tres apps:** PANEL Y, PANEL K y PANEL X. Medidores con las escalas de la radio, nada cortado, botones de arriba más fáciles de tocar, y todos los botones y mandos de la radio hacen su función en el panel.
- **ANTENA:** corregida la medida y repasada toda la app.
- **Bloques:** las piezas bajan poco a poco y hay medio segundo para mover o girar la que ya ha tocado el fondo.
- **Letra nueva** en los menús, la ayuda, MORSE, JUEGOS y los textos recibidos: suave, con acentos, y con el cero cruzado para no confundirlo con la O.
- **Arreglado:** a veces una app se abría desde la lista y no se veía. También, el toque que abría una app podía pulsar algo dentro de ella.
- **El cargador cambia:** lee carpetas y las teclas que se tienen apretadas, y en los juegos hay que mantener `QUICK` seis segundos para abrir la lista. Hay que grabar el `mod.dat` nuevo.

## 0.6 beta (26-12-2026)
Funciona en una IC-7300 real, la de EA2OY. Aún no se ha medido la transmisión.

- **PANELES, app nueva:** maneja la radio con la cara de otros equipos. Tres estilos a elegir, con medidores de aguja, espectro en relieve o cascada, y el sonido en pantalla: su onda y sus tonos. Las teclas abren ventanas sobre el espectro, y `FUNC` enseña todas las funciones con su valor. El estilo Y tiene tres pantallas: dos VFO a los lados, dos en alto o uno solo.
  Bandas, modos, filtros, PBT, notch, niveles, split, RIT, memorias, barrido, tonos de FM, ecualizador, espectro y siete medidores. El dial y los mandos siguen igual. No transmite.
- **ANTENA, app nueva:** analizador de antena con los medidores de la propia radio. Curva de ROE de una banda, todas las bandas de un vistazo, cuánto alargar o acortar el hilo,
  pérdidas de retorno, y ocho medidas en la SD para comparar. **Transmite para medir:** con 10 W de fábrica y tonos de menos de un segundo. Para sola si la ROE sube, si no sale potencia o si la radio se calienta,
  y al acabar deja la radio como estaba. Haz la primera medida con carga artificial.
- **El cargador cambia:** permite a una app leer los medidores de transmisión, y usar las órdenes CI-V de la propia radio, menos las que transmiten. Hay que grabar el `mod.dat` nuevo.
- **Actualizar:** se puede grabar encima de LINCE. Volver antes a la oficial solo hace falta para conservar su copia dentro de la radio.
- **Volver a la oficial con `POWER`,** probado en una radio real.
- **Pantalla grande, a elegir,** en CW/RTTY/PSK/Olivia, JS8, JTTY, NAVTEX/DSC y WSPR: 13 líneas en vez de 5, con la frecuencia en pequeño arriba.
  Al transmitir vuelve sola la normal, para ver los medidores. FT8 ya la tenía, al tocar la lista.
- **Texto verde sobre negro, a elegir,** en esas apps y en FT8. Los dos ajustes están en `MENU > IDIOMA / LANGUAGE`.
- **Ayuda completa en todas las apps,** en español y en inglés: un índice de temas, y en cada uno cómo se usa y qué significan los avisos.
- **Bloques:** portada nueva; se elige `CONTINUO` (el pozo sigue igual al subir de nivel) o `NORMAL` (se vacía); y `QUICK` deja caer la pieza.
- Las explicaciones de los 32 juegos, reescritas: más cortas y con los mandos aparte.

## 0.5 beta (26-12-2026)
Lo nuevo se ha probado en el PC y en la radio emulada. El resto viene de la 0.4, que ya funciona en una IC-7300 real.

- **MORSE, app nueva:** entrenador por el altavoz de la radio. Letras desde cero, de dos en dos; grupos de cinco; abreviaturas; indicativos, como en un concurso; y
  *pile-up* de hasta tres estaciones a la vez. Si aciertas, sube la velocidad; si fallas, baja. Guarda los récords.
- **JUEGOS, app nueva:** 32 juegos en una sola app, por grupos.
  - Acción: Bloques, Serpiente, Flappy Icom, Ladrillos, Pong, Invasores, Asteroides, Alunizaje, Patos, Rana, Laberinto 3D y Comecocos.
  - Mesa: ajedrez, damas, reversi, 4 en raya, tres en raya, hundir la flota y veintiuna. Contra la radio, con tres niveles en casi todos.
  - Pensar: Buscaminas, 2048, sudoku, Sokoban, quince, Colores, Simon y Parejas.
  - Radio: ahorcado con palabras de radio, prefijos, código Q, caza del zorro y sintonizar a contrarreloj.
  - **Se juega también con las teclas y los mandos de la radio**, sin tocar la pantalla: dial, `MULTI`, TWIN PBT, `MENU`, `FUNCTION`, `M.SCOPE` y las flechas. Hay pausa
    (`XFC`) y cinco puntos de sensibilidad para el dial.
  - Bloques trae Kalinka y Troika, y dos melodías propias. En la SD se pueden poner canciones propias, en WAV o en RTTTL.
  - En Patos hay un perro que se ríe de quien falla.
- **Sonido propio por el altavoz, sin transmitir.** Con el VOX puesto no suena, para que la radio no se ponga a emitir por el micrófono.
- **Ni MORSE ni JUEGOS pueden transmitir:** no llevan el permiso del cargador para hacerlo.
- **El cargador cambia:** hay que grabar el `mod.dat` nuevo, volviendo antes a la versión oficial.

## 0.4 beta (26-12-2026)
Probada en el PC, en la radio emulada y, después de publicarla, en una IC-7300 real: las apps funcionan (26-12-2026).

- **FT8, FT4 y FT2, estaciones trabajadas:** recuerda unas 8.000, por banda y modo. Antes, solo las 64 primeras del log. Salen en gris.
- **Países nuevos** en amarillo y distancia a cada estación que manda su locator.
- **Filtros:** `MENU > VER` enseña todo, solo los CQ o solo los CQ nuevos.
- **Busca un hueco libre** para transmitir, en lugar de usar siempre el mismo tono.
- **Llamar a cualquiera** tocando su línea dos veces, no solo a quien llama CQ.
- **CQ dirigido** (DX, un continente, POTA, SOTA...) y turno par, impar o automático.
- **Responder solo**, apagado siempre al abrir la app: contesta a quien te llama y a los CQ nuevos, y se para si nadie toca la pantalla.
  Se elige si contesta a `CQ DX`, tras cuántas transmisiones se apaga (o nunca) y cuántos fallos aguanta antes de dejar a una estación.
- **La lista no se borra** con un turno vacío, y se queda quieta al tocar una línea.
- **Países:** la tabla `FT8\CTY.BIN` va ya en la SD. En la 0.3 faltaba y no salía ninguno.
- **Ajustes de FT8** en tres páginas, con filas más altas.
- **CW, RTTY, PSK, Olivia y JS8, textos preparados:** doce, que se rellenan con los datos del contacto y se cambian en la radio o en un archivo de la SD.
- **Tocar un indicativo** recibido saca los textos para contestarle.
- **CQ repetido** con espera y tope, y botón para recuperar el último texto.
- **Log ADIF** (`LINCELOG.ADI`) y número de concurso también en esos modos.
- **Teclado** con cursor y signos; apaga los que el modo no puede transmitir.
- **DSC**, las llamadas digitales de barcos y costeras, en la app NAVTEX. Solo recibe.
- **NAVTEX:** elegir tipos de aviso y estaciones, los urgentes en color, sin repetidos y con los incompletos marcados. Corregido un fallo de la 0.3 que hacía perder el
  principio de algunos mensajes, y otro que podía estropear diez segundos de texto al empezar a oír a mitad de un aviso.
- **Balizas NCDXF/IARU** en la app WSPR: qué bandas están abiertas.
- **WSPR, cambio de banda automático:** se marca en cuáles escuchar y en cuáles transmitir (ninguna, de fábrica). Resumen por banda con la estación más lejana.
- **RTTY y PSK leen hasta seis estaciones a la vez.** Tocar los hercios de una señal, también en CW, la centra moviendo el dial.
- **SSTV:** galería, textos sobre la foto (CQ, contestar, informe, 73, libre) e identificación FSKID, al recibir y al transmitir.
- **Horarios de fax** de Hamburgo y Northwood, en un archivo que se puede cambiar.
- **JS8:** estaciones oídas, preguntas con un toque, buzón y contestación automática, apagada siempre al abrir la app.
- **JTTY, app nueva:** el modo de texto de WSJT-X para señales débiles. Lee a varias estaciones a la vez, transmite y no necesita la hora.
- **FT8, FT4 y FT2 más sensibles:** aprovechan lo que ya se sabe del mensaje. En FT8, medio decibelio en los CQ y hasta 2 dB durante un contacto.
- **FT8 Hound** para expediciones, y lectura de sus mensajes dobles. SuperFox, no.
- **Estaciones vigiladas y ocultas**, en `FT8VIG.TXT`.
- **RSID:** al oír el aviso de modo de fldigi, la app de CW, RTTY, PSK y Olivia pasa sola a ese modo. Emitirlo es opcional.
- **Lista de apps ordenada por uso:** FT8, CW/RTTY/PSK/Olivia, JS8 y SSTV en la primera página.
- **Cargador y SDK** de JJ1BBY actualizados a la versión 0.2.3.

## 0.3 beta (25-12-2026)
- **JS8, app nueva:** mensajes escritos con señales muy débiles, compatible con JS8Call. Recibe y transmite a las cuatro velocidades, se
  contesta tocando el mensaje y nunca transmite por su cuenta.
- **Un archivo más en la SD:** `JS8.BIN`, el diccionario, va en la carpeta `IC-7300`, al lado de `mod.dat`. El instalador ya lo copia.
- **Probada en una IC-7300 real (26-12-2026):** se instala, arranca y abre las apps. Falta probar ahí la recepción con antena y la transmisión.

## 0.2 beta (24-12-2026)
- **Español e inglés** en todas las apps. La primera vez pregunta el idioma.
- **Mismo menú en todas:** banda, indicativo, locator, ayuda, idioma y cerrar, en los mismos sitios.
- **Botón de banda:** pone la frecuencia y el modo de la radio, solo al tocarlo.
- **Tu indicativo, una sola vez:** propone el que tengas en la radio y vale para todas las apps.
- **RTTY, PSK31 y PSK63:** recepción y transmisión, con teclado en pantalla.
- **CW con teclado:** escribes y manipula la radio.
- **Lista de modos** en lugar de pasar uno a uno, también en SSTV.
- **FT8:** basta tocar la lista para abrir la pantalla entera, y los ajustes pasan a `MENU > AJUSTES`.

## 0.1.1 beta (24-12-2026)
- **Instalador para Windows:** añade LINCE al firmware que descargas de Icom sin compilar ni instalar nada.
- **Sin indicativo de fábrica:** FT8 traía puesto el de EA2OY y las demás apps lo heredaban. Ahora viene vacío, la app te pide el tuyo antes de
  transmitir y sin él no transmite. Si ya lo compilaste, vuelve a compilar y copia las apps, y revisa tu indicativo en `SET`.
- **Indicativo a medias:** ya no se acepta uno incompleto, como `EA2`. En Olivia se quedaba puesto al salir del teclado.
- **FT8/FT4/FT2:** un `RR73` atrasado ya no abre un contacto nuevo, y no se contesta a un indicativo que aún no se conoce.
- **Guía de instalación** con enlaces a Icom y comprobación del firmware.

## 0.1 beta (diciembre de 2026)
Primera versión pública. **Sin probar en una radio real.**

- **FT8 / FT4 / FT2:** recepción y transmisión, log ADIF y ajuste automático de la hora con las estaciones oídas.
- **SSTV y fax:** 15 modos SSTV en recepción y transmisión, con fotos propias de la SD; fax meteorológico.
- **CW y Olivia:** hasta seis estaciones de CW a la vez; Olivia y Contestia en recepción y transmisión, con teclado en pantalla.
- **WSPR y calibración:** recepción, transmisión y medida del error de frecuencia.
- **NAVTEX:** recepción en 518 y 490 kHz.
- **Transmisiones de hasta 300 segundos:** el cargador original cortaba a los 30 y la radio a los 90.
- **Canales CB:** programa para el PC que los carga por USB.
