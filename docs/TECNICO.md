# Guía técnica de LINCE 7300

Para quien quiera compilar, cambiar algo o entender por qué está hecho así. Uso normal: [USO.md](USO.md).

## Cómo funciona
- **Cargador** (JJ1BBY, MIT): se añade al firmware 1.43 en `mod.dat`. Lee las apps de la SD y les presta audio, pantalla, SD y
  transmisión con permisos. Se graba una vez.
- **App** (`.ICM`): se carga en memoria al abrirla y desaparece al cerrarla. No se graba en la radio.
- **Límites:** 155.904 bytes para la app, 64 kB de código por app (90 kB en FT8), dos archivos abiertos a la vez y dos zonas de memoria, de
  1 MB y 256 kB.

| Carpeta | Contenido |
|---|---|
| `mods/ft8`, `navtex`, `imagen`, `texto`, `js8`, `jtty`, `wspr`, `wxfax`, `morse`, `juegos`, `coches`, `doom`, `emula`, `archivos`, `panel_y`, `panel_k`, `panel_x`, `panel_i`, `antena` | Las apps |
| `mods/comun` | Transmisión por memoria de voz (`voz.inc`) y teclado (`teclado.inc`) |
| `parches` | Cambios al cargador |
| `memorias` | Los 40 canales CB, por USB |
| `herramientas` | Compilar, y pruebas en la radio emulada |
| `tests` | Pruebas en el PC |

## Transmisión
La app pide a la radio que emita una memoria de voz (`ic_tx_request`) y sustituye sus muestras en `on_tx`: bloques de 6, a 8 kHz.
La radio hace todas sus comprobaciones, como si se pulsara la memoria. `mods/comun/voz.inc` se encarga de:

1. Buscar una memoria vacía, de T8 a T1. Si no hay, copiar T8 a `FT8VTX.BAK`.
2. Escribir la marca `FT8VTX.INF` (canal y si hay copia) **antes** de tocar la memoria.
3. Crear un WAV de silencio de la duración necesaria y esperar a que la radio lo vea.
4. Al cerrar, devolverlo todo. La marca se borra **antes** que la copia: al revés, un corte de luz entre las dos borraría la
   grabación. Mientras quede algo por devolver, no se prepara otra memoria.

**Duración máxima, 300 s.** `parches/sdk-voz-larga.patch` cambia dos topes: el del cargador (`IC_TX_VOICE_MAX_MS`, 30 s) y un número del
programa de Icom, en `0x2004BCA8` (90.000 ms), que corta cualquier memoria de voz. Con el original, WSPR y los SSTV de más de 90 s
salían a medias. Los demás cambios del firmware son los del cargador; `auditar_firmware.py` los comprueba todos.

Los generadores producen una muestra cada vez, sin guardar la transmisión entera: `olivia_tx.c`, `sstv_tx.c` y `wspr_tx.c`.

## Lo común a todas las apps
En `mods/comun/`: `datos` (idioma, indicativo y locator, en `LINCE.SET`; los textos van con `T("español", "inglés")`), `menu` (menú, bandas,
modos, ayuda y barra de abajo), `teclado` y `voz` (transmitir). FT8 usa `datos`, pero dibuja sus propias páginas porque pinta desde otro
hilo. Los rótulos los escribe la radio con retraso: antes de repintar hay que esperar a que `ic_text_pending()` sea 0, o salen
montados. Su letra admite 31 caracteres por línea; `ic_gfx_text`, 39.

`contacto` (CW, RTTY, PSK, Olivia, JS8 y JTTY) lleva los textos, los datos del corresponsal, el CQ repetido y el log. Se incluye detrás de `menu.inc` y
sus páginas usan `men_propia`. Cada app pone `con_app`: cómo abre su teclado, cómo envía, el archivo de textos y los modos ADIF. El teclado consulta `tec_vale` para
apagar signos: solo lo ponen CW (los del manipulador) y RTTY (Baudot). `probar_texto.py contacto` recorre todo: tocar un indicativo, textos, cursor, log y CQ repetido.

## JS8
El formato, la tabla de corrección y el diccionario son los de JS8Call (GPL-3, commit `a7ff1be`); el código es propio, en C y sin Qt.

| Archivo de `mods/js8` | Qué hace |
|---|---|
| `src/js8.c` | Tramas (LDPC 174,87 y CRC), receptor y emisor, a 8 kHz |
| `src/texto.c` | De texto a tramas y al revés: indicativos, órdenes, locator, texto comprimido y suma de comprobación |
| `src/dic.c`, `JS8.BIN` | Diccionario de 262.144 palabras, 2,6 MB. No cabe en memoria: se lee de la SD por bloques, con un índice de 24 kB |
| `src/main.c` | Turnos, unión de tramas en mensajes, transmisión y pantalla |

- `python -I herramientas/js8_datos.py CARPETA_DE_JS8CALL` rehace `JS8.BIN` y `src/js8_tabla.inc`.
- La memoria va justa: 512 kB de audio (32 s, por el turno lento) y unos 450 kB del receptor, de 1 MB.
- Cada trama es una emisión de la memoria de voz. Se pide medio segundo antes y la fuente calla hasta la muestra exacta.
- `src/oidas.inc`: oídas, buzón y contestación automática, con las respuestas de JS8Call (`processCommandActivity`). La contestación la prepara el hilo y la
  manda `on_tick`; caduca a los 45 s. No contesta a grupos ni a mensajes con `[`. No hay reenvíos (`>`, `MSG TO:`): a `QUERY MSGS` se contesta `NO`.

## NAVTEX, DSC, balizas, RTTY y SSTV en la 0.4
- **NAVTEX:** el receptor podía quedarse con las dos copias del mensaje cambiadas de sitio (fallo de la 0.3). Ahora se decide con más letras y se corrige sobre la marcha.
  Además, si empezaba a mitad de aviso, podía quedarse un bit desplazado: así casi todas las letras siguen siendo válidas. Ahora cuenta cuál de las siete
  posiciones falla menos. En 48 arranques a mitad de aviso, a 15 dB, las letras perdidas bajan de 62 a 9 (mediana); a 3 dB, un aviso completo pasa de 86 % a 89 %.
- **DSC:** `dsc*.c`, el mismo audio que NAVTEX (100 baudios, 170 Hz). La tabla de países la hace `herramientas/dsc_paises.py`.
- **Cambiar la frecuencia:** `ic_radio_tune` e `ic_radio_mode` solo desde `ui.tick`, `touch.event` o `key.filter`. Desde un hilo propio no valen. El SDK no deja leer el modo de la radio.
- **RTTY y PSK:** `teletipo.c`, seis receptores (`Tty`) y un espectro común (`Bus`). Una estación callada guarda su sitio 20 s.
- **Centrar:** la app no sabe si la radio está en USB, LSB o CW. Mueve el dial, mira si la señal aparece donde debe y, si ha ido al revés, corrige y lo recuerda.
- **SSTV:** el letrero no se escribe en la foto: `Pag_Capa()` lo pone encima al dibujar y al transmitir. `IMAGENES.TXT` existe porque el SDK no deja ver qué archivos hay.
- **FSKID:** `fskid.c`, ocho lecturas desfasadas y ventana de medio bit; aguanta 40 Hz de desvío.

## JTTY, RSID y lo nuevo de FT8 en la 0.4
- **JTTY:** 4-GFSK a 31,25 baudios, tramas de 1,9 s, como mucho 16 seguidas. `jt_trama.c` (gramática, compresión y corrección) viene de OpenX6100; `jt_rx.c` es el receptor:
  busca cada cuarto de segundo y descifra con Viterbi de lista. En el emulador ocupa cerca del 20 % del procesador. En el log va `MODE` `JTTY`, sin comprobar que ADIF lo admita ya.
