# Pendiente para la 0.4

Ideas recogidas el 26-12-2026. **La 0.4 está terminada (puntos 1 a 29) y publicada como beta el 26-12-2026**, y funciona en la IC-7300 real de EA2OY.
Los juegos y el entrenador de morse están en la 0.5. Quedan los juegos sin marcar y lo de «Más adelante». Al terminar algo, márcalo con `[x]` y pásalo a `CHANGELOG.md`.

## Funciones nuevas
- [x] **1. FT8, FT4 y FT2: memoria de trabajados.** Hoy solo caben 64 indicativos y se guardan los primeros del log, no los últimos
  (`mods/ft8/src/qso.c`, `NWORKED`): con el log lleno, lo nuevo no cuenta. Tampoco distingue banda ni modo. Ampliar a miles, por banda y modo, y
  pintar en la lista lo ya trabajado y los países nuevos.
- [x] **2. DSC (socorro marítimo), solo recibir.** En la app NAVTEX. Quién llama, posición, motivo; guardar en la SD. No sustituye a un equipo homologado.
- [x] **3. Balizas de propagación NCDXF/IARU.** En la app WSPR. Qué baliza toca, si se oye, rumbo desde el locator y resumen de bandas abiertas.
  Necesita la radio en hora. Comprobar antes qué balizas siguen activas.
- [x] **4. Tocar y centrar.** Ver las señales de CW y llevar la radio a la que se toque. Ver si vale también para RTTY y PSK.
- [x] **5. JTTY.** App nueva, la séptima. Recibir y transmitir, textos rápidos y log. 14.090 y 7.090 kHz (provisionales). Comparar con WSJT-X.
- [x] **6. WSPR: cambio automático de banda.** Se marca en qué bandas escuchar y, aparte, en cuáles transmitir. De fábrica, ninguna marcada para transmitir.
  Avisar de que la antena debe servir para todas las marcadas.

## Manejo de las apps que ya hay
- [x] **7. Textos editables** en CW, RTTY, PSK, Olivia, JS8 y JTTY. Se cambian en la radio o en el PC, en un archivo de la SD.
  - Ya preparados: CQ, CQ concurso, respuesta, informe, mi estación, repite, despedida y ejercicio de emergencia.
  - Datos que se rellenan solos: mi indicativo, el del otro, informe, nombre, QTH, locator y número.
- [x] **8. Tocar un indicativo** recibido lo pone como corresponsal.
- [x] **9. Repetir:** botón para recuperar el último texto enviado (hoy se borra al enviar) y CQ repetido, con pausa ajustable, tope y parada.
- [x] **10. Número de concurso** que sube tras cada contacto y se puede corregir.
- [x] **11. Teclado:** mover el cursor (hoy solo se borra por el final) y añadir los signos que faltan, según lo que admita cada modo.
- [x] **12. Log en todos los modos** con contacto (hoy solo FT8, FT4 y FT2 escriben ADIF). Botón para apuntarlo.
- [x] **13. SSTV:** galería de imágenes recibidas y foto con textos (CQ, informe, 73). Quitar el rótulo desde el menú, no creando un archivo a mano.
- [x] **14. NAVTEX:** elegir estaciones y tipos de aviso, y resaltar los urgentes.
- [x] **15. Lista de apps:** ordenarla por uso; hoy JS8 y WSPR quedan en la segunda página.

## Tras comparar con los programas populares (WSJT-X, JTDX, JS8Call, fldigi, MMSSTV)
Lo primero:
- [x] **16. FT8, FT4 y FT2: hueco libre automático para transmitir.** Hoy el tono es fijo (1500 Hz, en ajustes) y, si hay alguien ahí, espera.
  JS8 ya busca hueco solo.
- [x] **17. FT8, FT4 y FT2: llamar a cualquiera.** Hoy solo se puede tocar un CQ o a quien nos llama (`confirm()` en `ui.c`). Falta llamar a quien
  acaba de terminar otro contacto.
