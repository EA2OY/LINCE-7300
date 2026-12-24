# Instalar LINCE 7300, paso a paso

Para la **IC-7300 original**, no la MK2. Lee el tutorial entero antes de empezar.
**Nadie lo ha probado todavía en una radio real:** todo está comprobado en un emulador. Grabar un firmware no oficial
puede averiar la radio o hacerte perder la garantía.

> **Lo instalas por tu cuenta y riesgo, sin garantía.** Ni EA2OY ni los autores de los proyectos en que se basa responden de averías,
> pérdidas o mal uso. Si no puedes asumirlo, no sigas. [Descargo completo](../AVISOS.md#descargo-de-responsabilidad).

## Lo que hay que entender primero
La radio guarda **dos firmwares**, uno en cada mitad de su memoria. Al actualizar escribe solo la mitad que no está usando
y luego se cambia a ella. Por eso el firmware de Icom sigue dentro después de instalar LINCE, y se puede volver a él.

Hay dos cosas distintas:
- **`mod.dat`**: el firmware 1.43 de Icom con un cargador de apps. Se graba en la radio, una vez.
- **`MODS`**: las apps (`.ICM`). Son archivos de la tarjeta SD. Quitar la tarjeta es quitar las apps.

Los dos tienen que salir de la misma compilación.

## Qué necesitas
- Una tarjeta SD que la radio ya use sin problemas, de 2 GB o más.
- Alimentación estable. No lo hagas con batería justa ni con tormenta.
- Un PC con Windows, unos 3 GB libres e internet.
- El firmware oficial **1.43**, descargado de [la página de Icom](https://www.icomjapan.com/support/firmware_driver/4800/).

## 1. Compilar en el PC
`mod.dat` no se puede descargar hecho porque lleva dentro el firmware de Icom. Un script lo prepara en tu ordenador:

1. Instala [Git](https://git-scm.com/download/win) y [Python 3.14](https://www.python.org/downloads/) de 64 bits.
2. Abre PowerShell y descarga el proyecto:

   ```powershell
   git clone https://github.com/EA2OY/LINCE-7300
   cd LINCE-7300
   ```

3. Dentro de `LINCE-7300`, crea la carpeta `firmware` y deja en ella el firmware de Icom con el nombre `7300_143.dat`.
4. Compila. La primera vez descarga unos 300 MB; las siguientes tarda unos minutos:

   ```powershell
   powershell -ExecutionPolicy Bypass -File herramientas\compilar.ps1
   ```

Al terminar tendrás la carpeta `work\SD\IC-7300` lista para la tarjeta. Si algo falla, el script dice qué falta: corrígelo y
vuelve a lanzarlo.

## 2. Preparar la radio
1. Pon la SD en la radio. Si es nueva, formatéala allí: `MENU > SET > SD Card > Format`. **Formatear borra la tarjeta.**
2. Guarda tus ajustes: `MENU > SET > SD Card > Save Setting`.
3. Copia al ordenador todo lo que haya en la SD.
4. Mira tu versión en `MENU > SET > Others > Information > Version`. Si no es la 1.43, instala primero la oficial 1.43 con las
   instrucciones de Icom y comprueba que la radio va bien. No instales una posterior: las apps son para la 1.43.

## 3. Copiar los archivos a la SD
Apaga la radio, pon la SD en el ordenador y copia en su raíz la carpeta `IC-7300` de `work\SD`. Si la tarjeta ya tiene una, deja que
Windows las junte. Debe quedar así:

```
IC-7300\
   mod.dat
   MODS\
      LIST.TXT
      FT8.ICM
      IMAGEN.ICM
      NAVTEX.ICM
      TEXTO.ICM
      WSPR.ICM
```

Expulsa la tarjeta desde Windows antes de sacarla.

## 4. Grabar
1. Pon la SD, enciende y entra en `MENU > SET > SD Card > Firmware Update`.
2. Lee los avisos, elige `mod.dat` y confirma.
3. **No toques nada y no quites la corriente** hasta que la radio se reinicie sola.

Si se va la luz mientras escribe, la radio debe arrancar con el firmware anterior: la marca de cambio se escribe la última.
Está comprobado en el emulador.

## 5. Primera prueba, sin transmitir
1. Mantén pulsado `QUICK`: debe salir la lista de apps.
2. Quita el espectro de la pantalla y cierra los menús: las apps usan la parte de abajo.
3. Abre `CW / OLIVIA` en una frecuencia con telegrafía y mira si sale texto.
4. Vuelve a mantener `QUICK` y toca la misma app para cerrarla.
5. Comprueba que la radio hace lo de siempre: recibir, cambiar de banda, memorias.

## 6. Primera transmisión
1. **Con carga artificial** y la potencia al mínimo.
2. USB, compresor (`COMP`) apagado y filtro de transmisión ancho (`TBW WIDE`).
3. La radio debe ir en hora (`MENU > SET > Time Set`).
4. Abre FT8, pulsa `SET`, pon tu indicativo y tu locator, y pulsa `CQ`. `STOP TX` corta.
5. Mira que el ALC apenas se mueva y que al parar la radio vuelve a recibir.
6. Sube la potencia poco a poco. WSPR, SSTV y Olivia transmiten **sin pausas**: no pases de la mitad de la potencia y
   vigila la temperatura.

## Volver al firmware oficial
1. Con la SD puesta, enciende y mantén pulsado `POWER` hasta unos 3 segundos después de que salga la pantalla.
2. Suelta. La radio se reinicia sola en la oficial.
3. **Si no hay SD no se reinicia sola:** haz lo mismo, suelta, espera 10 segundos, quita la alimentación y vuelve a encender.

Si solo quieres dejar de usar las apps no hace falta nada de esto: saca la SD o borra la carpeta `MODS`.

## Poner una versión nueva
Actualiza el proyecto con `git pull` y compila otra vez.
- **Si solo cambian las apps** y `mod.dat` es el mismo: copia los `.ICM` nuevos a `IC-7300\MODS`.
- **Si cambia `mod.dat`:** vuelve primero a la oficial y actualiza desde ahí. **No cargues nunca un `mod.dat` con el modificado en
  marcha:** se escribiría encima de tu copia oficial.

## Si algo va mal
| Qué pasa | Qué hacer |
|---|---|
| La lista de apps no sale | Mantén `QUICK` más tiempo. Mira que la SD tenga `IC-7300\MODS\LIST.TXT` |
| Una app no abre | `mod.dat` y `MODS` son de compilaciones distintas: copia los dos otra vez |
| La app no se ve | Quita el espectro y cierra los menús |
| La radio hace cosas raras | Vuelve al oficial. Tus ajustes están en la SD (`Load Setting`) |
| No arranca | Quita la alimentación, espera 10 segundos y prueba el gesto de `POWER` |

Más respuestas en las [dudas frecuentes](DUDAS.md).