- **RSID:** `rsid.c`, 15 tonos con código Reed-Solomon. Se admiten 3 símbolos mal de 15. Solo se buscan los 13 modos de la app.
- **Ayuda al descifrar (AP):** `rx_decode_ap()` fija los bits que se conocen y rechaza el resultado si contradice lo oído en más del 28 %. En un contacto se prueba solo a 20 Hz
  de donde estaba la otra estación. En FT4 y FT2, solo mientras se llama o se está en contacto, por tiempo.
- **Hound:** ft8_lib no escribe el mensaje doble de las expediciones (i3 = 0, n3 = 1): lo hace `zorro()` en `ft8.c`. Su indicativo va resumido en 10 bits, y solo se sabe si se le ha oído antes en un CQ.

## Sonido por el altavoz (MORSE y JUEGOS)
El cargador no deja sacar audio propio por el altavoz. `parches/sdk-sonido.patch` añade `ic_sound_start`, `ic_sound_stop`, `ic_sound_state` y el gancho `audio.play`:
- La radio reproduce un WAV de la SD con su propio reproductor (`0x20047C8C`), el mismo que usa para escuchar una memoria de voz. Ese reproductor tiene dos salidas: si
  la radio está transmitiendo voz (`0x203902CB` distinto de 0), al modulador (`0x2005FA30`); si no, a la de escuchar (`0x2005F91C`). El gancho está solo en la segunda.
- `mods/comun/sonido.inc` crea una vez `LINCESON.WAV` (300 s de silencio, 8 kHz) y cambia sus muestras, de seis en seis, por tonos, ruido, música o morse.
- Se niega a sonar con el VOX puesto (`0x203DE175`, bit 0x40), y se calla si se pone después o si la radio transmite. Mientras suena, las apps no pueden pedir transmisión.
- MORSE y JUEGOS no tienen el permiso `tx`.
- En el emulador, las muestras van a la salida de escuchar y ninguna a la de transmitir. **Que se oiga por el altavoz hay que comprobarlo en la radio:** el DSP no se emula. Las apps funcionan también sin sonido.

**JUEGOS para dos:** un juego los admite si tiene `dos_es`. `J_dos` dice si juegan dos; `J_jug`, de quién es lo que llega a `dial`, `mando` y `toca`; `J_turno`, a quién le toca (-1: a la vez).
`dos()` lee las teclas apretadas de cada mano. Un paso de TWIN PBT vale por tres del dial. Bloques guarda el segundo pozo aparte y lo cambia por el primero (`cambia()`) en vez de llevar dos copias de las reglas.

**JUEGOS** (`mods/juegos`): cada juego es una estructura `Juego` (empezar, paso, dedo, dial, pensar) en `juego.h`. Se dibuja solo lo que cambia, en `ui.tick`, que llega unas
2.300 veces por segundo en el emulador; los juegos avanzan cada 16 ms. Las jugadas largas se piensan en el hilo de la app, con una copia del tablero y un número de jugada: si se cambia de partida, la vieja
no vale. `tests/prueba_ajedrez.c` cuenta las jugadas legales desde posiciones conocidas (197.281, 97.862 y 674.624: correctas). `herramientas/sokoban_niveles.py` hizo los 20
niveles y comprueba que todos tienen solución. Un récord se guarda por su sitio en la lista: los juegos nuevos, al final de su grupo.

- **Teclas y mandos:** `main.c` los convierte en seis órdenes (izquierda, derecha, arriba, abajo, acción, fuerte) y las pasa a `mando()`. Los códigos de las teclas llegan por `key.filter`, solo al
  apretar: no se sabe si siguen apretadas. El dial se divide entre 16, 8, 4, 2 o 1. Cuántos pasos da el de verdad por vuelta no está medido.
- **El marco:** los juegos de tablero dan una lista de zonas (`Zona`) y `main.c` lo mueve a la más cercana. Guarda los puntos que tapa y los devuelve; para leer la pantalla,
  `parches/sdk-marco.patch` añade `ic_gfx_copy` al cargador.
- **Música de Bloques** (`cancion.c`): el hilo lee el WAV de la SD, lo pasa a 8 kHz mono y deja hasta un segundo por delante en un anillo de 8.192 muestras; el gancho del altavoz lo va cogiendo.
  `w_falta` cuenta las muestras que no llegaron a tiempo: 0 en el emulador, que no tarda lo mismo que una tarjeta real. Las de fábrica llevan melodía, bajo y acordes.

## Los textos
Los de la pantalla y los de los manuales siguen las reglas de ASD-STE100 (inglés técnico simplificado), llevadas al español y a la radio:
- Una orden por frase, con el verbo delante: «Toca `ENVIAR`». Veinte palabras como mucho; lo comprueba `tests/test_ayuda.c`.
- Presente y voz activa. Nada de adornos, preguntas al lector ni frases hechas.
- Una palabra para cada cosa, siempre la misma: *tocar* la pantalla, *apretar* un mando, *transmitir*, *indicativo*, *locator*, *informe*.
- Las palabras de radio no se traducen ni se explican de más: `ALC`, `CQ`, *pile-up*. Los botones y teclas se nombran como se ven.
- Pasos, numerados. Si algo puede salir mal, se dice qué hacer.

## La ayuda
`comun/ayuda.h/.inc` y `src/ayuda_txt.h` de cada app; lo que es igual en varias, en `comun/ayuda_comun.h`. Hasta diez temas. El texto se parte solo en líneas y páginas.

## La letra (0.7)
`comun/letra2.c` sustituye a `ic_gfx_text` a doble tamaño: Aileron con cuatro grises, en la misma celda de 12 x 14, con acentos y con el cero cruzado. Basta incluir `letra2_usa.h` y compilar `letra2.c` en la app.
Los datos (5 kB) los hace `herramientas/letra_apps.py`. Van en cada app y no en el cargador: lo que crece el cargador se lo quita a todas.
JUEGOS va muy justa de memoria: las tablas grandes, con `ic_alloc`. EMULA, más: menos de 1 kB libre.

## Pantalla grande
`Vis_*`, en `comun/menu.inc`. La app tapa la pantalla de la radio, pero solo retiene la entrada mientras hay un dedo puesto: así el dial y las teclas
siguen siendo de la radio, y los toques no llegan a lo que está tapado. Se guarda en `LINCE.SET` (`big`, `green`). El amarillo y el naranja no cambian con el texto verde.

## CI-V desde una app: viable, sin hacer (26-12-2026)
Mirado en el programa 1.43 y probado en el emulador, no en una radio.
- El bus que sigue los ajustes de velocidad, dirección y *transceive* es SCIF0 (`0xE8007000`); por eso se toma por el conector `REMOTE`. El otro, SCIF1 (`0xE8007800`), sería el del USB.
- **Enviar:** la radio manda sus respuestas desde `0x20396AD4 + 0x66` (hasta `FD`) con el aviso en `+0xCA` y el bit 6 de `0x20390039`. Puesta ahí una trama propia,
  salió entera (`FE FE E1 94 03 FD`), también tres seguidas. El propio programa espera a que el bus esté libre y comprueba el eco.
- **Recibir:** lo dirigido a la radio queda en `0x20396AD4 + 1`. Pero ella lo toma por una orden suya y contesta `FA`. Hace falta un enganche nuevo que lo aparte antes.
- **Falta:** funciones y permiso nuevos en el cargador, no mandar mientras la radio responde a un programa del PC, y probarlo con un aparato de verdad.
- Solo CI-V. Un aparato con otro protocolo no se puede manejar así. Muchos amplificadores y acopladores ya siguen a la radio solos con `CI-V Transceive`, sin app.

