# Cambios

## 0.8 beta (sin publicar)
Todo lo nuevo se ha probado en el PC y en la radio emulada, no en una radio real. El cargador cambia: hay que grabar el `mod.dat` nuevo.

### Apps nuevas
- **LQ8, LQ4, LQ2 y LQ16:** los modos de HB9IPH, con la misma pantalla que FT8. Contestan, llaman y apuntan. Tienen su propia ayuda. LQ16 es el más lento y el que oye señales más débiles.
- **FELD-HELL:** el texto se dibuja y lo lees tú. Aguanta mucho ruido. Transmite.
- **APRS:** paquetes en HF (300 baudios) y en FM (1200). Estaciones oídas, mensajes con acuse y baliza. No transmite hasta que lo permites.
- **FONÍA:** guarda siempre el último minuto recibido, para oírlo otra vez. También transmite tus mensajes de voz, con CQ automático.
- **LOGBOOK:** cuaderno de contactos y activaciones (POTA, SOTA, WWFF, LLOTA, WWBOTA). Se escribe todo en una línea y saca el ADIF.
- **DX MAP:** mapa del mundo con la línea gris, el rumbo, la distancia y tus contactos.
- **ESCÁNER:** busca señales por encima del ruido, las apunta y las graba.
- **SELCAL:** llamadas a los aviones en HF. Solo recibe.
- **RELOJ:** compara el reloj de la radio con CHU y WWV. No lo cambia.
- **AUDIO LAB:** espectro del audio, notch con el dedo, dos tonos, comparar antenas y registro de la señal.
- **PANEL I:** el cuarto panel, con dos VFO y medidores de barras.
- **EMULA NEO, en pruebas:** juegos `.NEO`, con sonido. Los pones tú. No hace falta la BIOS.

### Cambios
- **LINCE-BUS:** la radio entiende teclado, ratón, dos mandos y la tarjeta por `REMOTE` o por USB, con un aparato que falta por hacer. Sale apagado. Se enciende en ARCHIVOS.
- **JUEGOS, para dos:** dieciséis juegos se pueden jugar de dos en dos. El primero juega con la mano izquierda y el segundo con la derecha, o con un mando cada uno.
- **EMULA:** imagen en 4:3. EMULA y EMULA NEO dejan cambiar entre sí los dos mandos USB.
- **Juegos:** apagan el espectro, `NB`, `NR` y el notch mientras juegas, y los devuelven al salir.
- **DOOM:** todo el menú se maneja con las teclas o el mando.
- **La lista de apps** admite 48. Tiene ocho páginas.
- **ANTENA:** corregido un fallo por el que podía no transmitir al medir. Añade la temperatura, pestañas y el cálculo del hilo largo.
- **FT8:** el locator y la distancia ya no se pisan, y avisa al guardar el contacto.
- **CW:** se ve cuándo transmite, y se cambia de modo con el dedo.
- **JUEGOS, EMULA, DOOM y CARRERAS:** un ajuste calla el sonido de la radio mientras juegas.
- **Modos digitales:** al abrirse quitan el espectro de la radio, y avisan si está puesto DATA. Se transmite en `USB`, sin DATA.
- **Paneles:** señal en dBm y espectro ampliado ×2 y ×4.
- **Instalador:** corregido para Windows 7. No se ha probado en un Windows 7 de verdad.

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
