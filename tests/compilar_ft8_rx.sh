#!/bin/sh
# uso: compilar_ft8_rx.sh "<orden del compilador de C>" salida.exe   (desde la carpeta del proyecto)
F=base/ic_cfw_apps/third_party/ft8_lib
$1 -O2 -w -include tests/compat.h -I $F -I $F/ft8 -I $F/common -I tests/pc tests/test_ft8_rx.c \
  mods/ft8/src/snr.c mods/ft8/src/coh.c mods/ft8/src/rx_ldpc.c mods/ft8/src/rx_decode.c mods/ft8/src/rx_monitor.c \
  $F/ft8/constants.c $F/ft8/crc.c $F/ft8/encode.c $F/ft8/ldpc.c $F/ft8/message.c $F/ft8/text.c \
  $F/fft/kiss_fft.c $F/fft/kiss_fftr.c -o "$2"