## Las órdenes CI-V por dentro (26-12-2026)
Mirado en el programa 1.43 y probado en el emulador, no en una radio.
- **Quien las ejecuta:** `0x2000B03C`. Lee la orden en `0x20396CBC` (`[0]` quién la manda, `[1]` orden, `[2]` suborden y datos, hasta `FD`) y su largo en `0x20390033` (los bytes de orden,
  suborden y datos, más 3). Contesta en `0x20396D20` (destino, radio, orden, datos, `FD`; `FB` hecho, `FA` no) y pone a 1 `0x20390034`.
- **Quien la llama:** `0x2000B258`. Copia lo que llega por `REMOTE` (`0x20396AD4`) o por USB (`0x20396BC8`), pone en `0x20390036` de dónde viene (0 o 2) y copia la respuesta al puerto.
- **La tabla:** `0x2018AA4C`, 8 bytes por orden, de `00` a `2A`: `[0]` primera ficha, `[4]` lista de subórdenes acabada en `FD`. Las fichas, en `0x2018ABA4`, 16 bytes: permisos y largos,
  función que cambia, función que lee y comprobación previa.
- **Probado:** 50 lecturas (frecuencia, modo, niveles, medidores, previo, AGC, NB, NR, notch, filtros) y cuatro cambios (squelch, previo, atenuador y potencia), leídos después.
- **Órdenes nuevas:** los números sin usar tienen un 0 en la tabla, así que hay sitio. Sin probar.
- **Espectro:** el barrido en uso son 475 bytes en `0x203DEFB1`; el contador de barridos, `0x203FA170`; la pantalla de la radio lo pinta en `0x20056388`. `0x20055AE8` hace la copia que
  sale por USB, en `0x203FA1A0`: los 475 puntos, fuera de margen (`+1DB`), modo (`+1DC`), y centro, ancho y bordes en Hz (`+1E0` a `+1EC`). El emulador no da datos de espectro.

- **`ic_civ()` e `ic_scope()`** (`parches/sdk-mando.patch`, permiso `radio.control`): una app da una orden CI-V y la hace la propia radio, con sus comprobaciones. No pasa por ningún puerto,
  y espera si hay una orden de fuera en marcha. **Se niega a todo lo que transmite** (PTT, CW, memorias de voz, sintonizar el acoplador), a apagar la radio, a borrar o editar memorias y al
  menú `SET`, menos el control de tono (puntos 1 a 20). Una memoria solo se escribe como lo hace la radio: el VFO en el canal elegido (`09`). `ic_gfx_color()` da el número de un color.
- **El emulador devuelve a la radio sus propios avisos CI-V** (*transceive*): al poner DATA, el aviso vuelve y lo quita. Las pruebas lo apagan con `1A 05 00 71 00`.

## PANELES
`mods/comun/panel`, lo común a las cuatro apps; `mods/panel_y`, `panel_k`, `panel_x` y `panel_i` solo eligen el estilo (`PANEL_Y`...). `radio.c` habla con la radio desde `ui.tick`: una pregunta cada 8 ms como mucho, dos de cada tres para los medidores. Lo que solo usa una hoja se pregunta con esa hoja abierta.
Las órdenes esperan en una cola de 8 y salen de una en una; tras cada una se vuelve a leer el valor de verdad. El hilo dibuja: `estilo_y.c`, `estilo_k.c`, `estilo_x.c` y `estilo_i.c` son listas de zonas, cada una con
una clave de lo que enseña; se pinta solo la que cambia, en memoria (`lienzo.c`), y se copia entera a la pantalla para que no parpadee. `comun.c` son las hojas, iguales en los cuatro estilos. `ventanas.c` son las ventanas pequeñas y la rejilla `FUNC`. `piezas.c` es lo que comparten los estilos: medidores en arco, espectro en relieve, filtro y sonido.
- **El sonido** llega a 48 kHz por `audio.rx`, en una interrupción: solo se guarda, a 12 kHz. La FFT (512 puntos, con enteros) y el dibujo van en el hilo que pinta. Al transmitir no llega.
- **Pantallas de cada estilo:** `Est_de()` elige la lista de zonas según `X_vista`: Y tiene tres (a los lados, en alto, uno solo); I, otras tres (dos VFO, uno solo, espectro grande); K y X, dos (normal y espectro grande).
- **Ventanas:** antes de abrirse se guarda lo que tapan (`bajo`) y al cerrar se devuelve. Con una abierta, el relieve sigue moviéndose debajo; las cascadas y el sonido esperan, porque se mueven con lo que hay en la pantalla. Tocar fuera la cierra y, si es el espectro, no mueve el dial.
- **`PANEL_Y.SET`, `PANEL_K.SET`, `PANEL_X.SET`, `PANEL_I.SET`:** `PN2` y `X_vista` en tres octetos, con siete bits cada uno. Los de dos octetos, de la 0.7, también valen.
- **Señales por 2 o por 4:** `R_paso` guarda en `R_onda` una copia del barrido. Se busca el ruido (el valor que deja debajo un tercio de los puntos) y se estira solo lo que sobresale.
- **dBm:** sale del medidor S, con S9 = -73 dBm. Es aproximado: el medidor de la radio no está calibrado.
- **Cortes al hablar:** `1A 05 00 14`, `15` y `16` (WIDE, MID, NAR), un octeto: arriba, el corte alto (0 a 3: 2500, 2700, 2800, 2900 Hz); abajo, el bajo (0 a 3: 100, 200, 300, 500 Hz). Comprobado en el emulador.
- **Botones y mandos:** `ic_front` da la tabla del frontal, con lo que está apretado (octetos 13 a 17) y los contadores de los mandos. `TEC` en `main.c` dice cuáles son del panel; las demás las atiende la radio y el panel lo enseña. Mientras una del panel está apretada, `ic_input_grab` hace que la radio no la vea. Más de 0,6 segundos es una pulsación larga.
- **Otro estilo:** una lista de zonas nueva y su `Estilo` con los colores; las hojas salen solas. Todo un estilo tiene que caber en 250 colores: al cambiar se empieza la tabla de cero.
- **Los mandos de la radio:** la app no se queda con las teclas ni con el dial. Solo captura la pantalla mientras hay un dedo puesto.
- **La letra** es Aileron (CC0), en mapas de bits con `herramientas/letra_panel.py`.
- **Las escalas** (S, potencia, ROE, ALC, compresión, corriente, tensión) salen de los puntos que da Icom en su guía CI-V, unidos con rectas.
- **Sin confirmar en detalle en una radio** (la 0.6 funciona en la de EA2OY): el espectro de verdad (el emulador no lo da; se probó con datos inventados), si la app va suelta con él, y los medidores al transmitir.

## ANTENA
`mods/antena`. `medir.c` es lo único que transmite; `cuentas.c`, los números; `vistas.c`, las pantallas; `main.c`, el dedo y los archivos. Dibuja con el `lienzo.c` de PANELES, con acentos (`ACENTOS`).
- **`ic_meter`** (`parches/sdk-medidor.patch`, permiso `radio.read`): directa, reflejada y temperatura sin tratar, y el coeficiente de reflexión de 0 a 4096. Hace la cuenta de la radio: a la reflejada le quita
  la fuga de fábrica (`directa x cal[1] / cal[0]`, calibración en `0x203DEE4E`), y la multiplica por la corrección de su grupo de bandas. Con la directa en 20 o menos contesta `0xFFFF`, "no se sabe": la radio daría ROE 1.
