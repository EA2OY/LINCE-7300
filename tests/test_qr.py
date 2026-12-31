# SPDX-License-Identifier: GPL-2.0-only
"""Los QR de LINCE WEB, leidos por OpenCV. test_qr.py qr_pc.exe"""
import subprocess, sys
import cv2, numpy as np
malo = 0
for t in ["http://192.168.1.50/", "http://192.168.100.100/", "HOLA", "WIFI:T:WPA;S:LINCE-7300-AP;P:12345678;;", "WIFI:T:WPA;S:LINCE-7300-AP;P:" + "aB3-xYz9" * 7 + ";;", "x" * 78, "y" * 106]:
    f = subprocess.run([sys.argv[1], t], capture_output=True, text=True).stdout.split()
    a = np.array([[0 if c == "#" else 255 for c in l] for l in f], np.uint8)
    a = np.pad(a, 4, constant_values=255).repeat(8, 0).repeat(8, 1)
    r = cv2.QRCodeDetector().detectAndDecode(a)[0]; malo += r != t; print("ok " if r == t else "MAL", len(f), t[:50], "" if r == t else repr(r))
print("RESULTADO:", "FAIL" if malo else "PASS")
