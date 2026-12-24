# Manual de las apps

Mantén `QUICK` y toca la app; repítelo para cerrarla. Las apps usan la parte baja de la pantalla y se apartan si la radio dibuja
ahí: quita el espectro y cierra los menús. Los archivos van a la carpeta `IC-7300` de la SD.

![Lista de apps](img/lista.png)

## Transmitir
FT8, Olivia, SSTV y WSPR transmiten igual: la radio emite una **memoria de voz** y la app cambia su sonido por el suyo.
Mandan las comprobaciones de la radio, y ninguna app cambia la frecuencia, la potencia ni los límites.

- **Radio:** USB, `COMP` apagado, `TBW` ancho y poco ALC.
- **Potencia:** Olivia, SSTV y WSPR transmiten sin pausas. No pases de la mitad de la potencia y vigila la temperatura.
- **`PREPARA SD`:** antes de emitir, la app escribe en la SD un archivo de silencio tan largo como la transmisión. En una
  tarjeta lenta puede tardar.
- **Tus grabaciones:** Olivia, SSTV y WSPR usan una memoria de voz vacía. Si las ocho están ocupadas, apartan la T8 y la devuelven al
  cerrar la app. FT8 usa siempre la T8. Si se va la luz, la devuelve la primera app que transmita.
- **Parar:** el mismo botón que empezó, que se pone naranja.
- **Indicativo y locator:** vienen vacíos. La app te pide tu indicativo con un teclado antes de transmitir, y sin él no transmite. El que
  pongas en FT8 vale para todas.

| Aviso | Significa |
|---|---|
| `TX NO PERMITIDA` | La radio no deja transmitir ahí o tiene la transmisión bloqueada |
| `RADIO OCUPADA` | Ya está haciendo otra cosa: un menú, otra memoria de voz |
| `TX CORTADA` | Se cortó desde la radio |
| `SD: NO PUEDO TX` | No se pudo preparar la memoria de voz: SD ausente, llena o protegida |

## FT8, FT4 y FT2

![FT8 con cinco estaciones](img/ft8.png)

- El botón de modo cambia FT8 → FT4 → FT2. Tocar dos veces un CQ lo contesta, `CQ` llama y `STOP TX` corta.
- En `SET`: indicativo y locator (vienen vacíos) y diferencia con UTC (viene 1; en verano, 2).
- Archivos: `FT8LOG.ADI` (log), `FT8FREQ.TXT` (frecuencias, editable) y `FT8.SET` (ajustes).
- FT2 es el de Decodium (IU8LMC), comprobado con su código. No se ha comprobado con otras variantes.

![FT8 transmitiendo](img/ft8_tx.png)

### La hora
Pon la radio en hora lo mejor que puedas. A partir de ahí la app afina escuchando (`TIME SYNC` en `SET`, encendido de fábrica):

- Mide el retraso de cada estación, **una vez por indicativo**, y usa el valor central.
- Hacen falta tres estaciones de acuerdo que sean al menos el 60 % de las oídas. Una estación con el reloj mal no te mueve.
- Un cambio de más de 0,3 s tiene que repetirse en dos turnos, y no se hace nunca con un contacto en marcha. Entonces se
  aplica de una vez. Los pequeños se aplican poco a poco, como mucho 0,1 s por turno.
- En la cabecera, `DT` es el retraso medio de lo que oyes y `ADJ+1.3` lo que la app ha corregido. Si tu reloj va
  varios segundos mal no oirás a nadie, o saldrá `SET CLOCK`: pon la radio en hora a mano.
- **FT2 se corrige solo a medias.** Si tu reloj va atrasado, lo arregla (hasta 1,5 s). Si va adelantado más de medio segundo, las
  señales se salen del turno y no oirás a nadie. Por eso, empieza siempre un minuto en FT8 o FT4: la corrección se conserva.
- Nunca toca el reloj de la radio. Con `TIME SYNC` apagado, manda el reloj.

## CW y Olivia

![Teclado para transmitir](img/olivia_tx.png)

