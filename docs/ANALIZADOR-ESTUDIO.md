# Analizador de antena: estudio (26-12-2026)
Idea de EA2OY. **Ya está programado: es la app ANTENA** (`mods/antena`; cómo funciona, en `TECNICO.md`). Publicada en la 0.6, que funciona en la radio de EA2OY. Faltan los datos de los pasos 1 y 3 de abajo, que hace su dueño.

## Qué trae la radio de serie
`MENU`, `SWR`. Manual de Icom, páginas 13-2 a 13-4:

- De 3 a 13 barras, separadas 10, 50, 100 o 500 kHz.
- En RTTY y con unos 30 W, que pone el usuario. En la medida de un solo punto pide más de 30 W.
- **A mano:** hay que transmitir y soltar en cada barra. El tiempo de emisión lo decide el dedo.
- Con el acoplador quitado, si se quiere medir la antena sola.
- **Protección:** la que describe el manual mira la temperatura del paso final. Primero baja la potencia (`LMT`) y luego impide transmitir. No dice nada de cortar por ROE alta: eso lo tiene que vigilar la app.

## Qué hay dentro (firmware 1.43, desensamblado)
| Dirección | Qué es |
|---|---|
| `0x203DF194` | Onda directa, sin tratar |
| `0x203DF196` | Onda reflejada, sin tratar |
| `0x203DF19C` | Temperatura del paso final, sin tratar |
| `0x20390272` | Corrección de la reflejada, una por grupo de bandas (HF, 50 y 70 MHz), hecha en fábrica |
| `0x20045138` | Cuenta de la ROE. `0x20045044`, la de la potencia |

La radio calcula `(reflejada - fuga) x corrección / 256 / directa`. La fuga es una parte pequeña de la directa, medida en fábrica (`0x203DEE4E`, ocho octetos por grupo de bandas). Eso es el coeficiente de reflexión, solo su tamaño. Luego lo reduce a 255 pasos para el medidor.
Con la directa en 20 o menos, da siempre 0: es decir, **ROE perfecta aunque no haya potencia**. La app no puede fiarse del medidor en ese caso.

Cuentas hechas con esas mismas funciones y la calibración del emulador (en cada radio será algo distinta):

| Potencia | Directa | Reflejada con ROE 1,5 | Vale para medir |
|---|---|---|---|
| 50 W | 511 | 385 | Sí |
| 10 W, más o menos | 209 | 157 | Sí |
| 1 o 2 W, más o menos | 71 | 53 | Justo: un paso arriba o abajo ya se nota |

La reflejada se lee con casi cuatro veces más detalle que la directa. Por eso se puede bajar de los 30 W de Icom. **Falta comprobarlo en una radio.**

## NanoVNA-H4 Breeze
[ozzysv/NanoVNA-H4-Breeze](https://github.com/ozzysv/NanoVNA-H4-Breeze), GPL-3.0 o posterior según su README. Sirve de guía para las pantallas; el dibujo sería propio.
Un NanoVNA mide tamaño **y fase**, y tiene dos puertos. La 7300 mide solo el tamaño, y en un puerto. Eso decide casi todo:

| Función de Breeze | En la 7300 |
|---|---|
| ROE en una banda, con marcadores | Sí |
| Todas las bandas de un vistazo | Sí |
| Ajuste de antena: mínimo, ancho de banda a 2:1, alargar o acortar | Sí |
| Pérdidas de retorno | Sí. Y la potencia que vuelve |
| Comparar con una medida guardada | Sí, en la SD |
| Resistencia, reactancia, carta de Smith, fase | **No:** falta la fase |
| Largo del cable, TDR | **No:** falta la fase |
| Filtros y respuesta entre dos puertos | **No:** un solo puerto |
| Medidor de bobinas y condensadores | **No** |
| Calibrar con abierto y corto | **No, y no se debe:** es transmitir con todo reflejado |

## Cómo cuidar el paso final
1. **10 W de fábrica.** La app guarda la potencia, la baja, mide y la devuelve. También tras un corte de luz, con una marca en la SD, como la memoria de voz. Se puede subir hasta los 30 W que pide Icom.
2. **Golpes cortos.** Unos 0,3 s por punto y una pausa. Con 21 puntos a 10 W salen unos 63 julios. A mano, 13 barras a 30 W y 2 s son unos 780.
3. **Tanteo primero.** Un punto con la potencia más baja que dé lectura. Si la ROE pasa de 3, avisa y no sube.
4. **Corta sola** si la ROE salta, si no hay directa (cable suelto o sin potencia), si sale `LMT`, si sube la temperatura o si un punto dura de más. Soltar, `EXIT` o el PTT también cortan.
5. **Pocos golpes.** Cada punto mueve el paso de recibir a transmitir. Mejor de 9 a 21 puntos y unirlos con una curva que 100.
6. **Escucha antes** de cada punto. Si hay alguien, lo salta y lo marca.
7. **Avisos:** acoplador puesto (mide el conjunto, no la antena), amplificador conectado (hay que quitarlo) y frecuencia fuera de las bandas de radioaficionado. Avisa, no bloquea.
8. Sin indicativo no emite. Nada sale sin tocar `MEDIR`, y antes enseña bandas, puntos, potencia y tiempo de emisión.

## Pantallas propuestas (español e inglés)
- **BANDA:** curva de ROE con zonas de color, mínimo, ancho a 1,5 y a 2, y dos marcadores que se arrastran.
- **TODAS:** una barra por banda, con su mejor punto. Tocar una la abre.
- **AJUSTE:** número grande, aguja y cuánto alargar o acortar, para trabajar en la antena. Un golpe cada segundo o más, con tope de tiempo.
- **COMPARAR:** la medida de hoy sobre una guardada. Archivos CSV en la SD.
- **DETALLE:** pérdidas de retorno, potencia que vuelve, tensión, corriente y temperatura.

## Pasos
1. **Sonda, sin emitir.** Una pantalla que solo lee directa, reflejada y temperatura mientras el dueño transmite a mano en RTTY con carga artificial: a 5, 10, 30 y 50 W. Dice si las direcciones valen en la radio de verdad y qué potencia mínima sirve.
2. **App completa en el emulador,** con directa y reflejada inventadas. El emulador no tiene transmisor.
3. **Primera emisión,** con carga artificial y 10 W, un solo punto. Después, una banda. La antena, lo último.

## Sin aclarar
- Cuánto tarda la radio en dar una directa estable tras empezar. Lo dice la sonda.
- La temperatura va en `0x203DF19C`; su escala, en la tabla `0x20199B68`. La app para a medio medidor.
- Si la pantalla `SWR` de serie toca algo por su cuenta además de lo que dice el manual.

Fuentes: [manual de la IC-7300](https://www.manualslib.com/manual/1106166/Icom-Ic-7300.html?page=128), páginas 128 a 130 del archivo.
