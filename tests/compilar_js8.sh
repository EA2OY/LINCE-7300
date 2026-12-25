#!/bin/sh
# uso: compilar_js8.sh "<orden del compilador de C>" salida.exe   (desde la carpeta del proyecto)
F=base/ic_cfw_apps/third_party/ft8_lib
$1 -O2 -w -I $F -I base/ic_cfw_apps/sdk/include -I mods/js8/src tests/test_js8.c mods/js8/src/js8.c mods/js8/src/dic.c mods/js8/src/texto.c \
  $F/fft/kiss_fft.c $F/fft/kiss_fftr.c -o "$2"
