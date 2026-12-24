# Los 40 canales CB en las memorias

`memorias/memorias_cb.py` carga los 40 canales en las memorias de la IC-7300 por el cable USB. **No necesita LINCE** ni ningún firmware
modificado. No transmite, no cambia la potencia y no abre ni cierra bandas.

> **Sin probar con una radio real.** Sí con el firmware 1.43 emulado.

## Antes de empezar
- Instala el controlador USB de Icom y conecta la radio encendida.
- La dirección CI-V debe ser la de fábrica, 94h.
- Prepara Python una vez: `powershell -ExecutionPolicy Bypass -File herramientas\compilar.ps1 -SoloPreparar`

## Cargar
En PowerShell, desde la carpeta del proyecto. `COM5` es un ejemplo; el primer comando dice cuál es el tuyo:

```powershell
base\venv\Scripts\python memorias\memorias_cb.py puertos
```

```powershell
base\venv\Scripts\python memorias\memorias_cb.py cargar --puerto COM5
```

- Primero guarda una copia de las 99 memorias en un archivo `copia_FECHA.json`.
- No pisa ninguna memoria ocupada.
- `--modo FM|AM|USB|LSB` elige el modo (FM si no se dice) y `--desde N`, la primera memoria (1 si no se dice).

## Deshacer
```powershell
base\venv\Scripts\python memorias\memorias_cb.py restaurar --puerto COM5 --copia copia_FECHA.json
```

Comprueba qué está permitido en tu país: transmitir en CB con un equipo de aficionado no suele estarlo.