- **Un punto:** dial a 1500 Hz de la frecuencia, `USB-D`, y un tono de 1500 Hz por la memoria de voz. Espera a que haya directa, 80 ms para que se asiente y 120 ms leyendo. Tope, 0,6 s; el cargador corta a los 2 s.
  En los 1500 Hz de abajo de cada banda va en `LSB-D`, con el dial por encima: en USB el dial quedaría fuera y la radio no transmite.
- **Antes de emitir** lee de vuelta frecuencia, modo y potencia. Si no son los pedidos, no emite.
- **Si la radio se niega** en el primer punto de una banda (por ejemplo, 70 MHz), marca `NO` y sigue. Si ya había dejado, para.
- **Para** con ROE por encima del corte en dos puntos seguidos, sin directa, con el medidor de potencia demasiado alto, con la temperatura a medio medidor, con la pantalla, una tecla, el PTT, la lista de apps o al cerrarse.
- **`ANTENA.TMP`:** cómo estaba la radio. Se escribe y se lee de vuelta antes de tocar nada, y se borra al devolverlo todo. Si sigue ahí al abrir la app, la devuelve.
- **Archivos:** `ANTENA.SET` (ajustes), `ANTENA1.CSV` a `ANTENA8.CSV` y `ANTSONDA.CSV` (lo leído en `MEDIDORES`).
- **Sin confirmar en una radio:** ver si las direcciones de los medidores dan lo esperado, cuánto tarda la directa en asentarse, y qué potencia sale de verdad con 5 y 10 W.

## Carpetas, teclas apretadas y colores (0.7)
`parches/sdk-carpetas.patch` añade al SDK:
- **Carpetas:** `ic_dir_open/read/close/make/delete`, `ic_file_rename` e `ic_card_space`. Con `S:\\` se llega a toda la tarjeta. Van por la misma cola que los archivos. En `docs/PENDIENTE-0.7.md` están las direcciones.
- **`ic_front`:** la tabla del frontal, para saber qué teclas están apretadas ahora. `key.filter` solo avisa al apretarlas.
- **`ic_gfx_palette`:** cambiar los 256 colores de golpe.
- **`ic_gfx_argb`:** el color que tiene un número, para mezclar con él.
- **`ic_launcher_hold`:** mientras se llame cada segundo, `QUICK` necesita unos seis segundos para abrir la lista. Los juegos la usan de botón. Si la app se cuelga, caduca sola.
- **`split.py`:** con `-O2`, un `MOVT` puede servir a varios `MOVW`. Antes el cargador no lo aceptaba.

## El armazón de las apps con pantalla propia
`mods/comun/marco/marco.c`: lienzo de 480 x 272 en memoria, dedo, teclas, mandos, teclado, avisos, menús, listas que se arrastran y ayuda. La app solo pone las funciones `App_*`, que corren en su hilo.
La usan ARCHIVOS, EMULA, CARRERAS, DOOM y WXFAX. `mr_prisa` dice cuánto descansa el hilo en cada vuelta: 5 ms, 1 ms o nada si el juego va tarde. `Mr_Fino()` es el reloj al milisegundo.
`parches/sdk-rapida.patch` copia la imagen y la memoria de cuatro en cuatro octetos.
`SOLO_TEXTO` quita las letras grandes y ahorra unos 12 kB. `MARCO_AUDIO` pasa a la app el audio de recepción.

## EMULA
`mods/emula`. Núcleos propios: 6502 (NES), SM83 (Game Boy), Z80 (Master System, Game Gear y el sonido de Mega Drive) y 68000 (Mega Drive). No llevan código de otros emuladores ni ROM.
- **Comprobados en el PC** contra Unicorn y contra modelos en Python: `tests/test_68k.py` y `tests/test_8bit.py`. `herramientas/roms_prueba.py` hace los cartuchos de prueba, propios.
- **Memoria:** los cartuchos de hasta 1 MB van enteros; los mayores se leen de la SD a trozos, con caché.
- **Velocidad:** las líneas se dibujan de cuatro en cuatro puntos (`N4` en `emu.c`). `vueltas()` detecta cuando el 68000 o el Z80 dan vueltas esperando y descuenta de golpe las que faltan: el resultado es exactamente el mismo. En Mega Drive, las tejas con prioridad se apuntan en la primera pasada.
- **Si no da abasto:** se dejan de dibujar hasta cuatro imágenes seguidas, y `Son_Grabado` lee más despacio cuando queda poco sonido guardado.
- **Al tocar el dibujo o los procesadores:** pasar los mismos juegos por la versión de antes y la nueva con `tests/emula_pc.c`, y comparar puntos y sonido de todos los cuadros.
- **Para imitar una radio más lenta:** bajar `INSNS_PER_TICK` del emulador de 12 a 5. Así salió el fallo del sonido que vio EA2OY; con 12 no se nota.
- **Teclas:** `J_Tecla` cambia A y B de sitio en las Sega, para que queden en orden.
- **Tamaño:** queda algo más de 1 kB libre. Antes de añadir algo, medir.
- **Sin hacer:** mappers raros de NES, chips dentro del cartucho (SVP, SuperFX...), y ZIP.

### EMULA NEO (`mods/neogeo`)
- **Es EMULA compilada otra vez,** con `NEO` definido y una sola máquina, `neo.c`. Se hizo aparte porque EMULA llena su hueco (152.044 de 152.320 octetos).
- **Sin BIOS de nadie.** `neo.c` hace lo que los juegos le piden: entradas, empezar, borrar letras y dibujos, y volver. Lo demás vuelve sin hacer nada.
- **Todo el cartucho se lee de la SD,** en páginas de 8 KB (`Pg`). En el ensayo hicieron falta de 1 a 20 lecturas por segundo. Con trozos de 128 octetos serían cientos.
- **Colores:** la consola tiene 4096 y en pantalla caben 191. Se reparten según hacen falta. Si se acaban, se usa el más parecido y en el cuadro siguiente se reparten de nuevo.
- **Velocidad,** con el emulador al paso de la radio (`ipt=5`): de 44 a 59 cuadros por segundo de juego. Se dibuja uno de cada dos o tres.
- **Sonido:** `z80.c` lleva el procesador de sonido e `ym2610.c` el chip: FM, tres tonos, seis canales ADPCM-A y uno ADPCM-B. El Z80 no se cuenta mientras espera sin hacer nada. Con el sonido apagado no se sintetiza, pero el chip sigue contestando.
- **Chips de los cartuchos grandes:** Metal Slug X, Garou, KOF 98, Metal Slug 3 y PVC, según el número del juego. El funcionamiento sale de MAME; el código es propio.
- **Probado** en el emulador con 16 juegos: todos arrancan. Al paso de la radio (`ipt=5`): Metal Slug, 44; Metal Slug 2, 42; Metal Slug 3, de 49 a 59; KOF 98, de 34 a 44. Garou baja a 29 en su presentación. Metal Slug 4 solo se ha visto en la portada, y ahí no suena.
- **Sin saber:** cuánto tarda la SD de verdad. El emulador no lo imita.

