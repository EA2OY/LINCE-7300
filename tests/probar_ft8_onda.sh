#!/bin/sh
# La onda que transmite la app contra la de referencia (Decodium / WSJT-X), en los tres modos.
# uso, desde la carpeta del proyecto: probar_ft8_onda.sh "<compilador de C>" <ejecutable de compilar_ft8_rx.sh> <carpeta temporal>
F=base/ic_cfw_apps/third_party/ft8_lib
$1 -O2 -w -include tests/compat.h -DIC_CFG_QSO=1 -DIC_CFG_TX_TEST=0 -DIC_CFG_TX_CHANNEL=8 -DIC_CFG_DIAG=0 \
  -I base/ic_cfw_apps/sdk/include -I $F -I $F/ft8 -I $F/common -I mods/ft8/src tests/test_ft8_onda.c \
  mods/ft8/src/tx.c mods/ft8/src/coh.c mods/ft8/src/rx_ldpc.c mods/ft8/src/rx_decode.c mods/ft8/src/rx_monitor.c \
  $F/ft8/constants.c $F/ft8/crc.c $F/ft8/encode.c $F/ft8/message.c $F/ft8/text.c $F/fft/kiss_fft.c $F/fft/kiss_fftr.c \
  -o "$3/onda.exe" || exit 1
base/venv/Scripts/python - "$2" "$3" <<'P'
import subprocess, sys, numpy as np
ref, d = sys.argv[1:]
mal = 0
for m in 0, 1, 2:
    subprocess.run([ref, "genera", str(m), "CQ EA2OY IN91", "1500", d + "/ref.s16"], check=True, stderr=subprocess.DEVNULL)
    subprocess.run([d + "/onda.exe", str(m), "CQ EA2OY IN91", d + "/app.s16"], check=True)
    x, b = (np.fromfile(f"{d}/{n}.s16", "<i2").astype(float) for n in ("ref", "app"))
    N = len(x) + len(b)
    X = np.fft.fft(x, N)
    X[N // 2:] = 0
    r = abs(np.fft.ifft(np.fft.fft(b, N) * np.conj(X))).max() * 2 / np.sqrt((x ** 2).sum() * (b ** 2).sum())
    mal += r < 0.999 or abs(b).max() > 32000
    print(("FT8", "FT4", "FT2")[m], f"parecido {r:.4f}  pico {abs(b).max():.0f}")
print("FAIL" if mal else "PASS")
sys.exit(mal > 0)
P
