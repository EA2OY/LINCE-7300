# Instalar LINCE 7300, paso a paso

Para la **IC-7300 original**, no la MK2. Lee el tutorial entero antes de empezar.
**La 0.8 funciona en una IC-7300 real, la de EA2OY. La 0.9 solo se ha probado en la radio emulada. Falta medir la transmisión.** Grabar un firmware no oficial
puede averiar la radio o hacerte perder la garantía.

> **Lo instalas por tu cuenta y riesgo, sin garantía.** Ni EA2OY ni los autores de los proyectos en que se basa responden de averías,
> pérdidas o mal uso. Si no puedes asumirlo, no sigas. [Descargo completo](../AVISOS.md#descargo-de-responsabilidad).

## Lo que hay que entender primero
La radio guarda **dos firmwares**, uno en cada mitad de su memoria. Al actualizar escribe solo la mitad que no está usando
y luego se cambia a ella. Por eso el firmware de Icom sigue dentro después de instalar LINCE, y se puede volver a él.

Hay dos cosas distintas:
- **`mod.dat`**: el firmware 1.43 de Icom con un cargador de apps. Se graba en la radio, una vez por cada versión de LINCE.
- **`MODS`**, `JS8.BIN`, `COCHES.BIN`, `DOOM.BIN` y `FT8\CTY.BIN`: las apps (`.ICM`), el diccionario de JS8, los dibujos de CARRERAS, los datos de DOOM y los países de FT8. Son archivos de la tarjeta SD. Quitar la tarjeta es quitar las apps.

`mod.dat` y `MODS` tienen que salir de la misma compilación o del mismo instalador.

> **Mejor graba con el firmware oficial en marcha.** La radio escribe la mitad que no está usando. Si grabas con LINCE en marcha también funciona,
> pero pierdes la copia oficial de dentro: `POWER` te llevará a la versión anterior de LINCE. Mira la versión antes de grabar: si pone `CFW`, LINCE está en marcha.

## Descargas

| Qué | Dónde |
|---|---|
| **Firmware oficial 1.43 de Icom** | [Página de descarga de Icom](https://www.icomjapan.com/support/firmware_driver/4800/) |
| Versiones oficiales anteriores | [Lista de Icom, desde la 1.12](https://www.icomjapan.com/support/firmware_driver/?product=%7CIC-7300%28EUR%29%7CIC-7300%28USA%29%7C&frm_type=Firmware&class=&open=tab2&type=5&business=3&old=true#download_result) |
| Instalador de LINCE | [Página de versiones](https://github.com/EA2OY/LINCE-7300/releases) |
| Git para Windows (solo para compilar) | [git-scm.com](https://git-scm.com/download/win) |
| Python 3.14, 64 bits (solo para compilar) | [python.org](https://www.python.org/downloads/release/python-31411/), al final: **Windows installer (64-bit)** |

También necesitas:
- Una tarjeta SD que la radio ya use sin problemas, de 2 GB o más.
- Alimentación estable. No lo hagas con batería justa ni con tormenta.
- Un PC con Windows, internet y, si vas a compilar, unos 3 GB libres.

## 1. Descargar el firmware de Icom
1. Abre la [página de Icom](https://www.icomjapan.com/support/firmware_driver/4800/). Comprueba que pone **IC-7300** y **Version 1.43**.
2. Baja hasta el final, lee las condiciones, marca que las aceptas y pulsa **Download (2.74MB)**.
3. Guarda el archivo `7300_143.zip`. No hace falta descomprimirlo.

**Guarda una copia para ti** en otro disco o en un pendrive, por si algún día Icom lo retira. Es de Icom: no lo publiques ni lo repartas.

Para saber si una copia es la auténtica, escribe esto en PowerShell, en la carpeta donde esté:

```powershell
Get-FileHash 7300_143.*
```

| Archivo | SHA-256 |
|---|---|
| `7300_143.zip` | `CBD443317BAC73843C4AABA181D2F1694AD4E74F65B52CBC5FC613ADDB3BB0A1` |
| `7300_143.dat` | `4D84A2A6065E3EE93233C4B2381E6EE2C8079ED9CB6A4E6314DD8E73A5C81B3D` |

La del `.dat` es la que cuenta: es el firmware en sí.

## 2. Preparar los archivos
Hay dos formas y el resultado es el mismo. La fácil es el **instalador**.

### Con el instalador
1. Descarga el ZIP de LINCE más reciente de la [página de versiones](https://github.com/EA2OY/LINCE-7300/releases) y descomprímelo entero en una carpeta.
2. Haz doble clic en `Instalar.cmd`. Si Windows avisa de que no reconoce el programa: «Más información» y «Ejecutar de todas formas».
3. Lee el aviso y escribe `ACEPTO`.

Busca el ZIP de Icom en Descargas, comprueba que es el auténtico y le añade LINCE. Si lo tienes en otro sitio, arrástralo encima de
`Instalar.cmd`. Al terminar abre la carpeta `TARJETA-SD`, con la carpeta `IC-7300` para la tarjeta. No hace falta Git ni Python.

### Compilar en el PC
`mod.dat` no se puede descargar hecho porque lleva dentro el firmware de Icom. Un script lo prepara en tu ordenador:

1. Instala Git y Python con los enlaces de arriba. Las opciones que vienen marcadas valen.
2. Abre PowerShell (menú Inicio, escribe `powershell`) y descarga el proyecto:

   ```powershell
   git clone https://github.com/EA2OY/LINCE-7300
   cd LINCE-7300
   ```

3. Compila:

   ```powershell
   powershell -ExecutionPolicy Bypass -File herramientas\compilar.ps1
   ```

El script busca el firmware en tu carpeta de Descargas y comprueba que es el auténtico. Si lo tienes en otro sitio, copia el ZIP o el
`.dat` a la carpeta `firmware` del proyecto. La primera vez descarga unos 300 MB de herramientas; las siguientes tarda unos minutos.

Al terminar pone `Listo` y tendrás la carpeta `work\SD\IC-7300` preparada para la tarjeta. Si algo falla, dice qué falta: corrígelo y
vuelve a lanzarlo.

## 3. Preparar la radio
1. **Tarjeta:** ponla en la radio. Si es nueva, formatéala allí: `MENU > SET > SD Card > Format`. **Formatear borra la tarjeta.**
2. **Copia tus ajustes y memorias:** `MENU > SET > SD Card > Save Setting`, toca `<<New File>>`, `ENT` y `YES`. No te lo saltes: Icom
   avisa de que actualizar puede borrarlos.
3. **Copia al ordenador** todo lo que haya en la SD.
4. **Mira tu versión** en `MENU > SET > Others > Information > Version`, en `Main CPU`:

| Pone | Qué hacer |
|---|---|
| **1.43**, sin nada más | Es la oficial. Sigue en el paso 4 |
| **CFW 1.43…** | Ya tienes LINCE en marcha. Ve a [Poner una versión nueva](#poner-una-versión-nueva) |
| **Menos de 1.43** | Instala antes la oficial 1.43, como se explica debajo |
| **Más de 1.43** | Para aquí. LINCE es solo para la 1.43 y no se ha comprobado que la radio deje bajar de versión |

### Poner la 1.43 oficial
Solo si tu radio lleva una anterior. **El orden es siempre este: primero la 1.43 oficial y después LINCE.**

- **Por qué:** LINCE solo vale para la 1.43. Además, si ya la tienes, al instalar LINCE no se reescribe el programa de arranque de Icom, que es lo único sin
  copia doble (comprobado en el emulador).
- **Cuidado en este paso:** al subir desde una versión anterior, la radio sí podría reescribir ese programa. Es una actualización normal de Icom, pero hazla con
  alimentación estable y no la interrumpas.

1. Descomprime `7300_143.zip` y copia `7300_143.dat` a la carpeta `IC-7300` de la SD.
2. En la radio, `MENU > SET > SD Card > Firmware Update`. Baja hasta el final de los avisos y toca `YES`.
3. Si te ofrece copiar los ajustes, di que sí. Elige `7300_143`.
4. Mantén pulsado `YES` un segundo y **no toques nada** hasta que se reinicie sola.
5. Comprueba la versión: `Main CPU 1.43`, `DSP Program 1.07`, `DSP Data 1.00`, `FPGA 1.13`.
6. Usa la radio un rato y mira que recibe y transmite como siempre. Así, si después algo cambia, sabrás que no venía de aquí.

## 4. Copiar los archivos a la SD
Apaga la radio, pon la SD en el ordenador y copia en su raíz la carpeta `IC-7300` de `TARJETA-SD` (o de `work\SD`, si has compilado). Si la tarjeta ya tiene una, deja que
Windows las junte. Debe quedar así:

```
IC-7300\
   mod.dat
   COCHES.BIN
   DOOM.BIN
   JS8.BIN
   FT8\
      CTY.BIN
   MODS\
      LIST.TXT
      ANTENA.ICM
      APRS.ICM
      ARCHIVOS.ICM
      AUDIOLAB.ICM
      DOOM.ICM
      DXMAP.ICM
      EMULA.ICM
      EMUNEO.ICM
      ESCANER.ICM
      FONIA.ICM
      FT8.ICM
      HELL.ICM
      IMAGEN.ICM
      JS8.ICM
      JTTY.ICM
      JUEGOS.ICM
      LOGBOOK.ICM
      LQ.ICM
      MORSE.ICM
      NAVTEX.ICM
      PANEL_I.ICM
      PANEL_K.ICM
      PANEL_X.ICM
      PANEL_Y.ICM
      RACING.ICM
      RELOJ.ICM
      SELCAL.ICM
      TEXTO.ICM
      WSPR.ICM
      WXFAX.ICM
```

Si vienes de la 0.6, borra `MODS\PANELES.ICM`: ahora son tres apps. No molesta, pero ya no se abre.

Para jugar con EMULA o EMULA NEO, haz una carpeta `ROMS` dentro de `IC-7300` y copia ahí tus juegos.

Expulsa la tarjeta desde Windows antes de sacarla.

## 5. Grabar
1. Pon la SD, enciende y comprueba que la versión es **1.43**, sin `CFW`. Después entra en `MENU > SET > SD Card > Firmware Update`.
2. Baja con `▼` hasta el final de los avisos y toca `YES`. Si ofrece copiar los ajustes, di que sí.
3. Elige **`mod`** (es `mod.dat`), lee el aviso y mantén pulsado `YES` un segundo.
4. **No toques nada y no quites la corriente** hasta que la radio se reinicie sola.
5. Si se han borrado tus ajustes, recupéralos: `MENU > SET > SD Card > Load Setting`, elige tu copia y `ALL`. Después apaga y enciende.
6. Al encender verás **1.43 dev** y, en la pantalla de versión, **CFW 1.43** y algo más detrás. Eso es LINCE en marcha.

Si se va la luz mientras escribe, la radio debe arrancar con el firmware anterior: la marca de cambio se escribe la última.
Está comprobado en el emulador.

## 6. Primera prueba, sin transmitir
1. Mantén pulsado `QUICK`: debe salir la lista de apps.
2. Quita el espectro de la pantalla y cierra los menús: las apps usan la parte de abajo.
3. Abre `CW RTTY PSK OLIVIA`, pon tu idioma en `MENU > IDIOMA / LANGUAGE`, y en `MENU > BANDA` una banda con telegrafía. Mira si sale texto.
4. Vuelve a mantener `QUICK` y toca la misma app para cerrarla.
5. Comprueba que la radio hace lo de siempre: recibir, cambiar de banda, memorias.

## 7. Primera transmisión
1. **Con carga artificial** y la potencia al mínimo.
2. USB, compresor (`COMP`) apagado y filtro de transmisión ancho (`TBW WIDE`).
3. La radio debe ir en hora (`MENU > SET > Time Set`).
4. Abre FT8, toca la lista y luego `MENU`. Pon tu indicativo y tu locator, elige la banda, vuelve y pulsa `CQ`. `PARAR TX` corta.
5. Mira que el ALC apenas se mueva y que al parar la radio vuelve a recibir.
6. Sube la potencia poco a poco. JS8, JTTY, WSPR, SSTV, RTTY, PSK y Olivia transmiten **sin pausas**: no pases de la mitad de la potencia y
   vigila la temperatura.

## Volver al firmware oficial
1. Apaga la radio, con la SD puesta.
2. Enciende y **no sueltes `POWER`** hasta unos 3 segundos después de que salga la pantalla. No esperes más de 30 segundos.
3. La radio se reinicia sola en la oficial. Compruébalo: la versión pone **1.43**, sin `CFW`.
4. **Si sale una versión anterior de LINCE** en vez de la oficial, es que grabaste con LINCE en marcha. Graba `7300_143` desde `Firmware Update`.
5. **Si no hay SD no se reinicia sola:** haz lo mismo, suelta, espera 10 segundos, quita la alimentación y vuelve a encender.

Para volver a LINCE hay que grabar `mod.dat` otra vez, desde la oficial: `POWER` solo sirve para ir de LINCE a la oficial.

Si solo quieres dejar de usar las apps no hace falta nada de esto: saca la SD o borra la carpeta `MODS`.

## Poner una versión nueva
Cada versión publicada lleva su propio `mod.dat`, así que siempre hay que grabar.

- **Conservando la copia oficial (recomendado):** haz todos los pasos.
- **Más rápido:** sáltate el paso 3 y graba con LINCE en marcha. Funciona, pero la copia oficial se pierde. Para volver a tenerla, graba `7300_143` y después `mod`.

1. Prepara los archivos con el instalador nuevo, o con `git pull` y compilando otra vez.
2. Guarda tus ajustes (`Save Setting`).
3. [Vuelve al firmware oficial](#volver-al-firmware-oficial) y comprueba que la versión pone **1.43**, sin `CFW`.
4. Apaga y copia a la SD la carpeta `IC-7300` entera, reemplazando lo que haya. Tus logs e imágenes se quedan.
5. Graba como en el [paso 5](#5-grabar).

## Si algo va mal
| Qué pasa | Qué hacer |
|---|---|
| La lista de apps no sale | Mantén `QUICK` más tiempo. Mira que la SD tenga `IC-7300\MODS\LIST.TXT` |
| En FT8 no salen los países | Copia `CTY.BIN` a la carpeta `IC-7300\FT8` |
| JS8 dice `FALTA JS8.BIN` | Copia `JS8.BIN` a la carpeta `IC-7300`, al lado de `mod.dat` |
| CARRERAS dice que falta `COCHES.BIN` | Cópialo a la carpeta `IC-7300`, al lado de `mod.dat` |
| DOOM dice que falta `DOOM.BIN` | Cópialo a la carpeta `IC-7300`, al lado de `mod.dat` |
| DOOM dice que falta el archivo del juego | Copia un WAD a la carpeta `IC-7300\DOOM` de la SD. Ver [el manual](USO.md#doom) |
| Una app no abre | Las apps de la SD no son de la misma versión que el `mod.dat` **grabado en la radio**. Copia la carpeta `MODS` de esa versión, o graba la nueva como en [Poner una versión nueva](#poner-una-versión-nueva) |
| Se queda en `Mounting SD Card` | Apaga y quita la alimentación 10 segundos. Mete la SD hasta el clic, enciende y espera a que el mensaje se quite antes de abrir menús. Si sigue, prueba con otra SD formateada en la radio |
| La app no se ve | Quita el espectro y cierra los menús |
| La radio hace cosas raras | Vuelve al oficial. Tus ajustes están en la SD (`Load Setting`) |
| No arranca | Quita la alimentación, espera 10 segundos y prueba el gesto de `POWER`. Si tampoco, mira [¿Y si no arranca?](DUDAS.md#antes-de-instalar) |

Más respuestas en las [dudas frecuentes](DUDAS.md).
