# Cambios

## 0.3 beta (25-12-2026)
- **JS8, app nueva:** mensajes escritos con señales muy débiles, compatible con JS8Call. Recibe y transmite a las cuatro velocidades, se
  contesta tocando el mensaje y nunca transmite por su cuenta.
- **Un archivo más en la SD:** `JS8.BIN`, el diccionario, va en la carpeta `IC-7300`, al lado de `mod.dat`. El instalador ya lo copia.
- **Probada en una IC-7300 real (26-12-2026):** se instala, arranca y abre las apps. Falta probar ahí la recepción con antena y la transmisión.

## 0.2 beta (24-12-2026)
- **Español e inglés** en todas las apps. La primera vez pregunta el idioma.
- **Mismo menú en todas:** banda, indicativo, locator, ayuda, idioma y cerrar, en los mismos sitios.
- **Botón de banda:** pone la frecuencia y el modo de la radio, solo al tocarlo.
- **Tu indicativo, una sola vez:** propone el que tengas en la radio y vale para todas las apps.
- **RTTY, PSK31 y PSK63:** recepción y transmisión, con teclado en pantalla.
- **CW con teclado:** escribes y manipula la radio.
- **Lista de modos** en lugar de pasar uno a uno, también en SSTV.
- **FT8:** basta tocar la lista para abrir la pantalla entera, y los ajustes pasan a `MENU > AJUSTES`.

## 0.1.1 beta (24-12-2026)
- **Instalador para Windows:** añade LINCE al firmware que descargas de Icom sin compilar ni instalar nada.
- **Sin indicativo de fábrica:** FT8 traía puesto el de EA2OY y las demás apps lo heredaban. Ahora viene vacío, la app te pide el tuyo antes de
  transmitir y sin él no transmite. Si ya lo compilaste, vuelve a compilar y copia las apps, y revisa tu indicativo en `SET`.
- **Indicativo a medias:** ya no se acepta uno incompleto, como `EA2`. En Olivia se quedaba puesto al salir del teclado.
- **FT8/FT4/FT2:** un `RR73` atrasado ya no abre un contacto nuevo, y no se contesta a un indicativo que aún no se conoce.
- **Guía de instalación** con enlaces a Icom y comprobación del firmware.

## 0.1 beta (diciembre de 2026)
Primera versión pública. **Sin probar en una radio real.**

- **FT8 / FT4 / FT2:** recepción y transmisión, log ADIF y ajuste automático de la hora con las estaciones oídas.
- **SSTV y fax:** 15 modos SSTV en recepción y transmisión, con fotos propias de la SD; fax meteorológico.
- **CW y Olivia:** hasta seis estaciones de CW a la vez; Olivia y Contestia en recepción y transmisión, con teclado en pantalla.
- **WSPR y calibración:** recepción, transmisión y medida del error de frecuencia.
- **NAVTEX:** recepción en 518 y 490 kHz.
- **Transmisiones de hasta 300 segundos:** el cargador original cortaba a los 30 y la radio a los 90.
- **Canales CB:** programa para el PC que los carga por USB.
