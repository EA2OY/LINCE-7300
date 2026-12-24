# Colaborar en LINCE 7300

*English below.*

## Probar en la radio
Es lo que más ayuda: todavía no lo ha hecho nadie. Sigue la [instalación](docs/INSTALACION.md) y [cuenta qué funciona y qué no](https://github.com/EA2OY/LINCE-7300/issues/new/choose). **La primera transmisión, con carga artificial.**

## Enviar código
1. Haz un fork y crea una rama desde `main`.
2. Compila con `herramientas\compilar.ps1` ([guía técnica](docs/TECNICO.md)).
3. Un cambio por commit, explicando el porqué.
4. En el pull request di qué has probado: en el PC, en el emulador, en la radio o nada.

## Lo que no se admite
- Firmware de Icom o archivos sacados de él (`.dat`, `.ICM`, volcados de memoria).
- Cambios que amplíen o recorten los límites de frecuencia, potencia o protección de la radio.

Los fallos de LINCE se cuentan **aquí**, no en el proyecto de JJ1BBY.

---

# Contributing to LINCE 7300

- **Testing on a real radio helps most.** Follow the install steps in the [README](README.md#-english) and [tell me what works](https://github.com/EA2OY/LINCE-7300/issues/new/choose). First transmission into a dummy load.
- **Code:** branch from `main`, build with `herramientas\compilar.ps1`, one change per commit, and say what you tested.
- **Not accepted:** Icom firmware or anything extracted from it, and changes to the radio's frequency, power or protection limits.
- Please report LINCE faults **here**, not to JJ1BBY's project.

Licence: [GPL v3](LICENSE).
