# LINCE 0.9: qué falta

Hecha el 31-12-2026. **Grabada en la radio de EA2OY: funciona.** La parte de Internet está probada con un ESP32 simulado; falta el detalle con uno de verdad.

## Probar en la radio, con el ESP32
1. Hecho: grabar `mod.dat` y comprobar que la 0.9 funciona.
2. ARCHIVOS, `Puertos LINCE-BUS`: elegir `REMOTE` o `USB`. Abrir LINCE WEB y mirar `ESTADO`.
3. `WIFI`: buscar redes, entrar en una y apagar y encender el ESP32.
4. FT8: ver que la hora se corrige sola y que el reloj de la radio no cambia.
5. DX CLUSTER: dos clusters y dos webs a la vez, una hora. Tocar spots de varias bandas.
6. NAVEGADOR: cuánto tarda una página grande.
7. Frecuencia automática: que el dial queda libre en todas las apps.

## Probar con cuentas de verdad
- LOGBOOK: HamQTH, QRZ y eQSL. Las claves las escribe cada uno en su radio.

## Lo que falta en LINCE Web
- Mandar datos con `POST`: sin eso no se sube a QRZ, ClubLog ni LoTW.
- Más de 64 KB por página, o quitar antes los programas y estilos que la radio no usa.
- Contestar a la radio mientras hace otra cosa, y repetir la última respuesta si la pregunta llega repetida.

## Por saber
- QSONet: no se sabe qué servicio es. Falta su dirección.
- DXFUN (`dxfun.com:8000`) no contestó el día de la prueba. La app deja poner otro cluster.
