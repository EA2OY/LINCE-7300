<div align="center">

<img src="docs/img/banner.gif" alt="LINCE 7300: oído fino para tu IC-7300. Pantallas de las apps: FT8, SSTV, WSPR, Olivia y la lista de apps" width="100%">

# LINCE 7300 · apps para la Icom IC-7300

**FT8, LQ, JS8, JTTY, APRS, SSTV, WSPR, RTTY, PSK31, Olivia, Feld-Hell, CW, NAVTEX, DSC y mapas del tiempo dentro de tu IC-7300. Y un cuaderno de contactos, mapa de DX, grabadora de voz, analizador de antena, paneles al estilo de otros equipos, un entrenador de morse, juegos y emuladores. Sin ordenador y sin tocar un tornillo.**

Mantén pulsado `QUICK`, elige una app de la tarjeta SD y la radio se pone a descifrar.

[![Instalar paso a paso](https://img.shields.io/badge/Instalar-Paso%20a%20paso-f7b04a?style=for-the-badge&logo=github&logoColor=white)](docs/INSTALACION.md)
[![Manual completo](https://img.shields.io/badge/Manual-PDF-1fa97f?style=for-the-badge&logo=readthedocs&logoColor=white)](docs/LINCE-7300-Manual.pdf)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-Invítame%20a%20un%20café-ff5e5b?style=for-the-badge&logo=kofi&logoColor=white)](https://ko-fi.com/ea2oy)

[![Radio: IC-7300 original](https://img.shields.io/badge/radio-IC--7300%20original%20·%20firmware%201.43-555)](#-es-para-mi-radio)
[![Base: ic_cfw_apps de JJ1BBY](https://img.shields.io/badge/base-ic__cfw__apps%20de%20JJ1BBY-2ea44f)](https://github.com/JJ1BBY/ic_cfw_apps)
[![Estado: beta, probada en una IC-7300 real](https://img.shields.io/badge/estado-beta%20·%20probada%20en%20radio%20real-2ea44f)](#-estado)
[![Licencia GPL v3](https://img.shields.io/badge/licencia-GPL%20v3-blue)](LICENSE)

[Lo nuevo](#-lo-nuevo-de-la-09) · [¿Y la MK2?](#-tu-7300-de-siempre-casi-una-mk2-con-vitaminas) · [LINCE Web](#-lince-web-la-7300-en-tu-red) · [Pantallas](#-así-se-ve) · [Qué añade](#-qué-añade) · [¿Es para mi radio?](#-es-para-mi-radio) · [Instalar](#-instalar) · [Primeros pasos](#-primeros-pasos) · [Manuales](#-manuales) · [English](#-english)

</div>

> [!WARNING]
> **La 0.9 funciona en una IC-7300 real,** la de EA2OY (31-12-2026). También con el ESP32 y LINCE Web conectados. Aún no se han medido la potencia ni la temperatura al transmitir.
> Es un firmware no oficial y lo grabas bajo tu responsabilidad. La primera transmisión, siempre con **carga artificial**.
> Si lo pruebas, [cuéntame cómo te va](https://github.com/EA2OY/LINCE-7300/issues/new/choose): es la mejor ayuda que puedes dar.

La **IC-7300** tiene pantalla táctil, tarjeta SD y un procesador de sobra, pero para FT8 o SSTV seguía pidiendo un ordenador al lado. **LINCE** le da treinta y tres apps que se abren desde la tarjeta. Van sobre el [cargador de apps de JJ1BBY](https://github.com/JJ1BBY/ic_cfw_apps): la radio sigue siendo la de siempre y, si quitas la SD, las apps desaparecen.

¿Por qué LINCE? Por el oído. Los pinceles de sus orejas son nuestras antenas.

## 🆕 Lo nuevo de la 0.9

- **Internet en la radio,** con un ESP32 y [LINCE Web](https://github.com/EA2OY/Lince-Web). No es obligatorio: sin él, todo lo demás funciona igual.
- **DX CLUSTER:** spots de varios clusters y webs a la vez, con filtros. Toca uno y la radio va a su frecuencia y a su modo.
- **NAVEGADOR:** páginas web en la pantalla de la radio, con enlaces, fotos, formularios y siete tamaños de letra.
- **LINCE WEB:** pone la WiFi del ESP32, sus ajustes y el mando a distancia. Con código QR para el móvil.
- **La hora exacta** en FT8, WSPR y las demás.
- **RELOJ pone en hora la radio** por Internet, cuando se lo pides. Nuevo en la 0.9.1 y probado en la radio emulada.
- **LOGBOOK, DX MAP, APRS y RELOJ** usan Internet si lo hay: quién es quién, eQSL, quién te oye y cómo está el sol.
- **Frecuencia automática:** al elegir un modo, la radio va sola a su frecuencia. El dial queda libre.

Hay que grabar el `mod.dat` nuevo. [Todos los cambios y arreglos](CHANGELOG.md).

<table>
<tr>
<td valign="top"><img src="docs/img/nuevas_09.png" alt="DX CLUSTER, NAVEGADOR y LINCE WEB" width="100%"><br>DX CLUSTER, NAVEGADOR y LINCE WEB, en la radio emulada y con datos de ejemplo.</td>
</tr>
</table>

## 💪 Tu 7300 de siempre, casi una MK2 con vitaminas

Icom sacó la IC-7300MK2 con conexión de red, decodificador de CW y hora por Internet. Con LINCE y un ESP32 con [LINCE Web](https://github.com/EA2OY/Lince-Web), la 7300 original hace eso y bastantes cosas que la MK2 no trae.

| | IC-7300MK2 | IC-7300 original + LINCE + LINCE Web |
|---|---|---|
| Manejarla a distancia, sin ordenador junto a la radio | Sí, con el programa RS-BA1 | Sí, desde el navegador del móvil o con Hamlib, wfview y otros |
| Descifrar CW | Sí | Sí, y además FT8, JS8, RTTY, PSK, SSTV, WSPR... |
| Hora por Internet | Sí | Sí |
| Ver el espectro en otra pantalla | Por HDMI | En el navegador |
| Cluster, cuaderno de contactos, mapa de DX y páginas web en la radio | No | Sí |
| Teclado, ratón y mandos de juego en las apps | No | Sí |
| Conector para antena de recepción | Sí | **No** |
| Receptor mejorado frente a señales fuertes y cercanas | Sí | **No: es el de siempre** |

Lo de las dos últimas filas es circuito y no se arregla con un programa. Si haces concursos con vecinos potentes, la MK2 tiene ventaja. Para lo demás, mira antes lo que puede dar la que ya tienes.

Las dos cosas juntas, la radio con LINCE y el ESP32, funcionan en la de EA2OY. Datos de la MK2: [Icom](https://www.icom.co.jp/data/IC-7300MK2.pdf). **LINCE es para la 7300 original: no lo grabes en una MK2.**

## 🌐 LINCE Web: la 7300 en tu red

LINCE Web es el compañero de LINCE. Va en una placa ESP32-S3 conectada al USB de la radio y no necesita un ordenador encendido. Con él, tu 7300 gana:

- **Mando a distancia:** abres una página en el móvil o en el ordenador y manejas la radio, con espectro y cascada en directo.
- **Audio en el navegador:** escuchas la radio y hablas por ella. Puedes grabar lo que oyes.
- **Modos digitales en la página:** FT8, JS8, RTTY, PSK, SSTV y otros.
- **Tus programas de siempre:** WSJT-X, Log4OM, N1MM+ o wfview se conectan por la red.
- **Internet para las apps de LINCE:** cluster, navegador, hora exacta y búsqueda de indicativos.
- **Teclado, ratón y mandos USB** para las apps y los juegos de la radio.
- **Red por WiFi o por cable,** con un adaptador USB.

Arranca siempre sin permiso para transmitir: lo das tú. Cambia la clave de fábrica antes de usarlo.

**Qué hace falta:** una placa `ESP32-S3-N16R8` y, casi siempre, un hub USB con alimentación propia. Se graba desde Chrome o Edge, sin instalar nada. Las conexiones están en su repositorio.

[![Repositorio de LINCE Web](https://img.shields.io/badge/LINCE%20Web-Repositorio-2ea44f?style=for-the-badge&logo=github&logoColor=white)](https://github.com/EA2OY/Lince-Web)
[![Flasher de LINCE Web](https://img.shields.io/badge/Flasher-Grabar%20el%20ESP32-24b6ff?style=for-the-badge&logo=espressif&logoColor=white)](https://ea2oy.github.io/Lince-Web/)

## 📺 Así se ve

<table>
<tr>
<td width="50%" valign="top"><img src="docs/img/ft8.png" alt="FT8: mensajes para ti, CQ, países nuevos y estaciones ya trabajadas, cada uno en su color" width="100%"><br><b>FT8 / FT4 / FT2</b><br>Descifra, contesta, llama y guarda el log. Cada color dice algo: para ti, país nuevo, ya trabajada.</td>
<td width="50%" valign="top"><img src="docs/img/sstv_tx.png" alt="Transmitiendo una foto por SSTV en Martin M1" width="100%"><br><b>SSTV</b><br>Transmite tus fotos de la SD con el indicativo puesto. Recibe en 15 modos.</td>
</tr>
<tr>
<td width="50%" valign="top"><img src="docs/img/wspr.png" alt="WSPR con cuatro estaciones y su distancia" width="100%"><br><b>WSPR</b><br>Quién llega, con cuánta señal y desde cuántos kilómetros. También transmite.</td>
<td width="50%" valign="top"><img src="docs/img/olivia_tx.png" alt="Teclado en pantalla para escribir" width="100%"><br><b>RTTY, PSK31, CW y Olivia</b><br>Conversación con teclado en la pantalla táctil y frases hechas.</td>
</tr>
</table>

<table>
<tr>
<td width="50%" valign="top"><img src="docs/img/juegos.png" alt="Seis de los juegos: bloques, comecocos, ajedrez, laberinto en 3D, invasores y sintoniza" width="100%"><br><b>JUEGOS</b><br>32 juegos para la pantalla táctil, las teclas y los mandos de la radio, con sonido.</td>
<td width="50%" valign="top"><img src="docs/img/morse.png" alt="El entrenador de morse contestando un indicativo" width="100%"><br><b>MORSE</b><br>De las primeras letras al <i>pile-up</i>. Si aciertas, sube la velocidad.</td>
</tr>
</table>

<table>
<tr>
<td valign="top"><img src="docs/img/paneles.png" alt="PANELES: los tres estilos, una ventana y la rejilla de funciones" width="100%"><br><b>PANEL Y, K y X</b><br>Maneja la radio con la cara de otros equipos, con el dedo o con sus botones y mandos. Imagen dibujada en el PC, con señales de ejemplo.</td>
</tr>
<tr>
<td valign="top"><img src="docs/img/antena.png" alt="ANTENA: la curva de una banda, todas las bandas, el ajuste y los datos" width="100%"><br><b>ANTENA</b><br>Analizador de antena con los medidores de la radio. Imagen dibujada en el PC, con medidas de ejemplo.</td>
</tr>
</table>

<table>
<tr>
<td width="50%" valign="top"><img src="docs/img/wxfax.png" alt="WXFAX: espera, mapa recibido, horarios y emisoras" width="100%"><br><b>WXFAX</b><br>Mapas del tiempo por fax: 18 emisoras, horarios y mapas programados.</td>
<td width="50%" valign="top"><img src="docs/img/archivos.png" alt="ARCHIVOS: portada, carpeta, foto y registro" width="100%"><br><b>ARCHIVOS</b><br>La tarjeta SD, como en un móvil. Abre fotos, grabaciones y registros.</td>
</tr>
<tr>
<td width="50%" valign="top"><img src="docs/img/carreras.png" alt="CARRERAS: cuatro paisajes" width="100%"><br><b>CARRERAS</b><br>El dial es el volante.</td>
<td width="50%" valign="top"><img src="docs/img/emula.png" alt="EMULA: lista, juego y ajustes" width="100%"><br><b>EMULA</b><br>Emulador de seis consolas. Los juegos los pones tú. En la imagen, programas de prueba propios.</td>
</tr>
</table>

<details>
<summary><b>Más pantallas</b></summary>

<table>
<tr>
<td valign="top"><img src="docs/img/nuevas_08a.png" alt="LOGBOOK, DX MAP, FONÍA, AUDIO LAB y ESCÁNER" width="100%"><br>LOGBOOK, DX MAP, FONÍA, AUDIO LAB y ESCÁNER.</td>
</tr>
<tr>
<td valign="top"><img src="docs/img/nuevas_08b.png" alt="PANEL I, APRS, SELCAL, RELOJ, FELD-HELL y AUDIO LAB" width="100%"><br>PANEL I, APRS, SELCAL, RELOJ, FELD-HELL y AUDIO LAB.</td>
</tr>
<tr>
<td valign="top"><img src="docs/img/juegos_dos.png" alt="Seis juegos para dos jugadores" width="100%"><br>Dos jugadores: Bloques, Ladrillos, Invasores, Pong, ajedrez y hundir la flota.</td>
</tr>
</table>

<br>

<table>
<tr>
<td width="50%" align="center"><img src="docs/img/lista.png" alt="Lista de apps" width="100%"><br>La lista de apps, con QUICK</td>
<td width="50%" align="center"><img src="docs/img/ft8_tx.png" alt="FT8 transmitiendo el final de un contacto" width="100%"><br>FT8 cerrando un contacto</td>
</tr>
<tr>
<td width="50%" align="center"><img src="docs/img/sstv.png" alt="Imagen SSTV recibida en Robot 36" width="100%"><br>SSTV recibida en Robot 36</td>
<td width="50%" align="center"><img src="docs/img/wspr_tx.png" alt="WSPR transmitiendo" width="100%"><br>WSPR transmitiendo</td>
</tr>
<tr>
<td width="50%" align="center"><img src="docs/img/rtty.png" alt="RTTY recibido y contestado" width="100%"><br>RTTY: lo oído y lo contestado</td>
<td width="50%" align="center"><img src="docs/img/cw.png" alt="Cuatro estaciones de CW a la vez" width="100%"><br>CW: varias estaciones a la vez</td>
</tr>
<tr>
<td width="50%" align="center"><img src="docs/img/navtex.png" alt="Aviso NAVTEX" width="100%"><br>NAVTEX</td>
<td width="50%" align="center"><img src="docs/img/calibrar.png" alt="Calibración con una emisora patrón" width="100%"><br>Calibración con emisoras patrón</td>
</tr>
<tr>
<td width="50%" align="center"><img src="docs/img/js8.png" alt="Mensajes JS8 recibidos" width="100%"><br>JS8: los mensajes para ti, en amarillo</td>
<td width="50%" align="center"><img src="docs/img/js8_tx.png" alt="Contestando un mensaje JS8 con el teclado" width="100%"><br>JS8: contestar un mensaje</td>
</tr>
<tr>
<td width="50%" align="center"><img src="docs/img/menu.png" alt="Menú común a todas las apps" width="100%"><br>El mismo menú en todas las apps</td>
<td width="50%" align="center"><img src="docs/img/bandas.png" alt="Lista de bandas de FT8" width="100%"><br>Un toque y la radio cambia de banda</td>
</tr>
<tr>
<td width="50%" align="center"><img src="docs/img/js8_oidas.png" alt="Lista de estaciones JS8 oídas" width="100%"><br>JS8: a quién has oído</td>
<td width="50%" align="center"><img src="docs/img/textos.png" alt="Doce textos preparados para contestar" width="100%"><br>Textos ya rellenos para contestar</td>
</tr>
<tr>
<td width="50%" align="center"><img src="docs/img/jtty.png" alt="Mensajes JTTY recibidos" width="100%"><br>JTTY: varias estaciones a la vez</td>
<td width="50%" align="center"><img src="docs/img/dsc.png" alt="Llamada DSC de ejemplo" width="100%"><br>DSC: una llamada de socorro, de ejemplo</td>
</tr>
</table>

</details>

<sub>Capturas de la radio emulada. Las estaciones y las señales son de ejemplo. Los escalones de la imagen SSTV recibida son del emulador, que pierde algo de audio.</sub>

## 🐾 Qué añade

| App | Recibe | Transmite |
| :--- | :--- | :--- |
| 💬 **FT8 · FT4 · FT2** | Señales de hasta −20 dB, y algo menos en un contacto. Marca lo ya trabajado y los países nuevos | Contesta, llama, busca un hueco libre y apunta el QSO en ADIF. Responde solo, si se lo pides, y sirve para expediciones (Hound) |
| ✉️ **JS8** | Mensajes escritos, a las cuatro velocidades de JS8Call. Estaciones oídas y buzón | Con teclado. Toca un mensaje y contestas |
| 📝 **JTTY** | El texto de teclado de WSJT-X, sin necesitar la hora | Con teclado, hasta 80 letras |
| 🖼️ **SSTV y fax** | SSTV en 15 modos y fax meteorológico 120/90/60, con sus horarios. Galería | SSTV: tus fotos o la última recibida, con textos |
| 📡 **WSPR y calibrar** | WSPR en varias bandas, balizas NCDXF y el error de frecuencia de tu radio | WSPR, al azar y solo en las bandas que marques |
| ⌨️ **CW, RTTY, PSK y Olivia** | Hasta seis estaciones a la vez en CW, RTTY y PSK. Olivia y Contestia. Cambia solo de modo con RSID | Todos, con teclado y textos preparados |
| ⚓ **NAVTEX y DSC** | Avisos marítimos y llamadas digitales de barcos | No |
| 🎧 **MORSE** | Entrenador: letras desde cero, grupos, palabras, indicativos y *pile-up*, por el altavoz | No |
| 📻 **LQ8 · LQ4 · LQ2 · LQ16** | Los modos de HB9IPH, con la pantalla de FT8. LQ16 es el que oye señales más débiles | Contesta, llama y apunta el QSO |
| 📻 **FELD-HELL** | El texto dibujado, para leerlo con mucho ruido | Con textos preparados |
| 📻 **APRS** | Paquetes en HF y en FM: estaciones, distancia y mensajes | Mensajes y baliza, si lo permites |
| 📻 **FONÍA** | El último minuto, para oírlo otra vez o guardarlo | Tus mensajes de voz y CQ automático |
| 📻 **LOGBOOK** | Cuaderno para fonía, CW y activaciones (POTA, SOTA...) | No |
| 📻 **DX MAP** | Línea gris, rumbo, distancia y tus contactos en un mapa | No |
| 📻 **ESCÁNER** | Busca señales, las apunta y las graba | No |
| 📻 **SELCAL** | Llamadas a los aviones en HF | No |
| 📻 **RELOJ** | Compara el reloj de la radio con CHU y WWV, y lo pone en hora por Internet | No |
| 📻 **AUDIO LAB** | Espectro del audio, notch con el dedo y comparar antenas | Uno o dos tonos, para medir |
| 📻 **EMULA NEO** (en pruebas) | Juegos `.NEO`. Los pones tú; no hace falta la BIOS | No |
| 🆕 **DX CLUSTER** | Spots de varios clusters y webs, con filtros. Un toque sintoniza. Con ESP32 | No |
| 🆕 **NAVEGADOR** | Páginas web: textos, enlaces, fotos y formularios. Con ESP32 | No |
| 🆕 **LINCE WEB** | Ajustes del ESP32: WiFi, claves, QR y mando a distancia | No |
| 🗺️ **WXFAX** | Mapas del tiempo por fax: 18 emisoras, horarios y mapas programados | No |
| 📁 **ARCHIVOS** | Gestor de archivos de la SD: copiar, mover, borrar, y ver fotos, grabaciones y registros ADIF | No |
| 🎛️ **PANEL Y · K · X · I** | La radio con la cara de otros equipos, en cuatro apps: medidores, espectro, memorias, filtros y niveles. Con los botones y mandos de la radio | No |
| 📐 **ANTENA** | Analizador: curva de ROE, todas las bandas, y cuánto alargar o acortar el hilo | Sí, para medir: tonos cortos con 10 W. Pregunta antes |
| 🎮 **JUEGOS** | 32 en una sola app: ajedrez, damas, bloques, comecocos, un laberinto en 3D, prefijos, caza del zorro... Dieciséis, también para dos | No |
| 🏎️ **CARRERAS** | Juego de coches: el dial es el volante. Seis paisajes, música y efectos | No |
| 👾 **DOOM** | El juego de 1993, con la pantalla, las teclas y el dial. El archivo WAD lo pones tú. | No |
| 🕹️ **EMULA** | Emulador de NES, Game Boy, Master System, Game Gear y Mega Drive. Los juegos los pones tú | No |

Además:

- 🌍 **En inglés o en español:** empiezan en inglés, se cambia en `IDIOMA / LANGUAGE` y se queda guardado. Con el mismo menú y una ayuda completa en cada app.
- 🔎 **Pantalla grande y texto verde,** a elegir, en las apps de texto.
- 🎚️ **Frecuencia automática:** al elegir un modo, la radio va a su frecuencia. Una vez: luego el dial es tuyo. Se puede quitar.
- 🌐 **Internet, si quieres:** con un ESP32. Sin él, solo dejan de servir las tres apps que lo necesitan.
- 🕐 **Se pone en hora sola.** FT8, FT4, FT2 y JS8 comparan tu reloj con el de las estaciones que oyen. Hacen falta varias de acuerdo, así que una que vaya mal no te arrastra. [Cómo lo hace](docs/USO.md#la-hora).
- 👆 **Contestar con un toque:** toca un indicativo y salen los textos ya rellenos: llamada, informe, concurso, despedida. Se pueden cambiar.
- 💾 **Todo queda en la SD:** log, imágenes y textos, listos para el ordenador.
- 🎙️ **Cuida tus grabaciones.** Para transmitir usa una memoria de voz y al terminar la deja como estaba.
- 🔒 **No toca los límites de la radio:** ni bandas, ni potencia, ni protecciones.
- 📻 **Extra:** un programa para el PC que carga los [40 canales CB](docs/MEMORIAS-CB.md) en las memorias, sin firmware modificado.

## 🔎 ¿Es para mi radio?

| Radio | ¿Sirve? |
| :--- | :--- |
| ✅ **IC-7300** con firmware **1.43** | Sí, es para esta |
| ⚠️ **IC-7300** con otra versión | Instala antes la 1.43 oficial. Las apps son para esa versión exacta |
| ⛔ **IC-7300 MK2** | No. Por dentro es otra radio |
| ⛔ **IC-705** y demás | No. Para la IC-705 mira el [proyecto de JJ1BBY](https://github.com/JJ1BBY/ic_cfw_apps) |

## ⚡ Instalar

Hay **dos formas** y las dos dan las mismas apps: con el **instalador** (fácil) o **compilando** tú el código.

**1. Baja el firmware 1.43** de la [página de Icom](https://www.icomjapan.com/support/firmware_driver/4800/) (el botón está al final) y deja el ZIP en Descargas. **Quédate una copia**, por si Icom lo retira.

**2. Prepara los archivos**, con el método que prefieras:

<table>
<tr><th width="50%">🟢 A. Instalador (fácil)</th><th width="50%">🛠️ B. Compilar</th></tr>
<tr><td valign="top">

1. Baja el ZIP de la [página de versiones](https://github.com/EA2OY/LINCE-7300/releases) y descomprímelo entero.
2. Doble clic en `Instalar.cmd` (Windows) y escribe `ACEPTO`.

Comprueba que el firmware es el auténtico y le añade LINCE. No hay que instalar nada más.

Resultado: carpeta `TARJETA-SD`

</td><td valign="top">

1. Instala [Git](https://git-scm.com/download/win) y [Python 3.14](https://www.python.org/downloads/release/python-31411/).
2. En PowerShell:

```powershell
git clone https://github.com/EA2OY/LINCE-7300
cd LINCE-7300
powershell -ExecutionPolicy Bypass -File herramientas\compilar.ps1
```

La primera vez baja unos 300 MB de herramientas.

Resultado: carpeta `work\SD`

</td></tr>
</table>

> [!NOTE]
> El instalador no lleva nada de Icom: su firmware no se puede repartir, por eso lo descargas tú. Tampoco compartas el `mod.dat` que se crea.

> [!IMPORTANT]
> `mod.dat` y la carpeta `MODS` van siempre **juntos**. Cada compilación lleva su propia firma: si mezclas archivos del instalador con los tuyos, o de dos versiones, las apps no se abren.

**3. Copia a la SD** la carpeta `IC-7300` que aparece en el resultado.

**4. Graba desde la radio:** `MENU > SET > SD Card > Firmware Update`.

Antes del paso 4, **lee la [guía completa](docs/INSTALACION.md)**: explica las copias de seguridad, la primera transmisión y qué hacer si algo va mal.

> [!WARNING]
> **¿Ya tienes LINCE y quieres poner una versión nueva?** Se puede grabar encima, sin más. Pero la radio escribe la mitad que no está usando, y así pierdes el firmware oficial que guarda dentro. Para conservarlo, vuelve antes a él. [Cómo hacerlo](docs/INSTALACION.md#poner-una-versión-nueva).

**¿Quieres volver atrás?** La radio guarda dos firmwares y el oficial se queda en el otro lado. Enciende manteniendo `POWER` y vuelve a él. Probado en una radio real.

## ⚖️ Descargo de responsabilidad

> [!IMPORTANT]
> **Si grabas LINCE en tu radio, lo haces por tu cuenta y riesgo.** Es un proyecto de aficionado, gratuito y **sin garantía de ningún tipo**. Un firmware no oficial puede dejar la radio inutilizada, averiarla o hacerte perder la garantía de Icom.
> En la medida en que lo permita la ley, ni EA2OY, ni quienes colaboren, ni los autores de los proyectos en que se basa responden de averías, reparaciones, pérdida de datos o de garantía, ni de interferencias o sanciones por el uso que hagas de él.
> **Si no puedes asumir ese riesgo, no lo instales.** [Texto completo](AVISOS.md#descargo-de-responsabilidad).

## 📡 Primeros pasos

1. **Quita el espectro** y cierra los menús: las apps usan la parte baja de la pantalla.
2. **Mantén `QUICK`** y toca `FT8 / FT4 / FT2`.
3. **Toca la lista** y entra en `MENU`: `IDIOMA / LANGUAGE`, tu indicativo, tu locator y la banda. La diferencia con UTC está en `AJUSTES`.
4. **Escucha un minuto.** Si tu reloj no va fino, en la cabecera verás la corrección (`ADJ`).
5. **Toca dos veces un CQ** para contestarlo, o pulsa `CQ` para llamar. `PARAR TX` corta.

> [!CAUTION]
> JS8, JTTY, SSTV, WSPR, RTTY, PSK y Olivia transmiten **sin pausas**, hasta cinco minutos seguidos. No pases de la mitad de la potencia y vigila la temperatura.

## 📚 Manuales

| | |
| :--- | :--- |
| 📕 **Manual completo** | [PDF](docs/LINCE-7300-Manual.pdf): instalación, uso y dudas, para llevar en el móvil |
| ⚡ **Instalación** | [Paso a paso](docs/INSTALACION.md), y cómo volver al firmware oficial |
| 📘 **Uso** | [Cada app](docs/USO.md), con sus archivos y sus avisos · [In English](docs/USAGE.en.md) |
| ❓ **Dudas** | [Preguntas frecuentes](docs/DUDAS.md) |
| 📻 **Canales CB** | [Cargarlos por USB](docs/MEMORIAS-CB.md) |
| 🛠️ **Guía técnica** | [Cómo funciona, compilar y probar](docs/TECNICO.md) |
| 📝 **Cambios** | [CHANGELOG](CHANGELOG.md) |

## 🧪 Estado

**Beta 0.9.1.** La 0.9 está instalada en una **IC-7300 real**, la de EA2OY, y funciona (31-12-2026). La 0.9.1 solo añade poner la radio en hora, probado en la emulada. Todavía no hay una prueba de cada app por separado, ni contactos por radio con los modos nuevos. Volver al firmware oficial con `POWER` se probó en esa radio con la 0.6.

En el PC y en la radio emulada:

- Contactos completos en FT8, FT4 y FT2 con una estación simulada.
- Contactos completos en LQ8, LQ4, LQ2 y LQ16. En LQ16, con la biblioteca oficial al otro lado, también a −21 dB.
- JTTY da los mismos tonos que OpenX6100, y cada uno lee al otro. Falta cruzarlo con WSJT-X.
- JS8 descifra las grabaciones de prueba de JS8Call y arma los mismos mensajes, bit a bit.
- Olivia y Contestia leídos por el receptor de fldigi, y WSPR idéntico al de otro codificador, símbolo a símbolo.
- Transmisiones enteras de hasta 290 segundos, con las grabaciones de voz intactas al terminar.
- Instalar, un corte de luz a mitad de la grabación y volver al firmware oficial.

- ANTENA, con una radio simulada y 16 averías: cable suelto, ROE alta, calor, lecturas que fallan...

- DX CLUSTER, NAVEGADOR, LINCE WEB y lo demás de Internet, con un ESP32 simulado. Con páginas y spots de verdad, guardados antes.

**Falta en la radio real:** medir la transmisión de cada modo (audio, potencia y temperatura) y comparar ANTENA con otro medidor. [Todas las pruebas y sus límites](docs/TECNICO.md#qué-se-ha-comprobado-24-12-2026).

## ☕ Apoyo voluntario

LINCE es **libre y gratuito**, hecho en ratos libres por y para radioaficionados. Si te ha quitado un ordenador de la mesa, puedes invitarme a un café:

<div align="center">

[![Apoyar en Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/ea2oy)

**¿Sin café? Una ⭐ en el repositorio también ayuda.**

</div>

## 🙏 Créditos y licencia

- **[JJ1BBY](https://github.com/JJ1BBY)**: el cargador, el SDK, el emulador y la app FT8 de partida. Sin su trabajo, LINCE no existiría.
- **[ft8_lib](https://github.com/kgoba/ft8_lib)**, de Kārlis Goba, y **KISS FFT**.
- **FT2** según [Decodium](https://github.com/iu8lmc/Decodium-4.0-Core-Shannon), de IU8LMC.
- **Olivia** sigue a [fldigi](http://www.w1hkj.com/) (Pawel Jalocha y W1HKJ).
- **WSPR**: protocolo de K1JT y método de recepción de WSJT-X (K9AN y K1JT).
- **JS8**: formato y diccionario de [JS8Call](http://js8call.com/), de Jordan Sherer (KN4CRD).
- **JTTY**: formato de WSJT-X y código de partida de Kris, SP2KMO ([OpenX6100](https://github.com/gdyuldin/x6100_gui)). **DSC**: Hany El Imam, 1KO125.
- **LQ8, LQ4, LQ2 y LQ16**: formato y tablas de [lq_lib](https://github.com/lquesada/lq_lib), de Luis Quesada (HB9IPH).
- Mapa de DX MAP: [Natural Earth](https://www.naturalearthdata.com/), dominio público.
- **RSID**, de Patrick Lindecker (F6CTE). Países: `cty.dat`, de Jim Reisert (AD1C).
- NAVTEX, SSTV, fax y CW nacen en **[FÉNIX](https://github.com/EA2OY/mchf-firmware-ea2oy)**, el firmware de EA2OY para la mcHF.

Licencia **[GPL v3](LICENSE)**, sin garantía de ningún tipo; algunas herramientas de prueba son GPL v2 ([detalle](AVISOS.md)). Proyecto independiente, **sin relación con Icom Inc.** «Icom» e «IC-7300» son marcas suyas y aquí solo identifican la radio. 73 de **EA2OY**.

---

## 🌍 English

**LINCE 7300 puts FT8, LQ, JS8, JTTY, APRS, SSTV, WSPR, RTTY, PSK31, Olivia, Feld-Hell, CW, NAVTEX, DSC and weather fax inside the original Icom IC-7300, plus a logbook, a DX map, a voice recorder, an antenna analyzer, panels styled after other rigs, a file manager, a morse trainer, games and console emulators, with no computer and no hardware changes.** *Lince* is Spanish for lynx: sharp ears. The apps live on the SD card and run on [JJ1BBY's app loader](https://github.com/JJ1BBY/ic_cfw_apps). Take the card out and they are gone.

> [!WARNING]
> **Version 0.9 works on a real IC-7300** (31 December 2026). It also works with the ESP32 and LINCE Web connected. Transmit power and temperature have not been measured yet. It is unofficial firmware, used at your own risk. Make your first transmission into a **dummy load**. [Reports are very welcome](https://github.com/EA2OY/LINCE-7300/issues/new/choose).

**Your old 7300, almost an MK2 on vitamins**

The IC-7300MK2 brought a network port, a CW decoder and Internet time. With LINCE and an ESP32 running [LINCE Web](https://github.com/EA2OY/Lince-Web), the original 7300 does that too. It also gets things the MK2 does not have: FT8, JS8, SSTV and more without a computer, a DX cluster, a logbook, a DX map and web pages on the radio's screen.

You control it from the browser on your phone, or with Hamlib, wfview and others. What a program cannot add is hardware: the MK2 has HDMI, a receive antenna connector and a better receiver next to strong signals. **LINCE is for the original 7300: do not flash it on an MK2.** LINCE and the ESP32 work together on EA2OY's radio. MK2 data: [Icom](https://www.icom.co.jp/data/IC-7300MK2.pdf).

**LINCE Web: your 7300 on the network**

LINCE Web runs on an ESP32-S3 board connected to the radio's USB port. No computer has to stay on. Your 7300 gains:

- **Remote control** from the browser of your phone or computer, with live spectrum and waterfall.
- **Audio in the browser,** to listen and to talk.
- **Digital modes in the page:** FT8, JS8, RTTY, PSK, SSTV and others.
- **Your usual programs over the network:** WSJT-X, Log4OM, N1MM+ or wfview.
- **Internet for the LINCE apps:** cluster, web browser, exact time and callsign lookup.
- **USB keyboard, mouse and game pads** for the apps and games on the radio.

It always starts with transmit disabled. Change the factory password before you use it. You need an `ESP32-S3-N16R8` board and, in most cases, a powered USB hub. You flash it from Chrome or Edge.

[![LINCE Web repository](https://img.shields.io/badge/LINCE%20Web-Repository-2ea44f?style=for-the-badge&logo=github&logoColor=white)](https://github.com/EA2OY/Lince-Web)
[![LINCE Web flasher](https://img.shields.io/badge/Flasher-Flash%20the%20ESP32-24b6ff?style=for-the-badge&logo=espressif&logoColor=white)](https://ea2oy.github.io/Lince-Web/)

**New in 0.9**

- **Internet on the radio,** with an ESP32 running [LINCE Web](https://github.com/EA2OY/Lince-Web). It is optional: without it, everything else works as before.
- **DX CLUSTER:** spots from several clusters and websites at the same time, with filters. Touch one and the radio goes to its frequency and mode.
- **WEB BROWSER:** web pages on the radio's screen, with links, pictures, simple forms and seven text sizes. No JavaScript.
- **LINCE WEB:** WiFi, settings and remote control of the ESP32, with a QR code for your phone.
- **Exact time** for FT8, WSPR and the rest.
- **TIME CHECK sets the radio clock** from the Internet, when you ask it to. New in 0.9.1, tested in the emulated radio.
- **LOGBOOK, DX MAP, APRS and TIME CHECK** use the Internet if there is one: callsign lookup, eQSL upload, who hears you, and the state of the sun.
- **Auto frequency:** choose a mode and the radio goes to its frequency, once. The dial stays free. You can turn it off.

You must flash the new `mod.dat`. [Full change list](CHANGELOG.md) (in Spanish).

| App | Receive | Transmit |
| :--- | :--- | :--- |
| 💬 **FT8 · FT4 · FT2** | Down to about −20 dB SNR, a little lower within a contact. Marks worked stations and new countries | Answers, calls CQ on a free spot and logs to ADIF. Optional auto answer, and Hound mode for expeditions |
| ✉️ **JS8** | Typed messages, all four JS8Call speeds, stations heard and inbox | With the keyboard: touch a message to answer it |
| 📝 **JTTY** | WSJT-X's keyboard text mode, no clock needed | With the keyboard, up to 80 letters |
| 🖼️ **SSTV and weather fax** | 15 SSTV modes, fax 120/90/60 with schedules, gallery | SSTV: your photos or the last picture received, with text |
| 📡 **WSPR and calibration** | WSPR with band hopping, NCDXF beacons, and your radio's frequency error | WSPR, only on the bands you choose |
| ⌨️ **CW, RTTY, PSK and Olivia** | Up to six CW, RTTY or PSK stations at once, Olivia, Contestia, RSID | All of them, with an on-screen keyboard and ready-made texts |
| ⚓ **NAVTEX and DSC** | Maritime messages and digital calls from ships | No |
| 🎧 **MORSE** | Trainer through the speaker: letters from zero, groups, words, callsigns and pile-up | No |
| 📻 **LQ8 · LQ4 · LQ2 · LQ16** | HB9IPH's modes, with the FT8 screen. LQ16 hears the weakest signals | Answers, calls CQ and logs |
| 📻 **FELD-HELL** | Text painted on the screen, readable in heavy noise | With prepared texts |
| 📻 **APRS** | Packets on HF and FM: stations, distance and messages | Messages and beacon, if you allow it |
| 📻 **VOICE** (`FONIA`) | The last minute, to hear it again or save it | Your voice messages, and automatic CQ |
| 📻 **LOGBOOK** | Log for voice, CW and activations (POTA, SOTA...) | No |
| 📻 **DX MAP** | Grey line, bearing, distance and your contacts on a map | No |
| 📻 **SCANNER** (`ESCANER`) | Finds signals, logs them and records them | No |
| 📻 **SELCAL** | Selective calls to aircraft on HF | No |
| 📻 **TIME CHECK** (`RELOJ`) | Compares the radio clock with CHU and WWV, and sets it from the Internet | No |
| 📻 **AUDIO LAB** | Audio spectrum, notch on a touch, antenna comparison | One or two tones, to measure |
| 📻 **EMULA NEO** (test) | `.NEO` games. You supply them; no BIOS needed | No |
| 🆕 **DX CLUSTER** | Spots from several clusters and websites, with filters. One touch tunes. Needs the ESP32 | No |
| 🆕 **WEB BROWSER** (`NAVEGADOR`) | Web pages: text, links, pictures and forms. Needs the ESP32 | No |
| 🆕 **LINCE WEB** | ESP32 settings: WiFi, keys, QR code and remote control | No |
| 🗺️ **WXFAX** | Weather maps by fax: 18 stations, schedules and timers | No |
| 📁 **FILES** (`ARCHIVOS`) | SD card file manager: copy, move, delete, and open photos, recordings and ADIF logs | No |
| 🎛️ **PANEL Y · K · X · I** | The radio with the face of other rigs, in four apps, with the radio's own buttons and knobs | No |
| 📐 **ANTENNA** (`ANTENA`) | Analyzer: SWR curve, all the bands, and how much to lengthen or shorten the wire | Yes, to measure: short tones with 10 W. It asks first |
| 🎮 **GAMES / JUEGOS** | 32 in one app: chess, draughts, blocks, dot muncher, 3D maze, prefixes, fox hunt... Sixteen are also for two players | No |
| 🏎️ **RACING** | Car game: the dial is the wheel. Six landscapes, music and effects | No |
| 👾 **DOOM** | The 1993 game, with touch, keys and dial. You supply the WAD file. | No |
| 🕹️ **EMULA** | Emulator for NES, Game Boy, Master System, Game Gear and Mega Drive. You supply the games | No |

FT8, FT4, FT2 and JS8 also **fine-tune their clock from the stations they hear**. The apps **start in English**; `LANGUAGE / IDIOMA` changes them to Spanish, and the choice is saved. Choose a mode and the radio goes to its frequency; the dial stays free. LINCE never changes the radio's frequency limits, power or protections.

**Only for the original IC-7300 with firmware 1.43.** Not for the MK2.

**Install** (Windows)

1. Download firmware 1.43 from [Icom](https://www.icomjapan.com/support/firmware_driver/4800/) and leave the ZIP in your Downloads folder. We cannot distribute it. Keep your own copy.
2. Prepare the files. Both ways give the same apps. Never mix files from the two, or from two builds: `mod.dat` and `MODS` are signed as a pair, and the apps will not open.
   - **A. Installer (easy):** download the ZIP from [Releases](https://github.com/EA2OY/LINCE-7300/releases), unzip all of it, double-click `Instalar.cmd`, read the warning and type `ACEPTO` ("I accept"). Result: `TARJETA-SD`.
   - **B. Build it yourself:** install [Git](https://git-scm.com/download/win) and [Python 3.14](https://www.python.org/downloads/release/python-31411/), then run `git clone https://github.com/EA2OY/LINCE-7300`, `cd LINCE-7300` and `powershell -ExecutionPolicy Bypass -File herramientas\compilar.ps1`. Result: `work\SD`.
3. Save your settings on the radio (`MENU > SET > SD Card > Save Setting`), then copy the `IC-7300` folder from the result to the SD card.
4. On the radio: `MENU > SET > SD Card > Firmware Update`, pick `mod.dat`, and do not touch anything until it restarts.
5. Hold `QUICK` to open the app list.

**Updating from an earlier LINCE?** You can flash over it. But the radio writes the half it is not running, so you lose the official firmware stored inside. To keep it, go back to the official firmware first (see below) and check that `MENU > SET > Others > Information > Version` shows plain `1.43`, not `CFW 1.43`.

To go back, switch on while holding `POWER` until about 3 seconds after the screen appears, with the SD card in. This works if the official firmware is still in the radio's other half. If not, flash Icom's `7300_143.dat` from the same menu.

> [!IMPORTANT]
> **Disclaimer: you flash LINCE at your own risk.** It is a free hobby project with **no warranty of any kind**. Unofficial firmware can brick or damage your radio, or void its warranty. To the extent permitted by law, neither EA2OY, nor contributors, nor the authors of the projects it builds on are liable for damage, repairs, loss of data or warranty, or for interference or penalties arising from its use. **If you cannot accept that risk, do not install it.** [Full text](AVISOS.md#disclaimer).

JS8, JTTY, SSTV, WSPR, RTTY, PSK and Olivia transmit with no breaks: stay at half power or less. **[App guide in English](docs/USAGE.en.md)**.

<div align="center">

**73 de EA2OY**

</div>
