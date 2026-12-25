# Manual de las apps

*[This guide in English](USAGE.en.md)*

Mantén `QUICK` y toca la app; repítelo para cerrarla, o usa `CERRAR APP` en su menú. Las apps usan la parte baja de la pantalla y se
apartan si la radio dibuja ahí: quita el espectro y cierra los menús. Los archivos van a la carpeta `IC-7300` de la SD.

Con seis apps la lista tiene dos páginas: JS8 y WSPR están en la segunda.

![Lista de apps](img/lista.png)

## La primera vez
La primera app que abras pregunta el idioma: `CASTELLANO` o `ENGLISH`. El indicativo te lo pide cuando vayas a transmitir. Si tienes
puesto `MY CALL` en la radio, sale ya escrito y solo tienes que pulsar `OK`. Idioma, indicativo y locator valen para todas las apps y
se guardan en `LINCE.SET`.

## El menú, igual en todas
`MENU` está abajo a la derecha. En FT8, toca antes la lista para abrir la pantalla entera.

![Menú](img/menu.png)

| Botón | Para qué |
|---|---|
| `BANDA` | Lleva la radio a la frecuencia y al modo del modo digital elegido. **La frecuencia solo cambia si tocas una banda** |
| `INDICATIVO`, `LOCATOR` | Ver y cambiar tus datos |
| `IDIOMA` | Castellano o inglés |
| `AYUDA` | Lo básico de esa app en una pantalla |
| `CERRAR APP` | La cierra |

Las frecuencias son las habituales. Comprueba que puedes usarlas y que están libres antes de transmitir.

El botón de abajo a la izquierda es el modo (en SSTV está junto a `VER`; NAVTEX no tiene). EXIT vuelve atrás.

## Transmitir
FT8, JS8, RTTY, PSK, Olivia, SSTV y WSPR transmiten igual: la radio emite una **memoria de voz** y la app cambia su sonido por el suyo.
Mandan las comprobaciones de la radio, y ninguna app cambia la potencia ni los límites.
CW es distinto: lo manipula la propia radio.

- **Radio:** USB, `COMP` apagado, `TBW` ancho y poco ALC.
- **Potencia:** JS8, RTTY, PSK, Olivia, SSTV y WSPR transmiten sin pausas. No pases de la mitad de la potencia y vigila la temperatura.
- **`PREPARA SD`:** antes de emitir, la app escribe en la SD un archivo de silencio tan largo como la transmisión. En una
  tarjeta lenta puede tardar.
- **Tus grabaciones:** JS8, RTTY, PSK, Olivia, SSTV y WSPR usan una memoria de voz vacía. Si las ocho están ocupadas, apartan la T8 y la devuelven al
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

![FT8 con cinco estaciones](img/ft8.png)

- Toca la lista para abrir la pantalla entera; `VOLVER` la cierra y se sigue recibiendo.
- El botón de modo cambia FT8 → FT4 → FT2. Tocar dos veces un CQ lo contesta, `CQ` llama y `PARAR TX` corta.
- En `MENU > AJUSTES`: diferencia con UTC (viene 1; en verano, 2), tono, reintentos y ajuste de la hora. `GUARDAR` los aplica.
- Archivos: `FT8LOG.ADI` (log), `FT8FREQ.TXT` (frecuencias, editable) y `FT8.SET` (ajustes).
- FT2 es el de Decodium (IU8LMC), comprobado con su código. No se ha comprobado con otras variantes.

![FT8 transmitiendo](img/ft8_tx.png)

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
- Nunca toca el reloj de la radio. Con `AJUSTAR HORA` apagado, manda el reloj.

## JS8

![Mensajes JS8](img/js8.png)

Mensajes escritos a mano que llegan con señales tan débiles como las de FT8. Se entiende con [JS8Call](http://js8call.com/), el programa de ordenador.

- **Antes de nada:** radio en USB y en hora, con un par de segundos de margen. Los turnos se afinan solos con [las mismas reglas que FT8](#la-hora). Elige la banda en `MENU`.
- **Leer:** cada mensaje sale con su señal en dB. En gris, los que aún están llegando; en amarillo, los que son para ti; en azul, los tuyos.
- **Contestar:** toca el mensaje. Se abre el teclado con el indicativo de esa estación ya escrito. Escribe y pulsa `ENVIAR`.
- **Botones del teclado:** `CQ` llama a cualquiera, `HB` avisa de que estás ahí, `SNR` le dice a la otra estación cómo te llega y `73` se despide.
- **Un mensaje largo ocupa varios turnos.** `TX 2 DE 5` dice por cuál va. `PARA` corta.
- **La app elige un hueco libre** para llamar y nunca transmite por su cuenta: no contesta sola a balizas ni a preguntas, como sí hace JS8Call.
- Todo se guarda en `JS8.TXT`.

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

## CW, RTTY, PSK y Olivia

![Teclado para transmitir](img/olivia_tx.png)

El botón de la izquierda abre la lista de modos. La app recuerda el último.

| Modo | Radio | Recibe | Archivo |
|---|---|---|---|
| CW | CW para transmitir; CW o USB para recibir | Seis receptores entre 200 y 3000 Hz, de 6 a 45 ppm. Cada fila, una estación: tono, velocidad y texto (gris si ha callado) | `CW.TXT` |
| RTTY 45 | USB | 45,45 baudios y 170 Hz. Reconoce solo si la señal está invertida | `RTTY.TXT` |
| PSK31, PSK63 | USB | BPSK | `PSK.TXT` |
| Olivia, Contestia | USB | Nueve combinaciones de tonos y ancho | `OLIVIA.TXT` |

- **Sintonizar:** en RTTY, PSK y Olivia se engancha solo a la señal que encuentra. En RTTY y PSK, toca el tono (`Hz`) para buscar otra estación.
- **Transmitir:** `TX` abre el teclado. `CQ`, `DE`, `RST` y `73` escriben frases hechas con tu indicativo. `ENVIAR` transmite, hasta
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
  - Escribe tu indicativo en la foto. Para quitarlo: crea `IMAGEN.SET` en la carpeta `IC-7300` (o edítalo) con la línea `rotulo=false`.
  - Duración: de 37 s (Robot 36) a casi 5 minutos (PD 290).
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
- **CALIBRAR** (botón de la izquierda): elige en `BANDA` una emisora patrón, RWM o WWV, o pon USB 1 kHz por debajo de otra. Dice cuántos
  hercios marca la radio de más o de menos. No corrige nada: se hace en el menú de la radio.

## NAVTEX

![Aviso NAVTEX](img/navtex.png)

Elige 518, 490 o 4209,5 kHz en `MENU > BANDA`. A mano: USB y el dial 1,7 kHz por debajo, **516,3 kHz** para 518 y **488,3 kHz** para 490. Los mensajes completos se guardan en
`NAVTEX.TXT`.
