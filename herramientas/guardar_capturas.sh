#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Guarda las capturas de una prueba del emulador en capturas/VERSION/FECHA_PRUEBA, sin pisar nunca las de antes.
#   bash herramientas/guardar_capturas.sh 0.4 ft8_lista menu_ft8 ...      (carpetas de work/prueba)
cd "$(dirname "$0")/.." || exit 1
v=$1; shift
for p in "$@"; do
    ls work/prueba/"$p"/*.png > /dev/null 2>&1 || { echo "sin capturas: $p"; continue; }
    d="capturas/$v/$(date -r "$(ls -t work/prueba/"$p"/*.png | head -1)" +%Y-%m-%d_%H%M%S)_$p"
    mkdir -p "$d" && cp -pn work/prueba/"$p"/*.png "$d"/ && echo "$d: $(ls "$d" | wc -l)"
done