El botón de la izquierda cambia entre CW, los modos Olivia y Contestia.
- **CW, solo recepción:** seis receptores entre 200 y 3000 Hz. Cada fila es una estación: tono, velocidad y texto (gris si
  ha callado). De 6 a 45 ppm. Se guarda en `CW.TXT`.
- **Olivia y Contestia, recibir:** sintoniza cerca de 1500 Hz de audio y se engancha solo. Se guarda en `OLIVIA.TXT`.
- **Transmitir:** `TX` abre el teclado. `CQ`, `DE`, `RST` y `73` escriben frases hechas con tu indicativo. `ENVIAR` transmite, hasta
  240 letras. Sale en el tono de la última estación oída o, si no hay ninguna, en 1500 Hz. Lo enviado queda en pantalla y en
  `OLIVIA.TXT`.

## SSTV y fax

![Transmitir una foto](img/sstv_tx.png)

En USB. El botón de la izquierda elige SSTV o FAX 120, 90 o 60. `VER` pasa a pantalla completa y EXIT vuelve.
- **Recibir SSTV:** Robot 36/72, Martin M1/M2, Scottie S1/S2/DX, PD 50/90/120/160/180/240/290 y SC2-180. `AUTO` detecta el modo;
  tocándolo se fuerza uno, para una imagen ya empezada. Guarda `SSTV_fecha.BMP`.
- **Transmitir SSTV:** `VER` y luego `TRANSMITIR`. El primer botón elige la imagen, el segundo el modo, y `EMITIR` empieza.
  Mientras esa página está abierta no se recibe.
  - La imagen es la última recibida o una foto tuya (al elegir foto, la recibida deja su sitio; su BMP sigue en la SD): `SSTVTX1.BMP` a `SSTVTX9.BMP`, en la carpeta `IC-7300`. En Paint: `Guardar
    como > Imagen BMP > 24 bits`. Vale cualquier tamaño normal (hasta unos 5000 puntos de ancho); se recorta por el centro.
  - Escribe tu indicativo en la foto. Para quitarlo: crea `IMAGEN.SET` en la carpeta `IC-7300` (o edítalo) con la línea `rotulo=false`.
  - Duración: de 37 s (Robot 36) a casi 5 minutos (PD 290).
- **Fax, solo recepción:** dial 1,9 kHz por debajo de la frecuencia publicada. Empieza y para solo. `EMPEZAR` lo hace a mano;
  entonces, toca en pantalla completa el borde del mapa para centrarlo. `AMPLIAR` y arrastrar para ver detalle. Guarda
  `FAX_fecha.BMP`.

## WSPR y calibración

![Estaciones WSPR oídas](img/wspr.png)

- **Recibir WSPR:** USB, en la frecuencia de WSPR (por ejemplo, 14095,6 kHz) y con la radio en hora. Descifra cada dos minutos y
  guarda en `WSPR.TXT`. No sube los datos a WSPRnet.
- **Transmitir WSPR:** `TX`, revisa los datos y pulsa `ACTIVAR`. Empieza en el siguiente minuto par y dura 111 s.
  - `ANUNCIA` es la potencia que dice el mensaje. **No cambia la de la radio:** pon en la radio esa misma, 5 W o menos es lo normal.
  - Después emite en parte de los turnos, al azar (20 % de fábrica, hasta 50 %) y nunca dos seguidos. Los demás los escucha.
  - Hay que activarla cada vez que se abre la app. No admite indicativos con barra (`EA2OY/P`): sale `NO CABE`.
  - WSPR no corrige la hora: el reloj debe ir bien, con un segundo de margen.
- **CALIBRAR:** USB, 1 kHz por debajo de una emisora patrón (RWM 4996, 9996, 14996; WWV y BPM 5000, 10000, 15000). Dice cuántos
  hercios marca la radio de más o de menos. No corrige nada: se hace en el menú de la radio.

## NAVTEX

![Aviso NAVTEX](img/navtex.png)

USB, dial 1,7 kHz por debajo: **516,3 kHz** para 518 kHz y **488,3 kHz** para 490 kHz. Los mensajes completos se guardan en
`NAVTEX.TXT`.
