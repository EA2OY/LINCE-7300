# LINCE-BUS: teclado, ratón, mandos y tarjeta por CI-V

Para quien haga el aparato de fuera (un ESP32, un ordenador...). El código es `sdk/src/bus.c` (`parches/sdk-bus.patch`). Una muestra que funciona: `herramientas/lincebus_pc.py`.

**Funciona en la radio de EA2OY.** El aparato: un ESP32 con [LINCE Web](https://github.com/EA2OY/Lince-Web).

## Lo primero
- Sale apagado de fábrica. Se enciende en ARCHIVOS, menú de tres puntos, `Puertos LINCE-BUS`: `REMOTE`, `USB` o los dos. Se guarda en `IC-7300\MODS\BUS.TXT` (0 apagado, 1, 2 o 3).
- Va por la orden CI-V `7F`, que la radio no usa. Las demás órdenes siguen igual.
- Solo lo ven las apps de LINCE. No pulsa botones de la radio ni toca su menú.
- **Quien esté en ese cable puede leer la tarjeta y escribir en ella,** y mover una app que transmite. Enciéndelo solo si lo usas.
- El reloj de la radio solo cambia en RELOJ, cuando lo pides.
- En `BUS.TXT`, detrás del número, una `n` quita la hora de Internet.

## La trama
`FE FE 94 E8 7F` cuerpo `FD`. La respuesta: `FE FE E8 94 7F` cuerpo `FD`. `94` es la dirección que tenga puesta la radio. El aparato tiene que ser `E8`.

El cuerpo: orden, número (`seq`), largo, datos y CRC-8 (polinomio 07, empieza en 0). El CRC cubre todo lo anterior del cuerpo.

- **Escape:** cada octeto de `FB` a `FF` se manda como `FB` y el valor menos `FB` (de 0 a 4). El `FC` suelto hace que la radio tire la trama.
- **Largo:** la radio guarda 100 octetos por trama. Con el escape ya hecho, el cuerpo no puede pasar de 94.
- Una trama con el CRC mal recibe el `FA` normal de la radio.
- Los números van con el octeto bajo delante.

El primer octeto de la respuesta es el estado, menos en `PING` y `DIAG`: 0 bien, 1 no está, 2 error, 3 dato malo, 4 no hay más, `80` espera. Con `80`, repite la misma trama con el mismo `seq` hasta tener el resultado.

## Órdenes
| Orden | Datos | Respuesta |
|---|---|---|
| `01` PING | — | versión del bus (2), versión de LINCE (2), app abierta, lo que sabe hacer (2), cuántas apps, pantalla abierta |
| `02` APP | `0` n: nombre. `1` n: abrir. `2`: `EXIT` | estado; en `0`, n y el nombre |
| `10` tecla | código (2), modificadores, 1 aprieta o 0 suelta | estado |
| `11` ratón | x (2), y (2), botones, rueda | estado |
| `12` mando | jugador 0 o 1, botones (2), ejes (4, de -127 a 127) | estado |
| `13` dial | pasos (2), 0, y 0 para el dial o 1 para `MULTI` | estado |
| `20` lista | cuántos saltar (2), carpeta | estado, 1 si es carpeta, tamaño (4), fecha (4), nombre |
| `21` leer | desde (4), cuántos (hasta 39), archivo | estado, desde (4), datos |
| `22` escribir | `0` archivo: empezar. `1` desde (4) datos. `2`: terminar. `3`: dejarlo | estado, cuánto lleva (4) |
| `23` archivo | `0` archivo: tamaño y CRC-32. `1` archivo: borrar | estado, tamaño (4), CRC (4) |
| `30` leído | número de línea (4) | estado, número (4), texto |
| `31` escribir texto | texto, hasta 63 | estado |
| `32` sitio | hora UTC en ms desde 1970 (8, o todo ceros), 2 octetos sin uso y locator (6) | estado |
| `40` DIAG | — | tramas buenas (4), respuestas (4), malas (2), teclas perdidas (2), líneas (4) |

- **Vigilante:** si pasan 1,5 s sin entradas ni `PING`, se sueltan las teclas, el ratón y los mandos. Con algo apretado, repite la trama o manda `PING`.
- **Teclas:** el carácter, o `101` Enter, `102` Esc, `103` borrar, `104` Tab, `105` Supr, `106` a `109` arriba, abajo, izquierda y derecha, `10A` Inicio, `10B` Fin, y desde `111` F1 a F12.
- **Botones del mando:** 1 arriba, 2 abajo, 4 izquierda, 8 derecha, `10` A, `20` B, `40` C, `80` D, `100` X, `200` Y, `400` L, `800` R, `1000` START, `2000` SELECT, `4000` MENU, `8000` turbo. START y SELECT un segundo: la lista de apps.
- **Tarjeta:** solo dentro de `IC-7300`. No se puede cambiar ni borrar `MODS`, los ajustes, el firmware, ni los `.DAT`, `.ICM` e `.ICF`. Lo escrito va a un archivo aparte, y ocupa su sitio al terminar. Si se corta, se borra a los 10 s.
- **Leído:** las líneas salen en trozos de 39 letras. Un trozo que sigue al anterior empieza por `+`. Se guardan las ocho últimas.
- **Sitio:** el locator vale hasta apagar. La hora corrige la de las apps, si no se ha quitado en LINCE WEB. El reloj de la radio no se toca.

## Cuando pregunta la radio (0.9)
Hasta la 0.8 la radio solo contestaba. Ahora también pregunta, con órdenes de `50` a `6F`: la hora, páginas web, conexiones TCP y los ajustes del ESP32. La trama es la misma, con las direcciones al revés: `FE FE E8 94 7F` cuerpo `FD`. El contrato completo está en [LINCE Web](https://github.com/EA2OY/Lince-Web).

- Una pregunta cada vez. Si no hay respuesta, la radio la repite con el mismo `seq`.
- Solo pregunta si el aparato ha hablado en los últimos 5 segundos.
- En las apps: `ic_red_ask`, `ic_red_got`, `ic_red_state` e `ic_red_clock` (`parches/sdk-red.patch`), y encima `mods/comun/red.inc`.
- Un ESP32 de mentira para el emulador: `herramientas/esp32_falso.py`.

## Dónde se nota
- **Todas las apps:** el ratón hace de dedo, la rueda de `MULTI` y `Esc` de `EXIT`.
- **Donde se escribe:** el teclado escribe en el de la app. En CW, RTTY, PSK y Olivia, `F1` a `F12` escriben los textos guardados y `Enter` transmite.
- **LOGBOOK:** escribe la línea y pulsa `Enter`. Otro `Enter` apunta el contacto.
- **JUEGOS, CARRERAS, DOOM, EMULA y EMULA NEO:** teclado y dos mandos.