## LINCE-BUS
Protocolo y órdenes, en `docs/LINCE-BUS.md`. El código es `sdk/src/bus.c`, dentro de `parches/sdk-bus.patch`.
- **Gancho:** `[sites.civ]` en `0x2000B2E0`, detrás de la llamada que atiende cada orden CI-V. La radio contesta `FA` a la `7F`, y ahí se cambia por la respuesta nuestra.
- **Las apps** no cambian para el ratón ni los diales: se suman en `ic_touch`, `ic_front` y la cuenta de los mandos. Para lo demás: `ic_bus_key`, `ic_bus_pad`, `ic_bus_say`, `ic_bus_told`, `ic_bus_grid` e `ic_bus_ports`. En el armazón, `App_Letra`.
- **La tarjeta** la atiende el hilo del cargador, para no parar la radio.
- **Es un ajuste para todas las apps.** No se apaga app por app. Lo que llega solo lo recibe la que está abierta.
- **`Cm_Tick`** (`mods/comun/callar.inc`) apaga espectro, NB, NR y notch automático en los juegos y los devuelve, repitiendo si la radio está ocupada. No deja marca en la SD: con un corte de luz se quedan apagados.

## Internet (0.9)
Lo da un ESP32 con LINCE Web por LINCE-BUS. La radio pregunta y el ESP32 contesta.
- **Cargador** (`parches/sdk-red.patch`): `ic_red_ask` manda una pregunta, `ic_red_got` recoge la respuesta y nada espera. La pregunta sale por donde la radio deja sus respuestas CI-V. `ic_red_state` dice si el aparato ha hablado en los últimos 5 s.
- **La hora:** el cargador la pide cada poco y corrige `ic_clock`, solo minutos y segundos: la hora local sigue siendo la de la radio. Así la tienen todas las apps sin cambiarlas.
- **Poner en hora la radio** (`mods/reloj/src/ponhora.c`, 0.9.1): con `1A 05 00 95` la hora y luego `1A 05 00 94` la fecha. La radio pone los segundos a cero, y por eso se manda al cambiar el minuto. En el emulador llega 0,14 s después. `parches/sdk-reloj.patch` abre solo esas dos órdenes. Prueba: `herramientas/probar_ponhora.py perdida|bien|noche|sin`.
- **En las apps** (`mods/comun/red.inc`): `Red_Pide` baja una página, `Red_Abre` y `Red_Manda` llevan una conexión TCP. Una página cada vez, y 56 octetos por trama. `solar.inc` saca los datos de NOAA.
- **NAVEGADOR** (`mods/navegador`): `html.c` pasa el HTML a una tira de texto y marcas, y no sabe nada de la radio: se prueba en el PC. `pag.c` la reparte en líneas y la pinta. Las letras salen de la de 15 puntos, ampliadas. Las fotos usan `imagen.c` de ARCHIVOS.
- **VOACAP** (`mods/voacap`): mapa día y noche con predicción HF por país usando `Red_Pide` (`GET` a `http://ohb.hamclock.app/ham/HamClock/fetchBandConditions.pl`, protocolo público de [Open HamClock Backend](https://github.com/openhamclock/voacap-service); idea inspirada en [OpenHamClock](https://github.com/accius/openhamclock)). Al abrir cruza `FT8\CTY.BIN` con `PAISES` (`mods/comun/mundo.h`) por FNV-1a en memoria y cierra `CTY.BIN` al instante. Guarda ajustes en `VOACAP.SET`. `voa_proto.h` construye la URL y lee la tabla 24×9 solo con aritmética entera (sin `%f` ni `sscanf`/`strtof`). Pruebas: `tests/test_voacap.c` y `herramientas/probar_voacap.py`.
- **Límites del ESP32:** 64 KB por página, sin `POST`. Por eso no se sube a QRZ, ClubLog ni LoTW.
- Los instantes guardados con `ahora | 1u` se comparan con signo: pueden ir 1 ms por delante.

## Frecuencia automática (0.9)
`Men_Bandas` da las frecuencias del modo y `frecuencia()`, en `mods/comun/menu.inc`, elige la más cercana con `Fr_Lejos`. Se mueve la primera vez que se abre la app y al elegir otro modo a mano. No se mueve si el modo cambia solo (RSID, o el dial en FT8), ni sale de 26 a 28 MHz. FT8 y LQ lo llevan en `ui.c`; HELL y APRS, en su `main.c`. Se guarda en `LINCE.SET`, `auto`.

### LQ (`mods/lq`)
Los archivos de `src/` incluyen los de `mods/ft8/src` con `LQ` definido. Cambian los tonos de sincronía (`costas.c`) y los mensajes (`lq_msg.c`, `varicode.inc`). Si se toca FT8, hay que probar las dos.
- **LQ16** es el cuarto modo (`M_LQ16`, solo con `LQ` definido). Es la trama de LQ8 a la mitad de velocidad: símbolo de 320 ms, tonos a 3,125 Hz, turno de 30 s y 25,28 s de emisión. Los 49 vectores oficiales tienen los mismos tonos en los dos.
- Para saber si un modo lleva cuatro tonos, `rx_es4(modo)`. No vale mirar si es distinto de cero.
- Los bloques de memoria se piden para el modo más grande (`M_LARGO`) y los demás los reutilizan. LQ16 deja de escuchar en 28,2 s, para descifrar antes del turno siguiente.
- La grabación en silencio de T8 dura 28 s en LQ, para que quepa LQ16.
- Un modo sin frecuencias en `LQFREQ.TXT` usa las de LQ8, y al sintonizarlas no se cambia de modo.

## CARRERAS
`mods/coches`. La pista son tramos con curva y altura; `motor.c` pinta el suelo con perspectiva fila a fila, y los coches y objetos, que vienen ya dibujados desde siete lados en `COCHES.BIN`.
`herramientas/coches_datos.py` hace ese archivo: coches, seis paisajes y rótulos, todo propio. La música son cuatro canciones propias, sintetizadas en `musica.c`.
Se miraron juegos libres: Cannonball necesita las ROM del OutRun original, y las versiones con SFML son para ordenador. Ninguno valía para la radio.

## DOOM
`mods/doom`. El motor es el de GBADoom (sale de PrBoom), sin ensamblador, a 480 x 272. `motor.h` es lo que la app ve de él; `d_juego.c`, el puente.
- **WAD:** se lee de la SD a trozos (`w_wad.c`), en su formato original: niveles, texturas y dibujos se preparan al vuelo.
- **Memoria:** una zona de unos 905 kB (`z_zone.c`). Lo del nivel va fijo; el resto es caché, y se tira primero lo más viejo. Lo usado en el cuadro que se está pintando no se tira (`z_marca`): si no queda sitio, ese trozo no se pinta.
  En el bloque de 256 kB van `DOOM.BIN` y la copia de la pantalla para el fundido. En los menús, esa copia guarda las fichas de las partidas.
- **Tamaño:** quedan unos 0,9 kB libres de los 152.576 bytes. Antes de añadir algo, medir.
- **`DOOM.BIN`:** lo hace `herramientas/doom_datos.py` con las tablas del motor y los textos en los dos idiomas (`mods/doom/datos`). No lleva nada del juego.
- **Sonido:** efectos y música MUS con síntesis FM de dos operadores y los timbres del propio WAD, a 8 kHz (`i_sonido.c`).
- **Partidas:** son una copia de la memoria del nivel. Si cambia la app, el nivel empieza de nuevo con las armas que tenías.
- **Errores del motor:** `I_Error` sale con un salto a `d_juego.c`, y la app lo dice y vuelve a la lista. La radio no se para.
- **Pruebas:** `tests/doom_pc.c` en el PC (los nueve niveles de `DOOM1.WAD`, con la misma memoria que en la radio) y `herramientas/probar_doom.py` en el emulador, con `WAD=ruta`. Sin probar: Doom II, TNT, Plutonia y Freedoom.
- El WAD no va nunca a Git ni al instalador, ni tampoco fotos con sus dibujos.

## WXFAX
`mods/wxfax`. El decodificador es el de IMAGEN (`imagen/src/wefax.c`). La copia de la pantalla es de 905 puntos de ancho y 16 grises; el archivo, de 1810 y 256.
- **Centrar:** cada línea nueva se gira al llegar. Las que ya estaban en el archivo se giran al acabar, en un archivo nuevo; el de antes no se borra hasta el final.
- **Horarios:** `herramientas/fax_horas.py` saca `horas.h` del PDF de la NOAA pasado a texto con `pdftotext -layout`.

## Ajuste de la hora
`mods/ft8/src/sync.c`; las reglas están explicadas en [USO.md](USO.md#la-hora) y los números, en ese archivo. En FT2 las estaciones no
empiezan todas en el mismo instante (Decodium arranca algo tarde), y por eso solo corrige lo que se sale de −150 a +850 ms. En la
práctica solo actúa con el reloj atrasado: lo que llega más de medio segundo tarde queda fuera de la ventana de escucha.
Comprobado en el emulador: −700 ms lo corrige, +300 ms se oye sin corregir, +700 ms no se oye.

## Qué se ha comprobado (24-12-2026)
**La 0.4 (26-12-2026), en la IC-7300 real de EA2OY:** las apps funcionan (confirmado por su dueño, sin detalle por modo).

**La 0.4, en el PC y en la radio emulada:** más de 60 pruebas de las siete apps, en español e inglés, y las de instalar, volver a la oficial y
tarjetas dañadas (la app estropeada se rechaza y las otras seis se abren). Cada app aguanta además toques al azar y una SD que falla, sin colgarse.

**En una IC-7300 real** (la de EA2OY, 26-12-2026, 0.3 beta sobre la 1.43 oficial): se instala por el menú, arranca (`1.43 dev` al encender) y las apps se
abren. `SIDESW.TXT`, que escribe el cargador en la SD, confirma que corre desde la cara B con `CFW 1.43 dev.7ccc`. Primera lectura de `POWER` a los 3,8 s de
encender: para volver a la oficial hay que tenerlo pulsado desde antes. Con la 0.3 no se probó ahí la recepción con antena, la transmisión ni esa vuelta.

Lo de la tabla, en el PC o en la radio emulada.

| Prueba | Resultado |
|---|---|
| RTTY 45, PSK31 y PSK63 | La app lee entero lo que ella misma transmite, y no saca texto del ruido ni de FT8. No comparado aún con otro programa |
| CW con teclado | La radio emulada manipula, acaba sola y se corta con el botón |
| Olivia y Contestia, 9 modos | fldigi y la app leen el texto entero |
| SSTV, 15 modos | Se reciben bien; las frecuencias coinciden con las de pySSTV donde lo tiene |
| JS8 | Descifra las 9 grabaciones reales que JS8Call trae para sus pruebas. 14.876 mensajes al azar dan las mismas tramas, bit a bit, que sus reglas. Nada inventado en 60 turnos de ruido. No se ha cruzado con el programa en marcha |
| JTTY | Los ejemplos de la especificación y 20.000 mensajes al azar, bien. Sus tonos son idénticos a los de OpenX6100 y cada uno lee al otro. Nada inventado en 30 minutos de ruido. No se ha cruzado con WSJT-X |
| WSPR | Descifrado a −22 dB por el receptor de la app; los 162 símbolos, idénticos a los de un codificador ajeno (SM0YSR) en 7 indicativos |
| Transmisión en la radio emulada | Olivia, WSPR (111 s), Martin M1 (115 s) y PD 290 (290 s), enteros; se cortan con el botón |
| Ocho grabaciones del usuario | Quedan idénticas byte a byte tras transmitir |
| Hora, con el reloj 0,7 s mal | FT8 y FT4 lo corrigen; FT2, solo si va atrasado |
| Recepción de las otras cinco apps | Sin cambios respecto a lo anterior |
| Instalar, corte de luz a mitad y vuelta a la oficial | Bien |

## Seguridad de la actualización
Comprobado en el emulador: la actualización por el menú solo escribe la otra mitad (la original queda idéntica byte a
byte); con un corte de corriente a mitad de la escritura arranca la oficial, porque la marca de cambio se escribe la
última; una SD ausente, cortada o con archivos dañados no impide arrancar. En la memoria de ajustes cambian 13 bytes
de 65536. Instalando
desde la 1.43 oficial hay 0 escrituras en el arranque (0-0x10000) y 0 en la cara A: el programa de Icom se salta los bloques de 64 kB que no cambian. Desde
otra versión no se ha probado. Por menú no hay copia completa de la memoria; por hardware, `IC391` es una flash SPI de 8 MB (EN25Q64; el emulador
la trata como 16 MB) y hay JTAG en `J491`: ver [HB-7300](https://github.com/VK3TR/HB-7300/blob/HEAD/docs/recovery.md) e
[ic7300-homebrew](https://github.com/jeskko/ic7300-homebrew/blob/HEAD/notes/ic7300-hardware.md). Sin probar en una radio.

## Sensibilidad medida en el PC
Señales sintéticas; SNR en 2500 Hz. En la radio puede ser menos.

| Modo | Resultado |
|---|---|
| FT8 / FT4 / FT2 | Mitad de los mensajes a −20,6 / −16,6 / −13,5 dB |
| JS8 normal / rápido / turbo / lento | 88 % a −20 / 84 % a −18 / 84 % a −15 / 84 % a −23 dB |
| FT8 con ayuda, a −21 dB | De 33 % a 58 % en un CQ, 73 % si es para ti y 88 % en un contacto. Sin falsos en 300 turnos de ruido, igual que FT4 y FT2 |
| JTTY | 97 % a −13 dB, 57 % a −14 dB |
| RSID | 95 % a −12 dB, 56 % a −14 dB |
| WSPR | 8 de 8 a −26 dB, 6 de 8 a −28 dB |
| CW, 20 ppm | 100 % a −3 dB, 83 % a −8 dB |
| RTTY 45 | 94 % a −4 dB, 59 % a −6 dB |
| PSK31 / PSK63 | 99 % a −8 dB / 99 % a −5 dB |
| Olivia | 94-100 % a −13 dB |
| Fax | Sincronía hasta unos 5 dB |

Cambiando `diag` a `true` en `mods/ft8/module.toml` se graba `FT8DIAG.TXT`, para medir lo que tarda en la radio. El log ADIF guarda FT4 y FT2
como `MFSK` con `SUBMODE`.

## Base
- `base/ic_cfw_apps`: https://github.com/JJ1BBY/ic_cfw_apps, commit `21cd2a48fc7744d0306079cdf5e55746391ab6a8` (SDK 0.2.3)
- `base/ic705-emulator`: https://github.com/JJ1BBY/ic705-emulator, commit `889d2ffda49edab5cf22501b840ef3d41a4db9ad`
- `base/arm`: Arm GNU Toolchain 14.3.Rel1 · `base/venv`: Python 3.14 con los requisitos del emulador
- Firmware de Icom **1.43** (`7300_143.dat`): cada usuario lo descarga de
  https://www.icomjapan.com/support/firmware_driver/4800/ y lo deja en `firmware/`.

`base/`, `firmware/` y `work/` no se suben a Git. `base/` lo prepara `herramientas/compilar.ps1`. El firmware de Icom y lo que sale de él no se publica nunca.

## Decisiones
- Colección de apps sobre un cargador existente, no un firmware propio.
- La app no cambia los límites de transmisión: manda lo que permita la propia radio, también en CB.
- La hora se afina con lo que se oye, pero no se toca el reloj de la radio ni se hace caso a una sola estación.
- Ningún indicativo de fábrica: `mycall` y `mygrid` van vacíos en todas las apps, y sin indicativo no se transmite. Así nadie sale al aire con
  el de otra persona. No poner nunca uno real como valor por defecto.
- La frecuencia solo cambia si se toca una banda (`ic_radio_mode` y `ic_radio_tune`).
- CW se transmite con el manipulador de la propia radio, en trozos de hasta 128 letras. RTTY va como AFSK en USB, por la memoria de voz.
- Todo se prueba en el emulador antes de grabar nada en la radio, y graba el usuario.
- Un firmware modificado conviene grabarlo desde el lado original, para no borrar la copia de fábrica. Encima de LINCE también funciona (comprobado en una radio real).

## Compilar
```powershell
powershell -ExecutionPolicy Bypass -File herramientas\compilar.ps1
```

La primera vez, el script descarga a `base/` los dos repositorios de JJ1BBY en la versión probada, aplica
`parches/sdk-voz-larga.patch`, `parches/sdk-sonido.patch`, `parches/sdk-marco.patch`, `parches/sdk-mando.patch`, `parches/sdk-rapida.patch`, `parches/sdk-medidor.patch`, `parches/sdk-carpetas.patch`, `parches/sdk-lista.patch`, `parches/sdk-bus.patch`, `parches/sdk-red.patch` y `parches/sdk-reloj.patch`, baja el compilador de Arm (comprueba su SHA-256) y prepara Python. Después compila las treinta y tres apps. Con
`-SoloPreparar` no compila, y con `-Zip RUTA` usa un compilador ya descargado.

Salen `work\out\mod.dat` (firmware con cargador), `work\out\MODS\` (las apps) y `flash_a.bin` (para el emulador), y una copia lista para
la tarjeta en `work\SD`. `mod.dat` y `MODS` tienen que ser de la misma compilación.

Para compilar solo algunas apps, desde Git Bash: `bash herramientas/construir.sh work/prueba ft8 wspr`.

## Instalador
`herramientas/hacer_instalador.py VERSION` crea `work\LINCE-7300-VERSION.zip` con lo compilado en `work\out`. Para que lo publicado
corresponda al código, exige que las fuentes estén en un commit: compilar siempre después del último cambio.

Cada copia del proyecto crea su clave de firma (`base/ic_cfw_apps/work/keys/module.key`) y el cargador solo abre apps firmadas con ella. Por eso
dos compilaciones nunca son iguales byte a byte y no se pueden mezclar. El ZIP publicado sale de un clon limpio, con una clave de usar y tirar.
Para probar en el emulador hace falta la carpeta de salida entera: arranca con `flash_a.bin`, no con `mod.dat`.

Dentro va `lince.bin`: el cargador, que ocupa una zona vacía del programa de Icom, y solo los bytes que cambian fuera de ella. El generador
falla si algún trozo de 16 bytes del cargador o de las apps está también en el firmware oficial. En el PC de cada persona, `instalar.ps1`
descomprime el programa oficial, aplica los cambios, lo vuelve a comprimir y exige que el SHA-256 sea el del `mod.dat` compilado.

**Probado el 24-12-2026** en Windows 11: con ZIP, con `.dat`, arrastrando, sin firmware, con firmware o ZIP roto, con una app dañada, sin
aceptar, con descargas repetidas, desde carpetas con `[ ]` y `&`, y abierto sin descomprimir el ZIP. Publicado como beta en GitHub (`v0.1.1-beta`) el mismo día, por decisión de EA2OY, antes de probarlo en una radio real.

## Pruebas en PC
`tests/test_navtex.c` prueba el decodificador. `tests/test_app.c` prueba la app completa con una radio simulada
(modos `normal`, `sin-sd` y `atasco`).

`tests/test_ft8_rx.c` (se compila con `tests/compilar_ft8_rx.sh`) mide la recepción de FT8, FT4 y FT2: `tabla`
(constantes contra Decodium), `curva MODO SNR N` y `ruido MODO N` (falsos).
`tests/probar_ft8_onda.sh` compara la onda que transmite la app con la de Decodium / WSJT-X.

`tests/test_imagen.py`, `test_cw.py`, `test_olivia.py` y `test_wspr.py` prueban los decodificadores nuevos con señales de
emisores ajenos donde los hay (pySSTV, fldigi, el codificador WSPR de FÉNIX para mcHF). `tests/radio_falsa.c` maltrata una app
entera (compilarla en 32 bits): toques al azar, SD que falla, cierres, y control de lo que dibuja y de su memoria.

`tests/test_emisores.py` descifra lo que transmiten las apps: Olivia y Contestia con el receptor de fldigi (`olivia_rx.cpp`) y con el
nuestro; SSTV contra pySSTV instante a instante y con nuestro receptor; WSPR con el nuestro. `emisor simbolos` da los símbolos WSPR
para compararlos con otro codificador. `tests/test_teletipo.py` prueba RTTY y PSK con ruido, sin señal y con lo que transmite la app. `tests/test_qso.c` prueba los contactos de FT8 sin radio: qué se contesta a cada mensaje. `tests/test_trabajados.c` prueba la memoria de estaciones trabajadas, el lector del log con archivos rotos, la distancia y el buscador de hueco. `tests/test_sync.c` prueba el ajuste de la hora con estaciones mentirosas. `tests/test_fskid.c`, el indicativo en tonos de SSTV. `tests/test_rsid.c`, el RSID con ruido. `tests/test_jtty.c` (con `tests/compilar_jtty.sh`), JTTY entero.

`tests/test_js8.py` (con `tests/compilar_js8.sh`) compara las tramas de JS8 con las reglas de JS8Call, mide la sensibilidad y los falsos, y lee las grabaciones de
JS8Call si se le dan. En `radio_falsa.c`, `CON_JS8` pone el diccionario en la SD falsa.

## Pruebas en el emulador
Primero, una vez: desde `base/ic705-emulator`,
`python -m emu_unicorn.bootcheck7300 ../../firmware/7300_143.dat --save-eeprom work/ic7300/eeprom_after_init.bin`. Después, desde la carpeta del proyecto:

- `herramientas/probar_navtex.py`: arranque, apertura desde la SD, emisión con ruido, pantalla y archivo. Unos 4-6 min.
  Con `anadir`, la SD ya trae un `NAVTEX.TXT` y la app debe añadir al final.
- `herramientas/diag_audio.py` y luego `herramientas/probar_cierre.py`: instantánea con la app abierta, y cierre.

- `herramientas/probar_menus.py ft8|imagen|wspr|navtex [carpeta] [en]` y `probar_texto.py menu|rtty|psk31|cw`: primer arranque, idioma, menú, bandas y modos nuevos.
- `herramientas/probar_ft8_lista.py [carpeta] [auto|hound]`: la lista de FT8 (trabajadas, países, distancia, filtros), los ajustes y llamar a quien habla con otro; responder solo; una expedición y los vigilados.
- `herramientas/probar_ft8.py FT8|FT4|FT2 contesta|llama`: un QSO completo contra una estación simulada que oye lo que
  la radio transmite. Comprueba mensajes, turnos, log y memoria T8. Unos 5-10 min. Opciones, en el propio archivo. La variable
  `FT8PC` debe apuntar al ejecutable que sale de `tests/compilar_ft8_rx.sh`.
- `herramientas/probar_dsc.py`, `probar_balizas.py`: DSC, filtros, balizas y cambio de banda en WSPR.
- `herramientas/probar_imagen.py sstv|fax|manual|corte|galeria|horarios`, `probar_texto.py cw|olivia|varias|centrar|rsid`, `probar_wspr.py wspr|calibra`: cada
  app nueva, de la señal al archivo de la SD.
- `herramientas/probar_js8.py oir|oidas|tx|rapido|repite|menu|sin_dic`: oír a cinco estaciones con la hora mal, contestar, menús y SD sin diccionario.
- `herramientas/probar_jtty.py oir|tx|menu`: cuatro estaciones, contestar y menús.
- `herramientas/probar_tx.py olivia|sstv|wspr [llena] [para]`: transmite, descifra en el PC lo que la radio entrega a su DSP y
  comprueba que las memorias de voz quedan como estaban. `PCBIN` es la carpeta de los programas del PC.
- `herramientas/probar_morse.py`: descifra lo que va al altavoz, lo compara con lo que la app dice que manda, y contesta bien y mal.
- `herramientas/probar_juegos.py 0|1|2|3 [carpeta] [en]`: abre todos los juegos de un grupo; mira por dónde sale el sonido, que no transmita y el VOX.
- `herramientas/probar_archivos.py 1..6`, `probar_emula.py`, `probar_coches.py` y `probar_wxfax.py auto|manual|menus|hora|foto`: las cuatro apps nuevas. EMULA necesita `ROMS`, la carpeta con los cartuchos de `roms_prueba.py`.
- `herramientas/probar_paneles.py y|k|x|i 1..11 [carpeta] [en]`: los paneles, un estilo y una parte cada vez; se pueden lanzar a la vez. Toca cada botón y lee después la radio por su clavija
  `REMOTE`. `tests/ver_paneles.c`, en el PC: dibuja todas las pantallas y, con `-DREVISA`, avisa de textos que no caben, se pisan o quedan tapados, y cuenta los colores (hoja 99).
- Apps de la 0.8: `probar_logbook.py 1..3`, `probar_dxmap.py`, `probar_fonia.py 1|2`, `probar_audiolab.py 1|2`, `probar_escaner.py 1|2`, `probar_aprs.py 300|1200`, `probar_selcal.py`, `probar_reloj.py chu|wwv` y `probar_hell.py`, con `[carpeta] [en]`.
- `herramientas/probar_lq.py LQ8|LQ4|LQ2|LQ16 contesta|llama [carpeta]`: un contacto completo. Antes hay que pasar `tests/test_lq.py` en el PC, que deja el programa `work/pc/test_lq.exe`. Con `LQREF` (el programa que sale de `tests/lq_ref.cpp` y `lq_lib`), la otra estación es la biblioteca oficial.
- `herramientas/probar_neogeo.py JUEGO.neo [carpeta] [seg=N] [ipt=5]`: abre, mide, juega, guarda y carga. El juego lo pone cada uno. **Ni el juego ni sus fotos van a Git.**
- `herramientas/probar_lincebus.py puerto|raton|teclas|tarjeta|servicios|apagado [carpeta]`: el bus, con octetos por los dos puertos serie.
- `herramientas/probar_usb_apps.py texto|ft8|logbook|archivos|juegos|coches|doom|emula|neogeo [carpeta] [ROM]`: teclado y mandos en cada app.
- `herramientas/esp32_falso.py`: el ESP32 de mentira de las pruebas de la 0.9. Con `probar_cluster.py normal|pierde|sin`, `probar_linceweb.py red|hora|version`, `probar_navegador.py leer|zoom|formu`, `probar_voacap.py` y `probar_red.py logbook|dxmap|aprs|reloj`, todas con `[carpeta]`.
- `herramientas/probar_frecuencia.py APP [carpeta] [no]`: la frecuencia automática, y que el dial queda libre.
- En el PC: `tests/html_pc.c` (HTML, también roto a propósito), `tests/spots_pc.c` (los spots) y `tests/test_qr.py` (el QR, leído con OpenCV).
- `tests/test_ym2610.py`: tonos, volumen y temporizadores del chip de sonido, en el PC.
- `herramientas/probar_silencio.py`: que los juegos callan la radio y la devuelven.
- `herramientas/probar_antena.py 1..6 [carpeta] [en]`: ANTENA, por partes. El emulador no tiene transmisor: la directa y la reflejada se inventan según la frecuencia, y se compara lo medido con lo inventado.
- `tests/banco_antena.c`, en el PC: el motor que transmite contra una radio de mentira, con 16 averías (cable suelto, ROE alta, potencia de más, calor, lecturas que fallan, dial movido, cierre a medias...).
  Mira en cada paso la potencia, la frecuencia, lo que dura el tono y que todo vuelva a su sitio. `tests/ver_antena.c` dibuja las pantallas y avisa de textos que no caben.
- `herramientas/probar_mandos.py bloques|patos|flechas|marco [carpeta] [carpeta con WAV]`: JUEGOS con las teclas y los mandos. Se pueden lanzar a la vez.
- `herramientas/probar_dos.py accion1|accion2|mesa1|mesa2|mandos [carpeta] [en]`: JUEGOS para dos: TWIN PBT contra el dial, las teclas de cada mano y dos mandos por LINCE-BUS.
- `tests/prueba_canciones.c`: las canciones de Bloques, `BLOQUES.TXT` y los WAV, también rotos.
- `herramientas/probar_pantalla.py texto|js8|jtty|navtex|wspr|ft8 [carpeta]`: pantalla grande y texto verde. Con `GRANDE=1`, las demás pruebas usan esos ajustes, para mirar las fotos.
- `herramientas/probar_ayuda.py APP [carpeta] [en]`: todas las páginas de la ayuda de una app. `tests/test_ayuda.c`, en el PC: que quepan, y las frases largas.
- `herramientas/probar_todas.py`: todas las apps en la SD, abiertas una tras otra dos veces sin apagar. Mira también que cada una se vea.
- `herramientas/probar_apertura.py [carpeta] [app...]`: la app que arranca con la lista de apps aún en pantalla. Ahí `ic_overlay_open` contesta 0;
  por eso las apps la llaman en cada `on_tick` hasta que contesta 1. Hay que hacerlo así en toda app nueva.
- `herramientas/auditar_firmware.py`: qué cambia `mod.dat` respecto al oficial, instrucción por instrucción.
- `herramientas/probar_actualizacion.py`, `probar_vuelta.py` y `probar_tarjeta.py`: instalar, volver a la oficial y SD dañadas.

Límites conocidos de esta prueba:
- **Se pierden dos bloques de audio (1,5 ms) cada 1,5 s.** El programa de Icom consulta cada 250 µs si hay audio nuevo y,
  cuando la consulta coincide con la llegada, el aviso se borra. Se nota como un escalón en el fax. En la radio depende
  de sus relojes: hay que mirarlo.
- El "TX" rojo de la pantalla lo pone el emulador; no hay transmisión.
- **Audio activado a mano.** El modelo de la 7300 no genera el reloj de audio que el firmware espera al arrancar
  (P2_9 y P3_5). Si se conecta, hasta el firmware original se para. La prueba pone la bandera `0x2039038C`
  con la radio ya en marcha.
- El audio es sintético. El receptor, el DSP y la transmisión no se emulan.
- El emulador usa Unicorn 2.1.4 con los parches 0002-0007 de `emu_unicorn/unicorn-patches` (se compila como dice su
  README, en `work/unicorn`). Sin ellos los hilos comparten los registros de coma flotante y la pantalla sale mal.
- El tiempo de cálculo es aproximado (una instrucción por ciclo): la radio real puede tardar más en descifrar.
- La SD virtual debe tener 1 GB o más: con 256 MB la radio la toma por FAT16 y no la monta.
- El SDK no puede crear carpetas: las apps guardan sus archivos en la raíz de `IC-7300`.
