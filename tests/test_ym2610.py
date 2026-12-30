# SPDX-License-Identifier: GPL-3.0-only
"""El chip de sonido de EMULA NEO.  base/venv/Scripts/python tests/test_ym2610.py"""
import subprocess, sys
from pathlib import Path
R = Path(__file__).resolve().parents[1]; E = R / "work/test_ym2610.exe"
subprocess.run([sys.executable, "-m", "ziglang", "cc", "-O2", "-DNEO=1", "-D_USE_MATH_DEFINES", str(R / "tests/test_ym2610.c"), str(R / "mods/neogeo/src/ym2610.c"), str(R / "mods/emula/src/ym.c"), "-o", str(E)], check=True)
sys.exit(subprocess.run([str(E)]).returncode)
