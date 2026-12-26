#!/bin/sh
# uso: compilar_jtty.sh "<orden del compilador de C>" salida.exe   (desde la carpeta del proyecto)
F=base/ic_cfw_apps/third_party/ft8_lib
$1 -O2 -Wall -I $F -I mods/jtty/src tests/test_jtty.c mods/jtty/src/jt_rx.c mods/jtty/src/jt_trama.c $F/fft/kiss_fft.c $F/fft/kiss_fftr.c -o "$2"
