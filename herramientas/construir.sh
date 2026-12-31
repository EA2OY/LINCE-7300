#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Compila mod.dat y las apps. Uso: bash herramientas/construir.sh CARPETA_SALIDA app [app...]   (apps: carpetas de mods/)
P="$(cd "$(dirname "$0")/.." && pwd)"; o="$1"; shift
a=(); for m in "$@"; do a+=(--mod "../../mods/$m"); done
cd "$P/base/ic_cfw_apps" || exit 1
# transmisiones de hasta 300 s (WSPR y SSTV): el tope del cargador, 30 s, y el del programa de la radio, 90 s
grep -q "max_ms_at" core/profiles/7300-1.43.toml || git apply "$P/parches/sdk-voz-larga.patch" || exit 1
# sonido propio por el altavoz, sin transmitir (JUEGOS y MORSE)
grep -q "^\[sound\]" core/profiles/7300-1.43.toml || git apply "$P/parches/sdk-sonido.patch" || exit 1
# leer y escribir los puntos de la pantalla: el marco de elegir de JUEGOS
grep -q "ic_gfx_copy" sdk/abi/exports.txt || git apply "$P/parches/sdk-marco.patch" || exit 1
# manejar la radio con sus ordenes CI-V y leer el espectro (PANELES)
grep -q "ic_civ" sdk/abi/exports.txt || git apply "$P/parches/sdk-mando.patch" || exit 1
# leer los medidores de transmision (ANTENA)
grep -q "ic_meter" sdk/abi/exports.txt || git apply "$P/parches/sdk-medidor.patch" || exit 1
# carpetas de la SD, cambiar nombres y las teclas que se tienen pulsadas (ARCHIVOS, los emuladores y los paneles)
grep -q "ic_dir_open" sdk/abi/exports.txt || git apply "$P/parches/sdk-carpetas.patch" || exit 1
# copiar la imagen a la pantalla de cuatro en cuatro puntos (EMULA, DOOM y CARRERAS)
grep -q "by words: games" sdk/src/gfx.c || git apply "$P/parches/sdk-rapida.patch" || exit 1
# hasta 48 apps en la lista, y el titulo de LINCE
grep -q "MAX_MODS 48u" sdk/src/loader.c || git apply "$P/parches/sdk-lista.patch" || exit 1
# teclado, raton, mandos y la tarjeta desde fuera, por CI-V (LINCE-BUS)
[ -f sdk/src/bus.c ] || git apply "$P/parches/sdk-bus.patch" || exit 1
# la hora y la red del ESP32 (LINCE Web), y el titulo de la 0.9
grep -q "ic_red_ask" sdk/abi/exports.txt || git apply "$P/parches/sdk-red.patch" || exit 1
# la fecha y la hora de la radio (RELOJ), y el titulo de la 0.9.1
grep -q "0x94u" sdk/src/tx.c || git apply "$P/parches/sdk-reloj.patch" || exit 1
PATH="$P/base/arm/bin:$PATH" IC_EMULATOR="$(cygpath -m "$P/base/ic705-emulator")" ../venv/Scripts/python -m tools.ic705mod build \
  --dat ../../firmware/7300_143.dat "${a[@]}" --split --sd --out "../../$o"