- [x] **18. FT8, FT4 y FT2: filtros** (solo CQ, solo nuevos), país y distancia en la lista, turno par o impar a elegir y CQ dirigido (CQ DX, CQ POTA...).
- [x] **19. JS8: lista de estaciones oídas** (señal, hace cuánto) y órdenes con un toque: `SNR?`, `GRID?`, `INFO?`, `HEARING?`, `AGN?`.
- [x] **20. JS8: buzón** con los mensajes para mí. Contestación automática solo si se activa, apagada de fábrica y con aviso en pantalla.
- [x] **21. PSK y RTTY: varias señales a la vez** en una lista, como ya hace CW, y tocar para elegir. Mirar si cabe.
- [x] **22. NAVTEX: no repetir** el mismo aviso y guardar también los incompletos, marcados.

También en la 0.4 (decidido el 26-12-2026: nada se deja para una 0.5):
- [x] **23. RSID:** aviso de modo de fldigi. Al oírlo, cambiar solo a ese modo; útil en Olivia, con nueve combinaciones. Emitirlo, opcional.
- [x] **24. FT8 más sensible (AP):** usar lo ya sabido del contacto. El manual de WSJT-X habla de hasta 4 dB, con algo más de falsos. Medir tiempo y falsos antes.
- [x] **25. FT8 Hound**, para expediciones. SuperFox no: es otra señal.
- [x] **26. WSPR: resumen** por banda, estación más lejana y rumbo.
- [x] **27. SSTV: identificación FSKID** de quien envía. **Fax: horarios** de las emisoras, en un archivo editable de la SD.

No hace falta: la inclinación de SSTV ya se corrige sola, y FT8 ya para tras un número de transmisiones.

## Juegos y entrenador de morse (pedido el 26-12-2026; app aparte, cuando esté terminado lo de arriba)
Una sola app, JUEGOS, con su propio menú para elegir, y así no llenar la lista de la radio. Si no caben en 64 kB: una de clásicos, otra de radio y morse, y
DOOM aparte. (El cargador deja traer trozos de código de la SD, `ic_part_load`: mirar si sirve para tener cada juego en su archivo.)
- [x] **30. Entrenador de morse** (app MORSE, 0.5), el primero: suena un indicativo, se escribe en la pantalla y, si se acierta, sube la velocidad; si no, baja.
  Letras sueltas para empezar de cero, grupos de cinco y récords en la SD. Antes hay que comprobar cómo hacer que suene: el cargador no deja sacar
  audio propio por el altavoz. Probar con el tono lateral de la radio y el BK-IN quitado, sin transmitir.
- [ ] **31. Juegos** (app JUEGOS, 0.5: 32 hechos). **Faltan:** solitario, Tangram, dominó, Tiny Golf, Bubble Shooter, Mahjong, backgammon, parchís, la oca, Yahtzee, sopa de letras,
  Wordle con indicativos y las preguntas del examen. La lista entera: Tetris (el dueño tiene uno hecho), Buscaminas, Snake, 2048, Sudoku y ajedrez. JJ1BBY ya tiene MAHJONG.
  También: Arkanoid, Conecta 4, damas, Reversi, hundir la flota, solitario, Simon, memoria de parejas, Sokoban, ahorcado con palabras de radio,
  el juego del 15, Tangram, Mastermind, Pong contra la radio, Pac-Man sencillo, invasores, tres en raya, dominó y Tiny Golf con el mando de sintonía.
  Y más: Asteroids, Frogger, laberinto, Lunar Lander, Bubble Shooter, Mahjong propio, backgammon, parchís, la oca, blackjack, Yahtzee, sopa de letras,
  Wordle con indicativos y un quiz con preguntas del examen de radioaficionado.
  **Flappy Icom**: un lince (o una antena) que vuela entre torres, con un toque o con el dial.
  Clon del **Duck Hunt** con el dedo, con dibujos propios.
  Del Tetris del dueño (`tetris-qwen4.zip`, en JavaScript) valen las reglas, pasadas a C. La música del original no se reparte (no es nuestra): cada cual pone la suya en la SD (`docs/USO.md`, JUEGOS).
- [x] **Sonido para los juegos y el morse** (0.5; hecho por el segundo camino, falta oírlo en la radio). El cargador no saca audio propio por el altavoz. Dos caminos por probar, siempre
  sin transmitir: el tono lateral y los pitidos de la radio, y que la radio reproduzca un WAV de la SD como hace con las grabaciones de QSO.
