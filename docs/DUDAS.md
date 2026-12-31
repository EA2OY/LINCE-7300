# Dudas frecuentes

## Sobre LINCE
**¿Es un firmware nuevo?** No del todo. Es el firmware 1.43 de Icom con un cargador de apps añadido, y once apps en la tarjeta. La
radio sigue haciendo todo lo de siempre.

**¿Tiene que ver con FÉNIX?** Es del mismo autor. [FÉNIX](https://github.com/EA2OY/mchf-firmware-ea2oy) es un firmware completo para la
mcHF; LINCE son apps para la IC-7300 y aprovecha parte de sus decodificadores.

**¿Puede ANTENA estropear la radio?** Está hecha para que no: 10 W, tonos de menos de un segundo y descanso entre ellos, y para sola si algo no va bien. Pero transmite. Haz la primera medida con carga artificial. El manual explica los pasos.

**¿ANTENA sustituye a un NanoVNA?** No. Mide la ROE, y con ella saca el mínimo, el ancho y cuánto alargar o acortar. La fase no la sabe.

**¿Los juegos o el morse pueden hacer que la radio transmita?** No. Esas dos apps no tienen permiso para transmitir. El sonido sale por el altavoz como cuando
escuchas una grabación. Con el VOX puesto se quedan calladas, para que el micrófono no recoja el altavoz: si no suenan, quita el VOX.

**¿Está DOOM?** Todavía no: el original no cabe en el sitio que tiene una app. Hay un laberinto en 3D que se maneja con el dial.

## Antes de instalar
**¿Sirve para la IC-7300 MK2?** No. Es otra radio por dentro. No lo intentes.

**¿Puedo estropear la radio?** El riesgo existe, como en cualquier actualización, y de momento solo se ha instalado en una radio real, donde las apps funcionan. Lo
que lo reduce: solo se escribe la mitad de memoria que no se usa, la oficial queda dentro y la radio puede volver a ella. Para eso conviene
[grabar desde la oficial](INSTALACION.md#poner-una-versión-nueva).

**¿Pierdo la garantía?** Es un firmware no oficial: cuenta con que Icom no se haga cargo.

**¿Puedo hacer una copia completa del firmware de la radio?** Desde el menú, no. Abriendo la radio y con un programador, en principio sí: mira la
pregunta siguiente. Hecha antes de grabar, es la mejor red de seguridad.

**¿Y si no arranca?** Prueba primero el [gesto de `POWER`](INSTALACION.md#volver-al-firmware-oficial). Ese gesto lo atiende el firmware modificado: si se cuelga nada
más encender, puede no funcionar. Entonces queda el servicio técnico o regrabar la memoria a mano. **No he encontrado a nadie que cuente haberlo hecho en una IC-7300**,
así que esto es orientación, no una receta probada:
- La memoria principal es un chip corriente: una flash SPI de 8 MB y 3,3 V, `IC391` (EN25Q64 según la lista de piezas; tu placa puede llevar un equivalente).
- Se lee y se graba con un programador tipo CH341A **a 3,3 V** (algunos baratos dan 5 V), con una pinza SOIC-8 o desoldando el chip. La placa tiene
  también un conector JTAG, `J491`.
- Copia: dos lecturas idénticas, guardadas fuera de la radio. Sin copia, el contenido se puede reconstruir desde el `.dat` oficial; así arranca en el
  emulador, pero no está probado en un chip real.
- Los ajustes van en otra memoria. No la toques: por su uso, ahí estaría también la calibración.
- Abrir la radio puede afectar a la garantía. Si no te manejas soldando, busca a quien sepa.

Más detalle, en inglés, en el proyecto de VK3TR: [recuperación](https://github.com/VK3TR/HB-7300/blob/HEAD/docs/recovery.md) y [copia de la memoria](https://github.com/VK3TR/HB-7300/blob/HEAD/docs/flash-backup-restore.md).

**¿Se toca el programa de arranque de Icom?** Es la única parte sin copia doble. En el emulador, instalar LINCE desde la 1.43 oficial no escribe nada en él.
Pasar de una versión anterior a la 1.43 oficial no lo he probado: podría reescribirlo, así que hazlo con alimentación estable.

**¿Por qué no hay un `mod.dat` para descargar?** Porque lleva dentro el firmware de Icom, que no se puede repartir. Cada uno descarga el
suyo de Icom y compila con [un solo comando](INSTALACION.md#compilar-en-el-pc).

**¿Y si Icom deja de ofrecer la 1.43?** LINCE la necesita, así que [guarda tu copia](INSTALACION.md#1-descargar-el-firmware-de-icom). En
diciembre de 2026, Icom aún ofrece todas las versiones desde la 1.12. Si una futura exigiera firmwares firmados, lo prudente sería no
instalarla: quizá ya no se pudiera volver atrás.

**¿Y si Icom saca una versión posterior a la 1.43?** Las apps no valdrían para ella: las direcciones internas cambian.

## Con las apps
**¿Las apps están en la radio o en la tarjeta?** En la tarjeta. Sin la SD, la radio funciona como siempre, sin apps.

**¿Cómo cambio el idioma?** `MENU > IDIOMA / LANGUAGE`. Vale para todas las apps.

**¿Me cambian la frecuencia?** Solo si tocas una banda en `MENU > BANDA`.

**¿Puedo usar dos a la vez?** No. Al abrir una se cierra la otra.

**No veo la app aunque esté abierta.** Quita el espectro y cierra los menús: se aparta si la radio dibuja en su sitio.

**No descifra nada.** Comprueba USB, la frecuencia y la hora. En FT2, prueba antes un minuto en FT8. FT8, FT4, FT2 y WSPR no funcionan con la radio fuera de hora.

**¿Qué pasa con mis memorias y ajustes?** Se quedan. Aun así, guárdalos antes en la SD.

## La hora
**¿Puede una estación con el reloj mal desajustarme?** No. Hacen falta tres estaciones de acuerdo y la mayoría de las que se oyen.
[Detalles](USO.md#la-hora).

**¿Y si casi todas las que oigo van mal?** Entonces la app iría con ellas, que es lo que permite trabajarlas. Lo verás en la cabecera
(`ADJ`). Si no te convence, apaga `AJUSTAR HORA` en `MENU > AJUSTES`.

**¿Cambia el reloj de la radio?** No, solo cuándo empieza cada turno en la app. Al cerrarla se pierde.

**¿Vale para WSPR?** No. WSPR usa el reloj de la radio tal cual.

## Transmitir
**¿Cambia los límites de mi radio?** No, ni los amplía ni los recorta. Si tu radio está abierta de bandas, las apps transmiten donde ella
transmita. Lo que esté permitido en cada frecuencia es cosa de quien opera.

**¿Por qué `PREPARA SD` tarda?** La app escribe un archivo de silencio tan largo como la transmisión: unos 2 MB en WSPR y hasta
5 MB en el SSTV más largo. No conviene usar una tarjeta lenta.

**¿Borra mis grabaciones de voz?** No. Si las ocho memorias están ocupadas aparta la T8 y la devuelve al cerrar. Si se va la luz, lo
hace la primera app que transmita. No borres `FT8VTX.INF` ni `FT8VTX.BAK` de la SD: `FT8VTX.BAK` es tu grabación.

**¿Qué pasa si la app se cuelga transmitiendo?** El cargador corta al llegar al tiempo previsto, 5 minutos como mucho. Hay dos topes
ampliados a propósito, porque WSPR dura 111 s y SSTV hasta 290 s: el del cargador de JJ1BBY (30 s) y el de las memorias de voz de la
radio (90 s).

**¿Cuánta potencia?** RTTY, PSK, Olivia, SSTV y WSPR no hacen pausas: como mucho la mitad de la máxima, y mira la temperatura. En WSPR bastan
5 W o menos.

**No transmite CW.** Pon la radio en CW y activa `BK-IN`. La velocidad es la de `KEY SPEED`.

**En RTTY no sale nada.** La radio tiene que estar en `USB`, no en `RTTY`. Elige la banda en `MENU` y queda puesto.

**¿Por qué JS8 no contesta solo, como JS8Call?** Puede, desde la 0.4: enciende `AUTO` en `MENU > OIDAS Y BUZON`. Está apagado cada vez que abres la app, a propósito:
la radio solo transmite cuando tú lo mandas.

**JS8 dice `FALTA JS8.BIN`.** Copia ese archivo a la carpeta `IC-7300` de la SD, al lado de `mod.dat`. Es el diccionario.

**¿WSPR me sirve para saber dónde me oyen?** Sí: transmite unas cuantas veces y mira tu indicativo en wsprnet.org desde otro
aparato. Lo que oyes tú no se sube.

## Lo que no hay
**FreeDV:** no se puede hoy. El cargador no permite poner otro audio en el altavoz, y su modo
actual pide un ordenador moderno.

## Apps de la 0.7
**¿Cómo pongo las apps en español?** Empiezan en inglés. Toca `IDIOMA / LANGUAGE` en el menú o en los ajustes de cualquier app. Se queda guardado para todas.

**Un juego de EMULA va lento.** Deja `Saltar cuadros` en `AUTO` y pon `Tamaño de la imagen` en `NORMAL`. Mega Drive es la consola que más pide.

**¿Dónde pongo los juegos de EMULA?** En la carpeta `IC-7300\ROMS` de la SD. LINCE no trae juegos ni dice dónde bajarlos: usa los tuyos.

**¿Por qué DOOM no trae el juego?** Los niveles, los dibujos y los sonidos tienen dueño. El archivo WAD lo pones tú, en la carpeta `IC-7300\DOOM` de la SD. El de la versión de prueba (`DOOM1.WAD`) es gratis, y los de Freedoom son libres.

**¿Por qué no puedo pulsar dos botones a la vez en la pantalla?** La pantalla de la radio solo ve un dedo. Usa las teclas de la radio para los botones y la pantalla para la cruceta, o al revés.

**WXFAX no empieza ningún mapa.** Mira en `HORARIOS` si la emisora manda algo a esa hora UTC y prueba otra frecuencia. De día suelen ir mejor las altas y de noche las bajas.

**He borrado un archivo con ARCHIVOS. ¿Se puede recuperar?** En la radio, no. Copia la tarjeta al ordenador de vez en cuando.

## Apps de la 0.8
**¿Están probadas en una radio?** La 0.8 funciona en la IC-7300 de EA2OY. Falta probar los modos nuevos con otras estaciones y medir la transmisión.

**¿Pongo la radio en `USB` o en `USB-D`?** En `USB`, sin DATA. Las apps transmiten con la memoria de voz de la radio, y con DATA no sale ese audio.

**¿EMULA NEO necesita la BIOS?** No. La app lleva la suya, escrita para LINCE. Solo tienes que poner tus juegos.

**Un juego de EMULA NEO no arranca.** Puede pasar: la app está en pruebas. Mira que el archivo sea `.NEO`. Si sigue igual, dinos qué juego es. No nos mandes el juego.

**¿Puedo conectar un teclado o un mando USB?** Directamente, no: la radio no tiene ese conector. Hace falta un ESP32 con [LINCE Web](https://github.com/EA2OY/Lince-Web).

**He salido de un juego y no hay espectro.** Pasa si se fue la luz mientras jugabas. Pulsa `M.SCOPE` y mira también `NB`, `NR` y `NOTCH`.

**LQ8 no oye a las estaciones de FT8.** Son modos distintos. Las dos estaciones tienen que usar el mismo.

**APRS no transmite.** Toca `TX NO` y confírmalo. Al abrir la app está siempre apagado. También hace falta tu indicativo.

**FONÍA no enseña mis WAV.** Tienen que estar en `IC-7300\VOZ`, durar 40 segundos como mucho y ser de 8 o 16 bits.

**¿RELOJ pone la radio en hora?** No. Solo dice cuánto adelanta o atrasa. La hora se cambia en `SET`, `Time Set`.

## Apps de la 0.9
**¿Está probada en una radio?** Sí. La 0.9 funciona en una IC-7300 real, la de EA2OY. También con el ESP32 y LINCE Web conectados.

**¿Necesito Internet?** No. Solo lo necesitan DX CLUSTER, NAVEGADOR y LINCE WEB. Las demás lo usan si está.

**¿La radio tiene WiFi?** No. La WiFi la pone un ESP32 aparte, conectado por cable. [Cómo ponerlo](USO.md#internet-con-un-esp32).

**Las apps no encuentran el ESP32.** Abre ARCHIVOS, menú, `Puertos LINCE-BUS`, y elige `REMOTE` o `USB`. La dirección CI-V de la radio tiene que ser la de fábrica, `94h`.

**Al abrir FT8 la radio cambia de frecuencia.** Va sola a la del modo, una vez. Para quitarlo, toca `MENU`, `BANDA`, `FRECUENCIA AUTOMATICA`.

**Una página sale vacía en NAVEGADOR.** Muchas necesitan JavaScript, y aquí no lo hay. Toca `VERLA SIMPLIFICADA`, o prueba otra página.

**¿Puedo entrar en mi correo o en mi banco con NAVEGADOR?** No. No tiene sesiones con clave. No escribas datos privados.

**¿LINCE manda algo mío a Internet?** Solo lo que hace falta para lo que pides. Los clusters, PSK Reporter y APRS-IS reciben tu indicativo. LOGBOOK manda a HamDB, HamQTH o QRZ el indicativo que buscas, y a eQSL los contactos que confirmes.

**¿Sube el log a QRZ, ClubLog o LoTW?** No. Piden mandar los datos de una forma que el ESP32 aún no sabe hacer. Saca el ADIF y súbelo tú.

**¿Puede LINCE poner en hora la radio?** Sí, desde la 0.9.1: en RELOJ, toca `PONER EN HORA`. Hace falta el ESP32 con LINCE Web. Funciona en la radio emulada; en una de verdad, sin probar.
