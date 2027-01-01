# Manual de las apps

*[This guide in English](USAGE.en.md)*

Mantén `QUICK` y toca la app; repítelo para cerrarla, o usa `CERRAR APP` en su menú. Las apps usan la parte baja de la pantalla y se
apartan si la radio dibuja ahí: quita el espectro y cierra los menús. Los archivos van a la carpeta `IC-7300` de la SD.

La lista tiene nueve páginas:

1. FT8, LQ, FONÍA y CW/RTTY/PSK/Olivia.
2. FELD-HELL, JS8, SSTV y WXFAX.
3. WSPR, JTTY, APRS y NAVTEX.
4. SELCAL, MORSE, LOGBOOK y DX MAP.
5. ESCÁNER, RELOJ, JUEGOS y CARRERAS.
6. EMULA, EMULA NEO, DOOM y ARCHIVOS.
7. PANEL Y, PANEL K, PANEL X y PANEL I.
8. ANTENA, AUDIO LAB, DX CLUSTER y LINCE WEB.
9. NAVEGADOR y VOACAP.

En la lista de la radio, los nombres salen en inglés: `VOICE`, `SCANNER`, `TIME CHECK`, `GAMES`, `RACING`, `FILES`, `EMULATORS` y `ANTENNA`. Llevan al lado el español.

![Lista de apps](img/lista.png)

## La primera vez
Las apps empiezan en inglés. Para ponerlas en español, toca `IDIOMA / LANGUAGE` en el menú o en los ajustes de cualquier app. Vale para todas y se queda guardado.

El indicativo te lo pide cuando vayas a transmitir. Si tienes
puesto `MY CALL` en la radio, sale ya escrito y solo tienes que pulsar `OK`. Idioma, indicativo y locator valen para todas las apps y
se guardan en `LINCE.SET`.

## El menú, igual en todas
`MENU` está abajo a la derecha. En FT8, toca antes la lista para abrir la pantalla entera.

![Menú](img/menu.png)

| Botón | Para qué |
|---|---|
| `BANDA` | Lleva la radio a la frecuencia y al modo del modo digital elegido. Aquí está también `FRECUENCIA AUTOMATICA` |
| `INDICATIVO`, `LOCATOR` | Ver y cambiar tus datos |
| `IDIOMA / LANGUAGE` | Idioma, pantalla grande y texto verde |
| `AYUDA` | Cómo se usa esa app, por temas. La tienen todas las apps |
| `CERRAR APP` | La cierra |

![Ayuda, por temas](img/ayuda.png)

**Frecuencia automática:** al abrir la app, o al elegir otro modo, la radio va a la frecuencia de trabajo más cercana. Pasa una sola vez: después el dial es tuyo.
Si ya estás en una frecuencia del modo, no se mueve. De los 11 metros no te saca. Para quitarla, toca `BANDA` y luego `FRECUENCIA AUTOMATICA`. En FELD-HELL y APRS está en el botón de la frecuencia.

**Pantalla grande:** 13 líneas en vez de 5, con la frecuencia en pequeño arriba. El dial funciona igual. Para volver a la normal, toca esa línea de arriba.
Al transmitir sale sola la normal, para que veas los medidores. En FT8 no hace falta: toca la lista. SSTV y fax tienen su botón `VER`.

Las frecuencias son las habituales. Comprueba que puedes usarlas y que están libres antes de transmitir.

El botón de abajo a la izquierda es el modo (en SSTV está junto a `VER`; NAVTEX no tiene). EXIT vuelve atrás.

## Transmitir
FT8, JS8, JTTY, RTTY, PSK, Olivia, SSTV y WSPR transmiten igual: la radio emite una **memoria de voz** y la app cambia su sonido por el suyo.
Mandan las comprobaciones de la radio, y ninguna app cambia la potencia ni los límites.
CW es distinto: lo manipula la propia radio.

- **Radio:** USB, `COMP` apagado, `TBW` ancho y poco ALC.
- **Potencia:** JS8, JTTY, RTTY, PSK, Olivia, SSTV y WSPR transmiten sin pausas. No pases de la mitad de la potencia y vigila la temperatura.
- **`PREPARA SD`:** antes de emitir, la app escribe en la SD un archivo de silencio tan largo como la transmisión. En una
  tarjeta lenta puede tardar.
- **Tus grabaciones:** JS8, JTTY, RTTY, PSK, Olivia, SSTV y WSPR usan una memoria de voz vacía. Si las ocho están ocupadas, apartan la T8 y la devuelven al
  cerrar la app. FT8 usa siempre la T8. Si se va la luz, la devuelve la primera app que transmita.
- **Parar:** el mismo botón que empezó, que se pone naranja.
- **Indicativo:** viene vacío y sin él no se transmite.

| Aviso | Significa |
|---|---|
| `TX NO PERMITIDA` | La radio no deja transmitir ahí o tiene la transmisión bloqueada |
| `RADIO OCUPADA` | Ya está haciendo otra cosa: un menú, otra memoria de voz |
| `PON CW Y BK-IN` | Para transmitir CW, la radio debe estar en CW y con `BK-IN` puesto |
| `TX CORTADA` | Se cortó desde la radio |
| `SD: NO PUEDO TX` | No se pudo preparar la memoria de voz: SD ausente, llena o protegida |

## FT8, FT4 y FT2

![FT8: para ti, CQ, países nuevos y estaciones ya trabajadas](img/ft8.png)

- Toca la lista para abrir la pantalla entera; `VOLVER` la cierra y se sigue recibiendo.
- El botón de modo cambia FT8 → FT4 → FT2. `CQ` llama y `PARAR TX` corta.
- **Tocar dos veces una línea llama a esa estación**, esté llamando CQ o hablando con otra. Si te ha llamado ella, se le manda ya el informe.
  Al terminar ese contacto la app se para; si estabas llamando CQ, sigue llamando.