- [ ] **32. Juegos de radio** (hechos: prefijos, *pile-up*, código Q, caza del zorro y sintonizar; **faltan** concurso simulado, zona CQ y adivinar el modo): adivinar el país por el prefijo (con la tabla `CTY.BIN` de FT8), *pile-up* de morse para cazar indicativos, concurso
  simulado contra el reloj, la zona CQ en el mapa y el código Q. Caza del zorro (localizar una
  baliza en el mapa), adivinar el modo digital por su dibujo en la cascada y sintonizar una señal a contrarreloj con el dial.
- [ ] **33. DOOM**, el reto. (Hecho el laberinto en 3D; DOOM, no: no cabe tal cual.) El motor es libre (GPL) y hay versiones para aparatos muy pequeños, pero una app solo tiene unos 795 kB de memoria y 64 kB de
  código, y los niveles se leerían de la SD (con Freedoom, que se puede repartir). Si no cabe: laberinto en 3D al estilo Wolfenstein, con el dial.

- [ ] **34. Ports de juegos con código abierto**, con los niveles en la SD. Antes de empezar cada uno: mirar su licencia y si cabe.
  - DOOM: [rp2040-doom](https://github.com/kilograham/rp2040-doom) (GPL-2.0; corre en un chip de 264 kB) y el PrBoom de [retro-go](https://github.com/ducalex/retro-go).
  - Wolfenstein 3D: el motor cabe en [48 kB de memoria](https://hackaday.io/project/181407-wolfenstein-3d-in-48-kb-of-ram/details).
  - Celeste Classic: [ccleste](https://github.com/lemon32767/ccleste), en C y muy pequeño. Los dibujos no son libres: habría que hacer otros.
  - Prince of Persia (SDLPoP) y Duke Nukem 3D (EDuke32): el motor es abierto, los datos no; solo con los archivos del propio usuario.
  - Tipo Super Mario: el de Nintendo no se puede repartir. [SuperTux](https://www.supertux.org/) es libre pero grande (C++): valen sus dibujos, con un motor propio pequeño.
  - Juegos de Arduboy: cientos, muy pequeños y muchos libres; probablemente lo más fácil de traer.

- [ ] **35. App CI-V** para manejar aparatos externos (la pide un amigo de EA2OY): es viable (`docs/TECNICO.md`). El amigo quiere dos cosas.
  **En espera:** no se programa nada hasta tener su escrito (qué conmutador, cuántas antenas, qué placa y su programa, qué órdenes entiende, y si va por `REMOTE` o por USB).
  - **Conmutador de antenas:** la app manda por CI-V la antena elegida y un Arduino o ESP32 conmuta. Botones de antena y una antena fija por banda. Solo hace falta enviar, que ya
    funciona en el emulador. Por decidir: cuántas antenas, la orden que entiende el Arduino y no conmutar nunca mientras se transmite. Incluir un programa de ejemplo para el Arduino.
  - **Órdenes CI-V nuevas, que la radio no tiene.** La primera: lanzar una de sus memorias de CW (hoy hay que mandar el texto con la orden `17`). La tabla de órdenes ya está
    localizada (`docs/TECNICO.md`, "Las órdenes CI-V por dentro"). Falta probar a añadir una y encontrar la función que lanza la memoria. Las normas de siempre: sin indicativo no se transmite.
- [x] **37. Interfaces de manejo a elegir,** al estilo de equipos como el Yaesu FTX-1, el Kenwood TS-990 o el Yaesu FTDX-101MP (idea de EA2OY). Hecha: app PANELES, con tres estilos, varias pantallas en cada uno, ventanas y rejilla de funciones. Cómo son los de verdad: `PANELES-DISENO.md`.
- [x] **39. Analizador de antena** (idea de EA2OY, con NanoVNA-H4 Breeze como guía): app ANTENA, publicada en la 0.6. Falta en la radio: primero `MEDIDORES`, que solo lee; luego, medir con carga artificial. Estudio: `ANALIZADOR-ESTUDIO.md`.
  Publicada en la 0.6, que funciona en la radio de EA2OY. Falta que confirme en detalle: el espectro de verdad, la soltura y los medidores al transmitir. Lo que la radio no deja hacer (segundo receptor) no se pone de adorno.
  Se podrían añadir más estilos. Lanzar memorias de voz o de CW desde el panel transmite: queda para cuando se decida el punto 35.
- [x] **38. Ayuda completa en cada app** y textos con las reglas de ASD-STE100 (idea de EA2OY).
- [x] **36. Pantalla grande y texto verde**, a elegir (idea de un amigo de EA2OY).

## Más adelante, si sobra sitio y tiempo
- [ ] Comprobar la hora con emisoras patrón, sin tocar el reloj de la radio.
- [ ] Hellschreiber y MFSK16.
- [ ] ALE, solo recibir.
- [ ] De [IC-7300-DYE-Controller](https://github.com/IZ1DYE/IC-7300-DYE-Controller) (IZ1DYE, GPL-3.0; una Raspberry Pi que maneja la 7300 por USB, no corre
  dentro de la radio): sumar el desplazamiento de un transversor a la frecuencia que se guarda en el log, y que CW siga sola a una señal que se mueve.
  Al dueño le puede servir como complemento, tal cual, para DX cluster, RBN y web.
- [ ] MSK144 en 6 m (JJ1BBY tiene app para la 7300; de momento solo señales fuertes).

## Descartado, y por qué
- Winlink: pide un módem que conteste muy rápido, y la transmisión por memoria de voz es lenta.
- Medir la ROE por la banda: no se ha visto que el cargador deje leer el medidor, y la radio ya trae su gráfica.
- DX cluster, manejo por red y GPS: la radio no tiene ese hardware.
- FreeDV, D-STAR, reducción de ruido y filtro APF: el cargador no deja sacar otro audio por el altavoz.

## Añadido sobre la marcha
- [x] Países en FT8: la tabla `FT8\CTY.BIN` va en la SD y en el instalador.
- [x] La lista de FT8 no se borra con un turno vacío y se queda quieta 6 s al tocar una línea.
- [x] **28. FT8, FT4 y FT2: responder solo** (pedido el 26-12-2026), apagado siempre al abrir la app.
- [x] **29. FT8: indicativos vigilados** (idea de [FT8CN](https://github.com/N0BOY/FT8CN)): un archivo de la SD con indicativos o prefijos que se
  resaltan y tienen preferencia al responder solo, y otro con los que no se quieren ver.

## Capturas
`capturas/0.4/`, una carpeta por prueba y con su fecha. Solo en este PC: Git no las ve. `herramientas/guardar_capturas.sh` añade las de cada tanda.

## Orden de trabajo
1. FT8, FT4 y FT2 (1, 16, 17 y 18).
2. Piezas comunes: textos, teclado, repetir, número y log (7 a 12).
3. DSC y NAVTEX (2, 14 y 22).
4. Balizas y cambio de banda en WSPR (3 y 6).
5. Tocar y centrar, PSK y RTTY, y SSTV (4, 21 y 13).
6. JS8 (19 y 20).
7. JTTY (5).
8. RSID, AP, Hound, resumen de WSPR, FSKID y horarios de fax (23 a 27).
9. Lista de apps (15), prueba de las siete juntas, manuales en español e inglés, PDF e instalador.

Los puntos 1 a 30, hechos. Cada cambio se prueba en el emulador. No se publica sin permiso del dueño. Límite: 64 kB de código por app (90 kB en FT8).

## Fuentes
- [x6100_gui](https://github.com/gdyuldin/x6100_gui): DSC (LGPL-2.1 o posterior) y JTTY (la pantalla es GPL-3.0; mirar cada archivo).
  Descargado, en `base/fuentes/x6100`: JTTY es GPL-3.0 o posterior.
- [WSJT-X](https://github.com/WSJTX/wsjtx) 3.2.0-rc1 y 3.3.0-beta14: especificación, pruebas y grabaciones de JTTY, en `base/fuentes/`. El formato en el aire es igual en las dos.
- [IC-7300-DYE-Controller](https://github.com/IZ1DYE/IC-7300-DYE-Controller): mirado el 26-12-2026, solo ideas.
- Ideas de manejo: [OpenX6X00](https://openx6x00.org/), y los manuales de Yaesu y Kenwood.