- **Colores:** naranja, es para ti; rosa, una estación [vigilada](#vigilar-u-ocultar-estaciones); azul claro, un CQ; gris, ya trabajada en esta banda y modo; amarillo y con `*`, país nuevo.
- A la derecha de quien manda su locator sale la distancia. El país sale de la tabla `FT8\CTY.BIN` de la SD.
- **`MENU > VER`** elige qué se ve: `TODO`, `SOLO CQ` o `CQ NUEVOS` (quien no has trabajado en esta banda y modo). Lo que es para ti sale siempre.
- En `MENU > AJUSTES`, tres páginas (`MAS` pasa de una a otra). `GUARDAR` los aplica.
  - Diferencia con UTC (viene 1; en verano, 2), reintentos y ajuste de la hora.
  - `BUSCAR HUECO`, encendido de fábrica: transmite en un sitio libre, lo más cerca posible de tu `TONO`. Apagado, siempre en tu tono; si hay alguien, espera.
  - `CQ A`: a todos, a un continente, DX, POTA, SOTA, TEST...
  - `TURNO DEL CQ`: par, impar o `AUTO`, que elige el que tenga menos estaciones.
  - `LEER CON AYUDA`, encendido de fábrica: aprovecha lo que ya se sabe del mensaje (tu indicativo, el de quien te contesta) para leer señales más débiles.
    En FT8, medio decibelio más en los CQ y hasta 2 dB en mitad de un contacto.
  - `RESPONDER SOLO` y `HOUND`: ver abajo.
- Al tocar una línea, la lista se queda quieta 6 segundos para que puedas tocarla otra vez. Un turno vacío no borra lo que había.
- Al abrir la app se lee `FT8LOG.ADI`. Puedes poner ahí el log de otro programa: caben unas 8.000 estaciones.
- Archivos: `FT8LOG.ADI` (log), `FT8FREQ.TXT` (frecuencias, editable), `FT8VIG.TXT` (estaciones vigiladas) y `FT8.SET` (ajustes).
- FT2 es el de Decodium (IU8LMC), comprobado con su código. No se ha comprobado con otras variantes.

![FT8 transmitiendo](img/ft8_tx.png)

### Responder solo
`MENU > AJUSTES`, tercera página, `RESPONDER SOLO`. Está apagado cada vez que abres la app. Encendido, y sin ningún contacto en marcha:

- Contesta a quien te llama y a los CQ de quien no has trabajado en esa banda y modo. Prefiere un país nuevo; si no, la señal más fuerte.
- Completa el contacto, lo apunta y busca otro. Si no responde, llama tantas veces como digan `REINTENTOS` y pasa a otro.
- `DEJARLA TRAS FALLOS`: con ese número de contactos fallidos (2 de fábrica) deja a esa estación hasta que cierres la app, por si no te oye o ya ha apagado. Si te llama ella, sí le contesta.
- `CONTESTAR CQ DX`: apagado de fábrica. Los `CQ DX`, `CQ NA` y parecidos puede que no sean para ti; si lo pones en `SI`, también los contesta. `CQ POTA`, `SOTA`, `WWFF`, `IOTA`, `TEST` y `QRP`, sí.
- **Se apaga** con `PARAR TX`, al cambiar de modo o de banda desde la app, y al llegar a `PARAR TRAS TX` transmisiones sin que toques la pantalla. Son 20 de fábrica, y se puede elegir de 10 a 500 o `NUNCA`. Cada toque pone la cuenta a cero.

Úsalo contigo delante de la radio: en muchos países no se permite una estación que transmite sola.

### Vigilar u ocultar estaciones
Las estaciones del archivo `FT8VIG.TXT` de la SD se resaltan en rosa, salen con cualquier filtro y tienen preferencia al responder solo. La app crea el archivo con
las instrucciones; se cambia en el ordenador y se lee al abrir la app. Una línea por estación, 100 como mucho:

| Línea | Qué hace |
|---|---|
| `EA8ABC` | Vigila esa estación |
| `EA8*` | Vigila todas las que empiezan así |
| `-EA8ABC` | No se ve ni se le contesta solo, salvo que te llame: entonces sí sale |

### Expediciones (Hound)
Muchas expediciones usan el modo *Fox*: contestan a varios a la vez. Enciende `HOUND` en la tercera página de ajustes y toca dos veces a la expedición.

- Llama por encima de 1000 Hz, y sigue llamando hasta `MAXIMO DE TX`.
- Cuando te da el informe, contesta en el tono de ella. Al recibir su `RR73` apunta el contacto y termina, sin mandar 73.
- Los mensajes dobles, `K1ABC RR73; W9XYZ <KH7Z> -08`, se leen siempre, también con `HOUND` apagado.
- Se apaga cada vez que abres la app. **No sirve para SuperFox**, que es otra señal.

### La hora
Pon la radio en hora lo mejor que puedas. A partir de ahí la app afina escuchando (`AJUSTAR HORA` en `MENU > AJUSTES`, encendido de fábrica):

- Mide el retraso de cada estación, **una vez por indicativo**, y usa el valor central.
- Hacen falta tres estaciones de acuerdo que sean al menos el 60 % de las oídas. Una estación con el reloj mal no te mueve.
- Un cambio de más de 0,3 s tiene que repetirse en dos turnos, y no se hace nunca con un contacto en marcha. Entonces se
  aplica de una vez. Los pequeños se aplican poco a poco, como mucho 0,1 s por turno.
- En la cabecera, `DT` es el retraso medio de lo que oyes y `ADJ+1.3` lo que la app ha corregido. Si tu reloj va
  varios segundos mal no oirás a nadie, o saldrá `PON HORA`: pon la radio en hora a mano.
- **FT2 se corrige solo a medias.** Si tu reloj va atrasado, lo arregla (hasta 1,5 s). Si va adelantado más de medio segundo, las
  señales se salen del turno y no oirás a nadie. Por eso, empieza siempre un minuto en FT8 o FT4: la corrección se conserva.
- No toca el reloj de la radio. Con `AJUSTAR HORA` apagado, manda el reloj.
- **Con un ESP32 y LINCE Web,** la hora viene de Internet y no hace falta nada de esto. [Cómo ponerlo](#internet-con-un-esp32).

## JS8

![Mensajes JS8](img/js8.png)

Mensajes escritos a mano que llegan con señales tan débiles como las de FT8. Se entiende con [JS8Call](http://js8call.com/), el programa de ordenador.

- **Antes de nada:** radio en USB y en hora, con un par de segundos de margen. Los turnos se afinan solos con [las mismas reglas que FT8](#la-hora). Elige la banda en `MENU`.
- **Leer:** cada mensaje sale con su señal en dB. En gris, los que aún están llegando; en amarillo, los que son para ti; en azul, los tuyos.
- **Contestar:** toca el mensaje. Se abre el teclado con el indicativo de esa estación ya escrito. Escribe y pulsa `ENVIAR`.
- **Textos preparados, `CQ` repetido y log:** [como en CW y RTTY](#textos-datos-y-log), con sus propios textos. `HB` avisa de que estás ahí, `SNR` le dice a la otra estación cómo te llega y `73` se despide.
- **Un mensaje largo ocupa varios turnos.** `TX 2 DE 5` dice por cuál va. `PARA` corta.
- **La app elige un hueco libre** para llamar.
- Todo se guarda en `JS8.TXT`.

![Estaciones JS8 oídas](img/js8_oidas.png)

`MENU > OIDAS Y BUZON`:

- **Oídas:** quién se ha oído, con qué señal, hace cuánto y su locator. Toca una y salen doce botones: preguntarle cómo te oye (`SNR?`), su locator (`GRID?`),
  su estación (`INFO?`), a quién oye (`HEARING?`)... Los diez primeros **transmiten al tocarlos**. `MENSAJE` y `ESCRIBIR` abren el teclado.
- **`BUZON`:** los mensajes que te dejan con `MSG`. En amarillo, los que no has leído. Toca uno para leerlo entero y contestar. Se guardan en `JS8BUZON.TXT`.
- **`AUTO`:** contesta solo a lo que te preguntan a ti (`SNR?`, `GRID?`, `INFO?`, `STATUS?`, `HEARING?`, `AGN?`) y da el recibido a los `MSG`. Está **apagado
  cada vez que abres la app**, y la barra pone `AUTO` mientras funciona. Nunca contesta a las llamadas a todos ni reenvía mensajes de otros, y se apaga si nadie toca la
  pantalla en una hora. Úsalo contigo delante de la radio.
- `BORRAR` vacía la lista y el texto de la pantalla, no los archivos.

| Velocidad | Turno | Cuándo |
|---|---|---|
| `NORMAL` | 15 s | La que usa casi todo el mundo |
| `RAPIDO`, `TURBO` | 10 y 6 s | Con buena señal |
| `LENTO` | 30 s | Con señales muy flojas |

Solo se oye a quien use **tu misma velocidad**. Se elige en el botón de la izquierda.

| Aviso | Significa |
|---|---|
| `FALTA JS8.BIN` | Falta el diccionario en la carpeta `IC-7300` de la SD. Sin él casi no se puede escribir ni leer texto |
| `NO PUEDO ENVIAR` | JS8 no admite ese texto o tu indicativo. Los que llevan barra tienen límites |
| `[?]` al final | El mensaje ha llegado con algún fallo |
| `[...]` | Falta un trozo |
| `RELOJ MAL` | Tu reloj va más de 3 segundos mal |

## JTTY

![Mensajes JTTY](img/jtty.png)

Texto de teclado con señales débiles: el modo nuevo de WSJT-X. **No necesita la radio en hora.** Es muy reciente y todavía puede cambiar.

- **Antes de nada:** radio en USB. Las frecuencias de 14.090 y 7.090 kHz son las que propone WSJT-X; las demás de la lista las ha elegido LINCE, junto a las de RTTY.
- **Leer:** oye a todas las estaciones del paso de banda. En amarillo, lo que es para ti; en azul, lo tuyo.
- **Contestar:** toca un indicativo y elige un [texto](#textos-datos-y-log), o pulsa `TX` y escribe.
- **Cabe hasta 80 letras.** Van unas 5 cada 2 segundos. Los indicativos, `CQ` y los informes van comprimidos y salen mucho antes.
- El primer botón cambia entre ver `TODO` o solo los `CQ Y PARA MI`. `MENU > BORRAR LISTA` limpia la pantalla.
- Se guarda en `JTTY.TXT`; sus textos preparados, en `TEXTJTTY.TXT`.
- Comprobado con otro programa que lo tiene (OpenX6100), no con WSJT-X en el aire.

## Textos, datos y log
Igual en CW, RTTY, PSK, Olivia, JS8 y JTTY.

![Textos preparados](img/textos.png)

**El teclado.** Las flechas mueven el cursor, y también puedes tocar el texto donde quieras corregir. `SIGNOS` cambia a los signos; salen apagados los que
ese modo no puede transmitir. Los botones de abajo:

| Botón | Hace |
|---|---|
| `TEXTOS` | Doce textos preparados: llamar, responder, informe, concurso, despedida, ejercicio de emergencia y tres libres |
| `ULTIMO` | Recupera lo último que enviaste |
| `DATOS` | Los del contacto: su indicativo, nombre, informes y números de concurso |
| `CQ REP` | Llama con el primer texto, espera y vuelve a llamar |

- **Contestar rápido:** en CW, RTTY, PSK, Olivia y JTTY, toca un indicativo de lo recibido. Salen los textos ya preparados para esa estación. Tocar un texto lo escribe
  con todos los datos puestos; nada se transmite hasta `ENVIAR`.
- **Cambiar un texto:** `TEXTOS > CAMBIAR` y toca el que quieras. También en el ordenador: están en `TEXTOS.TXT` los de JS8, en `TEXTJS8.TXT`, y los de JTTY, en `TEXTJTTY.TXT`; una línea
  para cada uno, `NOMBRE=TEXTO`. Para volver a los de fábrica, borra el archivo.
- **`CQ REP`:** eliges los segundos de espera y cuántas veces, 50 como mucho. Para con `PARA`, al tocar un indicativo o al acabar.
- **`APUNTAR`**, en `DATOS`, guarda el contacto en `LINCELOG.ADI`, que admiten los programas de log. Va en hora UTC, según `HORA - UTC` de los ajustes de FT8 (1 en invierno y 2 en verano, en la península).
- **Concursos:** `MI NUMERO` sube solo con cada contacto apuntado. Se puede corregir, y se recuerda al apagar.

Estas marcas se cambian por el dato al escribir el texto:

| Marca | Dato | Marca | Dato |
|---|---|---|---|
| `<MYCALL>` | Tu indicativo | `<CALL>` | El suyo |
| `<MYNAME>` | Tu nombre | `<NAME>` | El suyo |
| `<MYQTH>` | Tu población | `<RST>` | El informe que le das |
| `<MYLOC>` | Tu locator | `<NR>` | Tu número de concurso |

## CW, RTTY, PSK y Olivia

![Teclado para transmitir](img/olivia_tx.png)

El botón de la izquierda abre la lista de modos. La app recuerda el último.

| Modo | Radio | Recibe | Archivo |
|---|---|---|---|
| CW | CW para transmitir; CW o USB para recibir | Hasta seis estaciones a la vez. Seis receptores entre 200 y 3000 Hz, de 6 a 45 ppm. Cada fila, una estación: tono, velocidad y texto (gris si ha callado) | `CW.TXT` |
| RTTY 45 | USB | 45,45 baudios y 170 Hz. Reconoce solo si la señal está invertida | `RTTY.TXT` |
| PSK31, PSK63 | USB | BPSK | `PSK.TXT` |
| Olivia, Contestia | USB | Nueve combinaciones de tonos y ancho | `OLIVIA.TXT` |

- **RTTY y PSK, varias estaciones a la vez:** lee hasta seis. Toca el tono (`Hz`), arriba, para pasar de ver una a ver la lista. En la lista, toca el texto de una
  para quedarte con ella. Si no eliges, sigue sola a la que esté transmitiendo.
- **Centrar una señal:** en la lista de CW, RTTY o PSK, toca los hercios de una fila. La app mueve el dial para dejarla en el centro del filtro y comprueba que sigue
  ahí. Solo mueve la frecuencia cuando lo tocas.
- **Olivia** se engancha sola a la señal que encuentra.
- **RSID**, el aviso que fldigi manda antes de transmitir: si se oye uno, la app pasa sola a ese modo y a ese tono. Se elige en `MENU`: `NO`, `OIR` (de fábrica) u
  `OIR Y TX`, que además lo emite antes de tus transmisiones. No cambia de modo a mitad de un contacto. En CW no se emite.
- **Transmitir:** `TX` abre el teclado. Puedes escribir o usar los [textos preparados](#textos-datos-y-log). `ENVIAR` transmite, hasta
  240 letras, y `PARA` corta. RTTY, PSK y Olivia salen en el tono de la última estación oída o, si no hay ninguna, en el de fábrica.
- **Transmitir CW:** pon la radio en CW y con `BK-IN`. Manipula la propia radio, a la velocidad que tenga puesta (`KEY SPEED`).
- **RTTY es AFSK en USB**, no el modo `RTTY` de la radio: pon la radio en `USB`. Con `BANDA` ya queda puesto.
- **PSK31:** si la aguja del ALC se mueve, baja la potencia. Con ALC la señal se ensancha y molesta a los de al lado.

## SSTV y fax

![Transmitir una foto](img/sstv_tx.png)

El botón de modo elige SSTV o FAX 120, 90 o 60. SSTV va en USB, y en 40 y 80 m en LSB; el fax, siempre en USB. `VER` pasa a pantalla completa y EXIT vuelve.
- **Recibir SSTV:** Robot 36/72, Martin M1/M2, Scottie S1/S2/DX, PD 50/90/120/160/180/240/290 y SC2-180. `AUTO` detecta el modo;
  tocándolo se fuerza uno, para una imagen ya empezada. Guarda `SSTV_fecha.BMP`.
- **Transmitir SSTV:** `MENU > TRANSMITIR`, o `VER` y `TRANSMITIR`. El primer botón elige la imagen, el segundo abre la lista de modos, y `EMITIR` empieza.
  Mientras esa página está abierta no se recibe.
  - La imagen es la última recibida o una foto tuya (al elegir foto, la recibida deja su sitio; su BMP sigue en la SD): `SSTVTX1.BMP` a `SSTVTX9.BMP`, en la carpeta `IC-7300`. En Paint: `Guardar
    como > Imagen BMP > 24 bits`. Vale cualquier tamaño normal (hasta unos 5000 puntos de ancho); se recorta por el centro.
  - **`TEXTO`** elige qué se escribe en la foto: `CQ SSTV`, contestar a alguien, su informe, 73 o un texto tuyo. Ahí mismo se quita o se pone tu
    indicativo, y el **FSKID**: tu indicativo en tonos, al final, que otros programas leen solos.
  - Duración: de 37 s (Robot 36) a casi 5 minutos (PD 290).
- **Galería:** `MENU > GALERIA`. Las últimas 64 imágenes guardadas, con su hora, frecuencia y quién la mandó, si venía con FSKID. `ENVIAR` lleva una foto a transmitir. Las
  guardadas con una versión anterior no salen: la lista está en `IMAGENES.TXT` y empieza con la 0.4.
- **Horarios de fax:** en modo FAX, `MENU > HORARIOS DE FAX`. Los próximos mapas de Hamburgo (`DWD`) y Northwood (`GYA`), en hora UTC; en naranja, los que ya han
  empezado. Toca un mapa y después una frecuencia, y la radio va allí. Están en `FAXHORA.TXT`, que se puede cambiar en el ordenador. Son horarios publicados en 2022 y 2024: pueden haber cambiado.
- **Fax, solo recepción:** dial 1,9 kHz por debajo de la frecuencia publicada (`BANDA` ya lo descuenta). Empieza y para solo. `EMPEZAR` lo hace a mano;
  entonces, toca en pantalla completa el borde del mapa para centrarlo. `AMPLIAR` y arrastrar para ver detalle. Guarda
  `FAX_fecha.BMP`.

## WSPR y calibración

![Estaciones WSPR oídas](img/wspr.png)

- **Recibir WSPR:** elige la banda en `MENU > BANDA` (o pon USB, por ejemplo en 14095,6 kHz), con la radio en hora. Descifra cada dos minutos y
  guarda en `WSPR.TXT`. No sube los datos a WSPRnet.
- **Transmitir WSPR:** `TX`, revisa los datos y pulsa `ACTIVAR`. Empieza en el siguiente minuto par y dura 111 s.
  - `ANUNCIA` es la potencia que dice el mensaje. **No cambia la de la radio:** pon en la radio esa misma, 5 W o menos es lo normal.
  - Después emite en parte de los turnos, al azar (20 % de fábrica, hasta 50 %) y nunca dos seguidos. Los demás los escucha.
  - Hay que activarla cada vez que se abre la app. No admite indicativos con barra (`EA2OY/P`): sale `NO CABE`.
  - WSPR no corrige la hora: el reloj debe ir bien, con un segundo de margen.
- **Cambio de banda automático:** `MENU > SALTOS Y RESUMEN`. Toca cada banda hasta que ponga `OYE` u `OYE Y EMITE`. De fábrica no hay ninguna marcada. La radio cambia
  de una a otra cada dos minutos. **La antena debe servir para todas las que emitan:** la app no puede saberlo.
- **`RESUMEN`:** cuántas estaciones se han oído en cada banda y la más lejana, con su distancia y rumbo.
- **BALIZAS** (botón de la izquierda): las 18 balizas NCDXF/IARU transmiten por turnos en 14.100, 18.110, 21.150, 24.930 y 28.200 kHz. La app dice cuál toca, si se
  oye y con qué rumbo, y va llenando un cuadro que enseña qué bandas están abiertas. Necesita la radio en hora. Alguna baliza puede estar apagada.
- **CALIBRAR** (botón de la izquierda): elige en `BANDA` una emisora patrón, RWM o WWV, o pon USB 1 kHz por debajo de otra. Dice cuántos
  hercios marca la radio de más o de menos. No corrige nada: se hace en el menú de la radio.

## NAVTEX y DSC

![Aviso NAVTEX](img/navtex.png)

Elige 518, 490 o 4209,5 kHz en `MENU > BANDA`. A mano: USB y el dial 1,7 kHz por debajo, **516,3 kHz** para 518 y **488,3 kHz** para 490. Los mensajes se guardan en `NAVTEX.TXT`,
también los incompletos, marcados. El mismo aviso repetido solo sale una vez.

- **Colores:** naranja, salvamento; amarillo, temporal o peligro.
- **Elegir avisos:** en `MENU`, qué tipos y qué estaciones se ven. Los de seguridad (A, B, D y L) salen siempre, y lo que no se ve se guarda igual.

![Llamada DSC de socorro, de ejemplo](img/dsc.png)

- **DSC**, las llamadas digitales de barcos y costeras: elige 2187,5, 4207,5, 6312, 8414,5, 12577 o 16804,5 kHz en `BANDA`. Dice quién llama, de qué país, el motivo
  y la posición, y lo guarda en `DSC.TXT`. Casi todo lo que se oye son pruebas.
- **Solo recibe, y no sustituye al equipo de seguridad de un barco.** Si oyes un socorro real, avisa a Salvamento Marítimo.

## MORSE

![Entrenador de morse](img/morse.png)

Aprender y practicar de oído. Suena por el altavoz y no transmite. La primera vez tarda unos segundos: crea en la SD `LINCESON.WAV`, 5 MB de silencio que la
radio reproduce y que la app cambia por sus tonos. **No suena con el VOX puesto:** la app avisa.

- **LETRAS:** para empezar de cero. Primero dos letras; con 18 aciertos de 20 llegan otras dos, hasta 40 signos. Van siempre a 15 ppm (palabras por minuto) o más: se aprende el sonido, no a contar puntos.
- **GRUPOS DE 5, PALABRAS e INDICATIVOS:** escribe lo que oigas y pulsa `OK`. Si aciertas sube 1 ppm; si no, baja 2. Son 25 seguidos.
  `REPITE`, u `OK` sin escribir nada, lo manda otra vez, pero vale la mitad de puntos.
- **PILE-UP:** tres minutos con tres estaciones a la vez, cada una con su tono y su velocidad. Escribe un trozo y contesta solo quien lo lleva; escribe el indicativo entero y queda trabajada.
- **AJUSTES:** velocidad al empezar, pausas más largas entre letras, tono, volumen e idioma.

Los indicativos se inventan al azar. Los récords van en `MORSE.REC`.

## WXFAX

![Esperando un mapa, un mapa recibido, los horarios y las emisoras](img/wxfax.png)

Recibe mapas del tiempo por fax. No transmite.

1. Toca `EMISORAS` y una frecuencia. La app sintoniza la radio y pone USB.
2. Espera. Cuando la emisora empieza un mapa, manda un tono. La app lo oye y empieza sola.
3. Al acabar, el mapa se guarda en la SD: `FAX_fecha.BMP`.

- **Sintonizar:** sin mapa, la pantalla enseña el sonido. El fax tiene que quedar entre `NEGRO` y `BLANCO`. Con el `DIAL` te mueves de 10 en 10 Hz.
- **Mapa ya empezado:** toca `EMPEZAR`. Si sale partido, toca `CENTRAR` y arrástralo a los lados. El archivo queda también centrado.
- **`HORARIOS`:** lo que manda la emisora elegida, en hora UTC. Toca un mapa para programarlo. A esa hora, cada día, la app sintoniza la emisora y lo espera. La app tiene que estar abierta.
- **Ver:** toca el mapa para verlo en toda la pantalla y arrástralo. `ZOOM` tiene tres tamaños.
- **`MAPAS`:** los guardados. También se abren con ARCHIVOS.
- **`AJUSTES`:** idioma, líneas por minuto (120, 90 o 60), guardar o no, contraste, negativo y diferencia con UTC.

Hay 18 emisoras de Europa, América, el Pacífico y Asia. Las frecuencias y los horarios son del documento de la NOAA de marzo de 2025. Las emisoras cambian sin avisar.
SSTV / FAX sigue teniendo su fax.

## ARCHIVOS

![La portada, una carpeta, una foto y un registro ADIF](img/archivos.png)

Un gestor de archivos para la tarjeta SD, como los del móvil.

- **Ver:** toca `Tarjeta SD` para ir por carpetas, o un grupo (fotos, sonidos, registros, textos) para verlos todos juntos. Puedes ordenar y buscar.
- **Elegir:** mantén el dedo en un archivo. Después toca otros.
- **`COPIAR`, `CORTAR`, `PEGAR`, `BORRAR` y cambiar el nombre.** Si ya hay uno con ese nombre, pregunta. Lo borrado no vuelve: no hay papelera.
- **Fotos:** BMP, PNG y JPG (los progresivos no). Ampliar, arrastrar y pasar a la siguiente.
- **Sonido:** las grabaciones de la radio y otros WAV, con su onda. El `DIAL` avanza de segundo en segundo.
- **Registros ADIF:** los contactos en una tabla. Toca uno para ver todos sus datos. Se puede buscar un indicativo.
- **Tablas CSV y textos,** y cualquier otro archivo, en bytes.

Ten cuidado con las carpetas de la radio y con `MODS`: si las borras, las apps dejan de abrir.

## PANELES

![Los tres estilos de PANELES, una ventana y la rejilla FUNC](img/paneles.png)

Cambian la cara de la radio. Son cuatro apps, inspiradas en equipos de otras marcas:

- **PANEL Y:** los dos VFO, uno al lado del otro.
- **PANEL K:** medidor de aguja y cascada.
- **PANEL X:** dos medidores y la frecuencia grande.
- **PANEL I:** dos VFO, medidores de barras, casillas para los ajustes y ocho teclas para el espectro.

En `AJUSTES`, dentro de `MENU` (K) o de `FUNC` (Y, X e I), está `VFO A LA VEZ`: con uno solo, la frecuencia sale más grande (Y y K) o el filtro ocupa más (X). Con `SPLIT` salen los dos.
Los dibujos son propios. Los paneles cambian ajustes de la radio, pero no transmiten: hablas con el micro o el manipulador, como siempre.

**Los botones y los mandos de la radio manejan el panel:**

| Botón o mando | Un toque | Mantenido |
|---|---|---|
| `P.AMP` | Preamplificador | Atenuador |
| `NB`, `NR`, `NOTCH` | Ponerlo o quitarlo | Su nivel |
| `VOX` | VOX. En CW, `BK-IN` | Su nivel |
| `MULTI` | Girar: cambia el nivel que ves. Apretar: pasa al siguiente | Nivel de referencia del espectro |
| `MENU` | Los ajustes (Y y X) o el menú (K) | La pantalla de la radio |
| `FUNCTION` | `FUNC` (Y y X) o recepción (K) | Otra página (Y y X) o los ajustes (K) |
| `M.SCOPE` | Cambiar el espectro | Sus ajustes |
| `QUICK` | Los niveles | La lista de apps |

El dial, `TWIN PBT`, `A/B`, `SPLIT`, `RIT`, `V/M` y las flechas de memoria hacen lo mismo que en la radio, y el panel lo enseña.

En la pantalla:

| Toca | Para |
|---|---|
| Una cifra de la frecuencia | Arriba sube, abajo baja. Si mantienes el dedo, sigue |
| Los Hz (Y, X e I) | Escribir la frecuencia |
| La frecuencia pequeña | Cambiar entre VFO A y B |
| El espectro | Ir a esa señal |
| El medidor | En el K, ver todos. En el Y y el X, el de la derecha elige la segunda escala y el de la izquierda los enseña todos |
| El modo | Cambiar modo, `DATA` y filtro |
| ATT, IPO, AGC, notch... (X, e Y con un VFO) | Elegir en una ventana. NB y DNR se ponen y se quitan con un toque |
| Los botones de la derecha (K) | Cambiar el valor con cada toque |
| El dibujo del filtro (Y y X) | Moverlo (`SHIFT`), estrecharlo (`WIDTH`), quitar un pitido (`NOTCH`) o mover un solo borde (`INNER`) |
| `AUDIO`, `DUAL`, `EXPD` (I) | Enseñar el sonido, uno o dos VFO, y el espectro más grande |
| `GAIN` (I), `SEÑALES` (`ESPECTRO`, `MAS`) | Señales por 2 o por 4 en el espectro. El ruido se queda donde está. Es solo el dibujo |
| `MEDIDOR S` (`FUNC`, o `ESPECTRO`, `MAS`). En el I, el medidor S | La señal en S o en dBm. Es aproximado: sale del medidor de la radio |
| `SPAN`, `SPEED` | Ancho y velocidad del espectro. `STOP` lo congela |
| `3D` (Y y X) o `CASCADA` (K) | Cambiar cómo se ve el espectro |
| `MULTI` (Y y X) | Enseñar el sonido: su onda y sus tonos. Toca cada dibujo para cambiar su escala |
| `PANTALLA` (Y) o `VISTA` (`FUNC`) | Dos VFO a los lados, dos en alto o uno solo |
| `EXPAND` (X), `EXTEND` (K, con `MORE`) | El espectro, más grande |
| `MORE` (K) | Cambiar las teclas de abajo: espectro, o bandas, modo, split, barrido y memorias |

Las ventanas se cierran al elegir. Para cerrarlas sin cambiar nada, toca fuera o pulsa `EXIT`.

**`FUNC` (Y, X e I)** enseña todas las funciones con su valor, en tres páginas. Las que están puestas llevan marco. Si tocas un nivel, sale una ventana con `-`, `+` y una barra que se arrastra. Ese nivel se queda en la casilla naranja, para volver a él con un toque.

En `MENU` (K) y en `FUNC` (Y, X e I) también se abren estas hojas:

| Menú | Qué hay |
|---|---|
| `RECEPCION` | PBT, notch y su ancho, IP+, tiempo del AGC, forma del filtro, *twin peak*, monitor, y un dibujo de lo que deja pasar el filtro |
| `TRANSMISION` | Compresor, ancho, monitor, VOX, acoplador, potencia y micro |
| `SONIDO` (en `TRANSMISION`) o `VOZ TX` (en `FUNC`) | Cómo sale tu voz: ancho, cortes, graves, agudos, micro y compresor. `ESSB` pone lo más ancho que da la radio, de 100 a 2900 Hz, sin compresor |
| `CW` | BK-IN y su retardo, velocidad y tono |
| `FM Y TONOS` | Tono para repetidores, TSQL y squelch |
| `SPLIT Y RIT` | Split a +1, +5 o -5 kHz, RIT y XIT, y dónde recibes y transmites |
| `MEMORIAS` | Las 99 y los bordes P1 y P2: ir, copiar al VFO y guardar. Si está ocupada, pide otro toque |
| `BARRIDO` | Entre P1 y P2, alrededor de donde estás, o por las memorias |
| `TECLEAR` | Escribir la frecuencia, `7.074` o `7074`, y el paso del dial |
| `ESPECTRO` | Ancho, nivel, velocidad, detalle, centro y bordes |
| `MEDIDORES` | Señal, potencia, ROE, ALC, compresión, corriente, tensión y aviso de saturación |
| `ECUALIZADOR` | Graves, agudos y cortes al oír, y graves y agudos al hablar |
| `NIVELES` | Volumen, ganancia RF, squelch, potencia, micro, NB, NR y velocidad de CW |
| `AJUSTES` | Uno o dos VFO, idioma, bloqueo, paso del dial, decir la frecuencia en voz alta y brillo |

- **Mientras transmites,** los botones no cambian nada. Las barras de nivel sí.
- **Lo que no está aquí,** en la pantalla de la radio: temperatura, memorias de voz y de CW, mensajes de RTTY y menú `SET`. Mantén `MENU` para verla;
  para volver, toca `PANEL`, arriba.
- Al abrir, la app enciende el espectro. Al cerrar, lo deja como estaba. Lo que enseña cada panel se guarda en `PANEL_Y.SET`, `PANEL_K.SET`, `PANEL_X.SET` y `PANEL_I.SET`.
- La IC-7300 tiene un solo receptor. No hay segundo receptor ni otras funciones de esos equipos que la radio no pueda hacer.

## ANTENA

![La curva de una banda, todas las bandas, el ajuste y los datos](img/antena.png)

Analizador de antena con los medidores de la radio. **Transmite para medir.** Solo lo hace si tocas `EMITIR Y MEDIR`, y antes enseña bandas, puntos, potencia y tiempo.
Necesita tu indicativo.

**La primera vez:**
1. Conecta una carga artificial. Pon la radio en RTTY, con 10 W.
2. Abre `OPCIONES`, `MEDIDORES`. Ahí la app no transmite: solo lee.
3. Transmite tú unos segundos.
4. Compara `ROE, LA APP` con `ROE, LA RADIO`. Si coinciden, ya puedes medir.
5. Haz también con la carga la primera medida de la app.

**Siempre:** quita el amplificador y mira que la antena esté conectada.

| Pantalla | Para qué |
|---|---|
| `BANDA` | La curva de ROE. Marca el mínimo y los kHz por debajo de 2. Arrastra `A` y `B` con el dedo |
| `TODAS` | Tres puntos por banda, y enseña el mejor. Toca una columna para ver esa banda. `NO`: la radio no transmite ahí |
| `AJUSTE` | Cuánto alargar o acortar el hilo para llevar el mínimo donde quieras. `MEDIR` repite la lectura, en grande, 40 veces como mucho |
| `DATOS` | Pérdidas de retorno, potencia que vuelve y pérdida por la ROE, en el mínimo, en `A` y en `B` |
| `TARJETA` | Ocho sitios, `ANTENA1.CSV` a `ANTENA8.CSV`. `COMPARAR` pone una en gris debajo de la de ahora |
| `OPCIONES` | Potencia (5, 10, 20 o 30 W), corte por ROE, escuchar antes, acoplador, tipo de antena, medidores y ayuda |

- **Para pararla,** toca la pantalla, pulsa una tecla o usa el micro.
- **Cómo cuida la radio:** el primer punto va con 5 W. Cada tono dura menos de un segundo, y luego descansa el doble. Con ROE de más de 3, no pasa de 10 W.
- **Para sola** si la ROE pasa del corte dos veces seguidas, si no sale potencia, si sale de más o si la radio se calienta.
- **Escucha antes** de cada punto. Si hay una señal de más de S9, lo salta y pone una `x`.
- **Al acabar,** vuelven la frecuencia, el modo, la potencia, `SPLIT`, `XIT` y el acoplador. Si se va la luz a medias, abre la app otra vez y los devuelve.
- **La cuenta de alargar o acortar** es para un hilo recto y despejado. Con bobinas o trampas no vale. Corta menos de lo que dice y mide otra vez.
- **No mide** resistencia, reactancia, carta de Smith, filtros ni largo de cable: la radio no sabe la fase. Para eso hace falta un NanoVNA.
- **Un cable largo** pierde potencia y hace que la ROE parezca mejor de lo que es en la antena.

## JUEGOS

![Seis de los juegos](img/juegos.png)

Todos en una app: elige arriba el grupo y toca el juego. Antes de empezar, cada uno explica cómo se juega, con el dedo y con los mandos.

- **ACCION:** Bloques, Serpiente, Flappy Icom, Ladrillos, Pong, Invasores, Asteroides, Alunizaje, Patos, Rana, Laberinto 3D y Comecocos.
- **MESA**, contra la radio: ajedrez (con todas las reglas; la dama corona sola), damas españolas, reversi, 4 en raya, tres en raya, hundir la flota y veintiuna.
  El nivel se cambia con su botón. En el nivel alto de ajedrez, la radio puede pensar unos nueve segundos.
- **PENSAR:** Buscaminas, 2048, sudoku, Sokoban, quince, Colores, Simon y Parejas.
- **RADIO:** ahorcado, prefijos, código Q, el zorro (busca la baliza girando la antena con el dial) y Sintoniza.

`NUEVA` empieza otra vez, el altavoz cambia el volumen y `SALIR`, o la tecla EXIT, vuelve a la lista. Los récords van en `JUEGOS.REC`: en Buscaminas, sudoku, quince, Colores y
Parejas gana el número más bajo. Ningún juego transmite, y tampoco suenan con el VOX puesto.

### Con las teclas y los mandos
Todo se puede jugar con el dedo, y todo, hasta elegir en la lista, sin tocar la pantalla. Mientras juegas, ni las teclas ni los mandos cambian nada en la radio.

| Mano | Tecla o mando | Qué hace |
|---|---|---|
| Izquierda | `MENU` y `FUNCTION` | Izquierda y derecha |
| Izquierda | `M.SCOPE` | La acción: elegir, girar la pieza, disparar, saltar |
| Izquierda | `QUICK` | La acción fuerte: caída en Bloques, bandera en Buscaminas, deshacer en Sokoban |
| Izquierda | TWIN PBT (el de dentro) | Izquierda y derecha, girando. Apretarlo es como `QUICK` |
| Derecha | Mando de sintonía | Lo principal de cada juego: mover la pieza, la pala, la nave, la mira, la antena |
| Derecha | `MULTI` | Arriba y abajo, girando. Apretarlo es como `QUICK` |
| Derecha | `▲` y `▼` | Arriba y abajo |
| Derecha | `XFC` | Pausa. También, tocando el nombre del juego |

- **En la lista y en los juegos de tablero** sale un marco rosa: muévelo con el dial o las flechas y pulsa `M.SCOPE`.
- **`DIAL 1` a `DIAL 5`**, en la lista: lo rápido que responde el mando de sintonía. Si se te escapa, bájalo.
- **`QUICK`, con un toque corto.** Si la mantienes pulsada, se abre la lista de apps. El mando de volumen sigue siendo el volumen.

### Dos jugadores
![Seis juegos para dos](img/juegos_dos.png)

En la portada de dieciséis juegos sale `2 JUGADORES`. Tócalo para empezar. Con `▲` y `▼` también se elige.

| | Jugador 1, mano izquierda | Jugador 2, mano derecha |
|---|---|---|
| Moverse | TWIN PBT, `MENU` y `FUNCTION` (o `NB` y `NR`) | Mando de sintonía, `RIT` y `CLEAR` |
| Arriba y abajo | `P.AMP` y `NOTCH` | `MULTI`, `▲` y `▼` |
| Botón | `M.SCOPE` | `A/B`, o apretar `MULTI` |
| Acción fuerte | `QUICK`, o apretar TWIN PBT | `SPLIT` |

- **A la vez:** Bloques, Serpiente, Flappy Icom, Ladrillos, Pong, Invasores, Asteroides, Patos y Rana. Con el dedo, media pantalla para cada uno.
- **Por turnos:** ajedrez, damas, reversi, 4 en raya, tres en raya, hundir la flota y Parejas. Arriba pone `TURNO J1` o `TURNO J2`. Los mandos del otro no hacen nada.
- **Dos mandos** por LINCE-BUS: uno para cada jugador.
- En Bloques, 2, 3 o 4 filas de una vez mandan 1, 2 o 4 filas de basura al otro.
- En hundir la flota no se ve ningún barco: la radio los pone al azar en los dos mares.
- Las partidas de dos no guardan récord.

### Bloques: continuo o normal
![Portada de Bloques](img/bloques.png)

Se elige en la portada, con su botón o con `MENU` y `FUNCTION`. En `CONTINUO`, el pozo sigue igual al subir de nivel. En `NORMAL`, se vacía. La app recuerda lo que elijas.

Las piezas bajan poco a poco, no a saltos. Cuando una toca el fondo tienes medio segundo para moverla o girarla. Cada movimiento te da otro medio segundo, hasta quince veces.

### Tu música en Bloques
De fábrica suenan Kalinka, Troika y dos melodías de LINCE. Para poner las tuyas, copia en la carpeta `IC-7300` de la SD las que quieras; la que falte será la de fábrica.

| Archivo | Cuándo suena |
|---|---|
| `BLOQUES1.WAV` a `BLOQUES4.WAV` | En los niveles, por turnos |
| `BLOQINI.WAV` | Antes de empezar |
| `BLOQFASE.WAV` | Al pasar de nivel |
| `BLOQBAIL.WAV` | A las 30 y a las 50 líneas |
| `BLOQFIN.WAV` | Al acabar |

WAV sin comprimir, de 8 o 16 bits. Lo mejor es mono a 8000 Hz: es lo que da el camino al altavoz, y un archivo más grande no suena mejor. MP3 no vale. También se pueden
escribir en `BLOQUES.TXT`, una por línea, en RTTTL, con los nombres `NIVEL1` a `NIVEL4`, `FASE` y `FIN`.

## CARRERAS

![El viaje por la costa, el desierto, la nieve y el menú](img/carreras.png)

Un juego de coches. No transmite.

- **`VIAJE`:** cinco etapas contra el reloj. Cada control da más tiempo. Pasa por la izquierda o por la derecha para elegir la etapa siguiente.
- **`CARRERA`:** tres vueltas contra siete coches, en uno de seis circuitos: costa, desierto, Alpes, otoño, ciudad y nieve.

| Para | En la pantalla | En la radio |
|---|---|---|
| Girar | Toca el lado izquierdo o el derecho | `DIAL`, como un volante. O `MENU` y `FUNCTION` |
| Frenar | Toca abajo, en el centro | `SPLIT` o `QUICK` |
| Acelerar | Lo hace solo | `A/B` o `M.SCOPE`, si quitas el gas automático |
| Freno de mano | | `V/M`. El coche cruza y gira más |
| Marchas | Automáticas | Las flechas de memoria, si las pones `A MANO` |
| Pausa | | `EXIT` |

En `AJUSTES`: volumen general, de la música y de los efectos, cada uno por su lado. También la canción, la dificultad, el color del coche y los mandos:

- **`Gas`:** `AUTOMÁTICO`, el coche acelera solo. `CON A/B`, aceleras tú.
- **`Marchas`:** `AUTOMÁTICAS` o `A MANO`.
- **`Volante con el DIAL`:** suave, normal o rápido.
- **`Sentido del DIAL`:** `NORMAL` o `AL REVÉS`.

Necesita `COCHES.BIN` en la carpeta `IC-7300`. Los ajustes y los récords van en `RACING.SET`.

## DOOM
El juego de id Software, de 1993. No transmite.

**LINCE no trae el juego.** Hace falta un archivo WAD, con los niveles, los dibujos y los sonidos. Cópialo en la carpeta `IC-7300\DOOM` de la SD.

| Archivo | Qué es |
|---|---|
| `DOOM1.WAD` | La versión de prueba. Es gratis y trae nueve niveles |
| `DOOM.WAD`, `DOOM2.WAD`, `TNT.WAD`, `PLUTONIA.WAD` | Los juegos completos, si los tienes |
| `FREEDOOM1.WAD`, `FREEDOOM2.WAD` | Niveles y dibujos libres |

Si hay más de uno, elige en la lista. La app recuerda el último.

**Controles de fábrica.** Las teclas se cambian en `TECLAS`.

| Para | En la pantalla | En la radio |
|---|---|---|
| Andar | Palanca, arriba y abajo | `P.AMP` y `NOTCH` |
| Girar | Palanca, a los lados | `DIAL`, o `NB` y `NR` |
| Paso de lado | | `MENU` y `FUNCTION` |
| Disparar | `FUEGO` | `SPLIT` o `M.SCOPE` |
| Abrir puertas | `USAR` | `A/B` o `QUICK` |
| Cambiar de arma | `ARMA`, o toca su número en la barra | `V/M`, `CLEAR` o `MULTI` |
| Mapa | Esquina de la derecha | `ΔTX` |
| Andar despacio | | `RIT`, apretada |
| Pausa | Esquina de la izquierda | `EXIT` |

- **La pantalla de la radio solo ve un dedo.** Lo más cómodo: el pulgar izquierdo en la palanca y el derecho en las teclas de la derecha del todo. Con la palanca, el arma dispara sola si tienes un monstruo delante. Se quita en `AJUSTES`.
- **Partida nueva:** elige episodio, nivel y dificultad. Al tocar la dificultad, empieza.
- **Mapa:** toca la mitad derecha para acercar y la izquierda para alejar. El juego no se para.
- **Guardar:** cuatro partidas por WAD, con foto, en `IC-7300\DOOM\SAVES`. Al salir se guarda sola; `SEGUIR` la abre.
- **Si mueres:** toca la pantalla y el nivel empieza de nuevo.
- **`AJUSTES`:** idioma, volumen, música, efectos, brillo, velocidad del dial y de la palanca, y trucos.
- **Velocidad:** en la radio emulada va a 35 cuadros por segundo, como el original. En la radio real está sin medir.
- Solo se ha probado con `DOOM1.WAD`. Un nivel muy grande puede no caber en la memoria: la app lo dice y vuelve a la lista.

Necesita `DOOM.BIN` en la carpeta `IC-7300`.

## EMULA

![La lista de juegos, un juego con los controles y los ajustes](img/emula.png)

Emulador de consolas: NES, Game Boy, Game Boy Color, Master System, Game Gear y Mega Drive. No transmite.

**LINCE no trae juegos.** Pon los tuyos: copia los archivos en la carpeta `IC-7300\ROMS` de la SD. Dentro puedes hacer carpetas.

| Consola | Archivos |
|---|---|
| NES | `.NES` |
| Game Boy y Color | `.GB`, `.GBC` |
| Master System y Game Gear | `.SMS`, `.GG` |
| Mega Drive | `.MD`, `.GEN`, `.BIN`, `.SMD`, hasta 4 MB |

**Controles de fábrica.** Se cambian en `AJUSTES`.

| Consola | Radio |
|---|---|
| B y A (NES y Game Boy) | `SPLIT` y `A/B` |
| A, B y C (Mega Drive), 1 y 2 (Master System) | `SPLIT`, `A/B` y `V/M` |
| X, Y y Z | `RIT`, `ΔTX` y `CLEAR` |
| START y SELECT | Las flechas de memoria: subir y bajar |
| Izquierda y derecha | `NB` y `NR`, o `MENU` y `FUNCTION` |
| Arriba y abajo | `P.AMP` y `NOTCH` |
| Pausa | `EXIT` |

`M.SCOPE` y `QUICK` también son los dos botones. `MULTI` y `TWIN PBT`, apretados, son START y SELECT.

- **La pantalla de la radio solo ve un dedo.** Lo más cómodo: el pulgar izquierdo en la cruceta de la pantalla y el derecho en las teclas de la derecha del todo. También puedes poner la cruceta en `SE QUEDA`.
- **Partidas:** cuatro sitios por juego, con foto. Al salir se guarda sola. Van en `IC-7300\ROMS\SAVES`.
- **Tamaño de la imagen:** en `AJUSTES`. `4:3` la enseña como en una tele. Las portátiles guardan su forma.
- **Velocidad:** deja `Saltar cuadros` en `AUTO`. Si la radio no da abasto, la app dibuja menos imágenes, y el sonido se estira en vez de cortarse. Mega Drive es la que más pide.
- **Medir la velocidad:** en `AJUSTES`, activa `Ver cuadros por segundo`. El primer número son las imágenes por segundo. El segundo, la velocidad del juego: 100 % es la buena.
- **No funcionan todos los juegos.** Faltan los que llevan circuitos especiales.

## EMULA NEO
**En pruebas.** Abre juegos de cartucho en archivos `.NEO`, con sonido. No transmite.

LINCE no trae juegos. Pon los tuyos en `IC-7300\ROMS`. **No hace falta la BIOS:** la app lleva la suya, hecha para LINCE.

- `START` empieza la partida. `SELECT` es la moneda.
- En las teclas de la derecha: `A/B`, `SPLIT`, `V/M` y `RIT` son A, B, C y D.
- Pausa, partidas guardadas y ajustes van como en EMULA.
- El juego se lee de la tarjeta mientras juegas. Usa una tarjeta rápida.
- **Velocidad:** los juegos grandes van algo lentos. Si quieres más, apaga el sonido en `AJUSTES`.
- Puede que algún juego no arranque.

## Teclado, ratón y mandos (LINCE-BUS)
La radio no tiene conector para un teclado USB. Hace falta un ESP32 con [LINCE Web](https://github.com/EA2OY/Lince-Web), conectado a `REMOTE` o al USB del ordenador. Funciona en la radio de EA2OY.

1. Abre ARCHIVOS.
2. Toca los tres puntos.
3. Toca `Puertos LINCE-BUS`.
4. Elige `REMOTE`, `USB` o los dos.

Sale apagado de fábrica. Déjalo apagado si no lo usas: por ese cable se puede escribir en la tarjeta.

- El ratón hace de dedo. La rueda hace de `MULTI`. `Esc` hace de `EXIT`.
- El teclado escribe donde haya un teclado en la pantalla. En CW, RTTY, PSK y Olivia, `F1` a `F12` escriben tus textos. **`Enter` transmite.**
- En LOGBOOK, escribe el contacto y pulsa `Enter`. Otro `Enter` lo apunta.
- En los juegos valen el teclado y dos mandos. En EMULA y EMULA NEO, `Mandos USB 1 y 2` los cambia entre sí.

El protocolo: [LINCE-BUS.md](LINCE-BUS.md).

**El espectro en los juegos.** Mientras juegas, se apagan el espectro, `NB`, `NR` y el notch automático. Al salir vuelven como estaban. Si se va la luz a mitad de un juego, pueden quedarse apagados: enciéndelos tú.

## LQ8, LQ4, LQ2 y LQ16
Modos de Luis Quesada, HB9IPH, parecidos a FT8. La app se maneja igual que la de FT8: mira [su apartado](#ft8-ft4-y-ft2).

- El botón de modo cambia LQ8 → LQ4 → LQ2 → LQ16. Los turnos son de 15, 7,5, 3,75 y 30 segundos.
- `LQ16` oye señales 3 dB más débiles que LQ8. Transmite 25 segundos seguidos: baja la potencia.
- Solo te entiende quien use el mismo modo. Con FT8 no se mezcla.
- Los contactos van al mismo `FT8LOG.ADI`, con su modo.
- Los mensajes para dos estaciones a la vez se leen, pero la app no los manda.
- `BANDA` pone las frecuencias de lq8.org. Son las de LQ8: los otros modos aún no tienen las suyas.

## FELD-HELL
![PANEL I, APRS, SELCAL, RELOJ, FELD-HELL y AUDIO LAB](img/nuevas_08b.png)

El texto se dibuja punto a punto y lo lees tú. Se entiende con mucho ruido. **Transmite.**

- Toca `FREC.` y elige una. Suena como un raspado seco y rápido.
- Toca la señal en el espectro de arriba. Cada línea sale dos veces: lee la que esté entera.
- Si sale inclinada, toca `-` o `+` hasta que quede recta.
- `TEXTOS` transmite. Va despacio: dos letras y media por segundo. Tocar la pantalla corta.

## APRS
Paquetes con el sitio y los mensajes de otras estaciones: a 300 baudios en HF y a 1200 en FM.

- `FRECUENC.` pone la radio. En HF hay pocos: deja la app un buen rato. En FM, abre el `SQL`.
- `OÍDAS`: indicativo, distancia, rumbo y texto. En verde, las que llegan sin repetidor.
- `MENSAJES`: se manda hasta 5 veces, y pone `ENTREGADO` cuando llega el acuse.
- **No transmite hasta que tocas `TX NO` y lo confirmas.** Al abrirla está siempre apagado.
- La baliza se enciende en `MENU`. Manda tu sitio cada 10 a 60 minutos.

Lo recibido queda en `LOG\APRS.TXT`.

## FONÍA
![LOGBOOK, DX MAP, FONÍA, AUDIO LAB y ESCÁNER](img/nuevas_08a.png)

- Guarda siempre el último minuto recibido. `-10 s` y `-30 s` lo repiten. Toca la onda para oír desde ese punto.
- `GUARDAR` hace un WAV en `CLIPS`.
- **Mensajes de voz:** copia tus WAV en la carpeta `VOZ`, o usa las memorias de la radio. Toca uno para **transmitirlo**. Toca la pantalla para parar.
- `REPETIR` lo manda una y otra vez, con una pausa de 3 a 15 segundos. Se para solo a las 100 veces.
- Usa `USB` o `LSB`, sin DATA. Si el ALC pone `ALTO`, baja `NIVEL`.

## LOGBOOK
Cuaderno para fonía, CW y activaciones. No transmite.

- Toca `ESCRIBIR`, pon el indicativo y toca `APUNTAR`. La frecuencia, el modo y la hora salen de la radio.
- Todo en una línea: `EA5TEST 59 57 ES-0123 Juan`. Primero el indicativo; el resto, en cualquier orden.
- Avisa si está repetido, y enseña el país y el rumbo.
- **Activaciones:** toca arriba a la izquierda y escribe `MI REFERENCIA`. La barra cuenta los que faltan: 10 en POTA, 4 en SOTA, 25 en WWBOTA y 44 en WWFF.
- `SACAR EL ARCHIVO ADIF` lo deja en `LOG`, con el nombre que pide POTA. Súbelo tú a la web.

## DX MAP
Mapa con la línea gris. No transmite.

- `BUSCAR`: escribe un indicativo, un prefijo o un locator. También puedes tocar el mapa.
- `ANTENA` te pone en el centro: la dirección en que ves un punto es el rumbo.
- Los puntos son tus últimos 600 contactos. `BANDAS` enseña solo una.

## ESCÁNER
Recorre las frecuencias y se queda donde haya señal. No transmite.

- Elige `RANGO` y toca `BUSCAR`. La primera pasada mide el ruido.
- `SALTAR` sigue. `EXCLUIR` no vuelve nunca a esa.
- `SOBRE RUIDO`: súbelo si se para sin motivo. `GRABA` guarda cada señal en `SCAN`.
- Tu lista va en `SCAN.TXT`, una por línea: `27185 AM CANAL 19`.
- Al cerrar, la radio vuelve a su frecuencia. Lo oído queda en `LOG\ESCANER.CSV`.

## SELCAL
Las llamadas con que los controladores avisan a cada avión en HF. Solo recibe.

- `FRECUENCIA`: elige zona y frecuencia. De día, 8 y 13 MHz; de noche, 3 y 5 MHz.
- Cada línea lleva el código, como `AB-CD`, y las veces. `AVISO` da dos pitidos.
- Pon nombres en `SELCAL.TXT`: `ABCD EC-ABC A330`. Todo queda en `LOG\SELCAL.CSV`.

## RELOJ
Compara el reloj de la radio con las emisoras de hora CHU y WWV. Y lo pone en hora por Internet, si tienes el ESP32. No transmite.

- Toca una frecuencia. De noche prueba las bajas; de día, las altas.
- `+0.42 s`: tu reloj adelanta. Con `-`, atrasa. Cuenta con unas centésimas de error.
- La `CONFIANZA` es mayor si dos emisoras dicen lo mismo.

**Poner la radio en hora:**
1. Toca `PONER EN HORA`.
2. Mira que la fecha y la hora en verde sean las tuyas. Si no, cambia las horas respecto a UTC. En España, +1 en invierno y +2 en verano.
3. Toca `PONER`. La app espera al cambio de minuto, 60 segundos como mucho.

Solo cambia el reloj cuando se lo pides. Funciona en la radio emulada; en una de verdad, sin probar.

## AUDIO LAB
- `AUDIO`: el espectro de lo que recibes. Toca un pito y luego `NOTCH AQUÍ` para quitarlo.
- `TONOS`: **transmite** uno o dos tonos, para ver si el equipo distorsiona. Con carga artificial.
- `ANTENAS`: mide una señal con la antena A y con la B. Repite varias veces.
- `SEÑAL`: dibuja la señal en el tiempo. Se puede guardar en un CSV.

## Internet, con un ESP32
Todo LINCE funciona sin Internet, menos DX CLUSTER, LINCE WEB, NAVEGADOR y la predicción de VOACAP. Con el ESP32, funciona en la radio de EA2OY.

1. Prepara un ESP32-S3 con [LINCE Web](https://github.com/EA2OY/Lince-Web). Allí están el programa y las conexiones.
2. Abre ARCHIVOS y toca los tres puntos.
3. Toca `Puertos LINCE-BUS` y elige dónde está el ESP32: `REMOTE`, `USB` o los dos.
4. Abre LINCE WEB, toca `WIFI` y elige tu red.

**Las claves.** La de tu WiFi la guarda el ESP32, no la radio. Las de HamQTH, QRZ y eQSL quedan en la tarjeta sin cifrar, en `LOGNET.SET`: no prestes esa tarjeta.

| App | Qué gana con Internet |
|---|---|
| FT8, LQ, JS8, WSPR y las demás | La hora exacta |
| LOGBOOK | Nombre y ciudad de cada indicativo (HamDB, HamQTH o QRZ). Sube a eQSL, y pregunta antes. Está en la página de activaciones, `INTERNET` |
| DX MAP | `Quién me oye`: las estaciones que te han descifrado, según PSK Reporter. Y el sol |
| APRS | `MENU`, `Ver también Internet`: en azul, las estaciones de APRS-IS. No manda nada |
| RELOJ | Pone la radio en hora. También el flujo solar, los índices A y K, y si la hora de Internet está puesta |
| VOACAP | Mapa día y noche con predicción real de propagación HF (80m a 10m y cuadro de 24 horas) hacia cualquier país, consultando `ohb.hamclock.app` (`fetchBandConditions.pl`) |

Los datos de HamQTH, QRZ y eQSL no se han probado con cuentas de verdad.

## DX CLUSTER
![DX CLUSTER, NAVEGADOR y LINCE WEB](img/nuevas_09.png)

Spots de varias fuentes en una lista. Hace falta el ESP32.

- Toca arriba las fuentes que quieras. Se suman: dos clusters a la vez y todas las webs.
- **Toca un spot y la radio va a su frecuencia y a su modo.** Luego el dial es tuyo.
- Mantén el dedo en un spot para ver más.
- El indicativo en verde no está en tu log. En blanco, lo tienes en otra banda. En gris, ya lo tienes en esa.
- `FILTROS`: bandas, modos, continentes, solo activaciones, o solo lo que no tienes.
- `SPOT` manda uno. Te lo enseña antes y te pregunta. Los clusters ven tu indicativo.

## NAVEGADOR
Páginas web en la pantalla de la radio. Hace falta el ESP32.

- Toca un favorito, o escribe arriba. Con palabras, busca en FrogFind. Con una dirección, la abre.
- Arrastra para moverte. `MULTI` también sube y baja. Al bajar, la barra se esconde.
- `A-` y `A+` cambian la letra. Toca dos veces para ampliar. Si en el segundo toque no sueltas y mueves el dedo, el tamaño cambia poco a poco.
- Mantén el dedo en un enlace para ver su dirección o guardarlo. El cuadrito es una foto: tócalo para verla.
- `EXIT` vuelve a la página anterior.
- Los favoritos están en `WEBFAV.TXT`, uno por línea: `Nombre|dirección`.

**Lo que no hace.** No tiene JavaScript, ni vídeo, ni sesiones con clave. Muchas páginas de hoy lo necesitan y saldrán a medias o vacías. El ESP32 da los primeros 64 KB. Si una página se corta, toca `VERLA SIMPLIFICADA`: pasa por FrogFind, que ve la dirección que pides. No escribas claves ni datos privados.

## LINCE WEB
Maneja el ESP32 desde la radio.

- `ESTADO`: su dirección, la señal y un código QR. Enfócalo con el móvil y se abre su página. Tócalo para ver el de su propia WiFi.
- `WIFI`: busca redes. Toca la tuya y escribe la clave. En verde, las guardadas: toca una para borrarla.
- `AJUSTES`: la clave de su WiFi, la de su página, el teclado, el ratón y la hora de Internet. **Cambia las claves de fábrica.**
- `REMOTO`: las puertas para manejar la radio desde un ordenador (Hamlib, CI-V e Icom LAN). Dice si desde fuera se puede transmitir. No abras esas puertas a Internet en tu router.
- `¿HAY VERSIÓN NUEVA?` mira en GitHub. No instala nada.

## VOACAP
Mapa del mundo con día y noche y predicción real de propagación HF por país (de 80m a 10m). No transmite.

- Toca un país en el mapa, o pulsa `BUSCAR` (tecla `MULTI`) para escribir un indicativo, prefijo o locator.
- Toca `ESTACIÓN`, o la pastilla de arriba, para elegir tu grilla, potencia (5 a 1000 W), antena (Dipolo, Vertical, Yagi, L invertida, V inclinada o Isotrópica), modo (SSB, CW, FT8, FT4, RTTY, WSPR o AM) y camino corto o largo. Se guarda en `VOACAP.SET`.
- Toca `24 HORAS` (tecla `M.SCOPE`) o cualquier tarjeta de banda para ver las 9 bandas en las 24 horas UTC del día. Toca una columna para ver sus porcentajes exactos.
- Hace falta el ESP32 con LINCE Web conectado a Internet. Consulta el servicio público `fetchBandConditions.pl` de [Open HamClock Backend](https://github.com/openhamclock/voacap-service) (`ohb.hamclock.app`); idea inspirada en [OpenHamClock](https://github.com/accius/openhamclock). Sin Internet, el mapa día y noche sigue funcionando.
