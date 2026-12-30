# SPDX-License-Identifier: GPL-2.0-only
"""Los mensajes de LQ contra los vectores oficiales.  base/venv/Scripts/python tests/test_lq.py CARPETA_DE_lq_lib"""
import json, re, subprocess, sys
from pathlib import Path
R = Path(__file__).resolve().parents[1]; W = R / "work/pc"; W.mkdir(parents=True, exist_ok=True); E = W / "test_lq.exe"
subprocess.run([sys.executable, "-m", "ziglang", "cc", "-O1", str(R / "tests/test_lq.c"), str(R / "mods/lq/src/lq_msg.c"), "-o", str(E)], check=True)
V = []
for b in re.split(r"\n-{50,}\n", (Path(sys.argv[1]) / "golden_vectors/golden_vectors.txt").read_text(encoding="utf-8")):
    g = lambda k: (re.search(rf'^{k}:\s+"?(.*?)"?$', b, re.M) or [0, None])[1]
    if g("Input Text") is not None and g(r"Payload \(Hex\)"): V.append((g("Input Text"), g("Canonical Text"), g(r"Payload \(Hex\)").replace(" ", "")))
T = {}                                                   # los cuatro modos: mismo mensaje, y LQ16 con los tonos de LQ8
for b in re.split(r"\n-{50,}\n", (Path(sys.argv[1]) / "golden_vectors/golden_vectors.txt").read_text(encoding="utf-8")):
    if m := re.search(r"^VECTOR ID:\s+(\S+)_(LQ\d+)$", b, re.M): T.setdefault(m[1], {})[m[2]] = re.search(r"^Tones.*?: (.*)$", b, re.M)[1]
igual = sum(t["LQ8"] == t["LQ16"] for t in T.values() if "LQ16" in t); print("LQ16 = LQ8, a mitad de velocidad:", igual, "de", len(T))
if not igual or igual != len(T): print("RESULTADO: FAIL LQ16"); sys.exit(1)
V = sorted(set(V)); print(len(V), "mensajes distintos")
CON = ["YO1YO", "TU2TU", "HB9IPH", "W1AW", "K1JT", "DP0GVN", "HB9IPH/P"]; pre = "".join(f"A {c}\n" for c in CON)
def pasa(q): r = subprocess.run([str(E)], input=(pre + "\n".join(q) + "\n").encode(), capture_output=True).stdout.decode("utf-8").split("\n"); return [x.rstrip("\r") for x in r[len(CON):]]
sin = lambda t: re.sub(r"\s+", " ", re.sub(r"[<>]", "", t)).strip(); mal = 0
for (t, c, h), e, l in zip(V, pasa(["C " + v[0] for v in V]), pasa(["L " + v[2] for v in V])):
    num = re.search(r"<[0-9a-f]{4,6}>", t)                # con el numero escrito a mano: eso aqui no se cifra
    ok1 = num or e == h or (t.count('<') == 3 and e == 'NO');  m = re.match(r"(\S+) (R[+-]\d\d) (\S+)$", sin(c)); c2 = f"{m[1]} {m[3]} {m[2]}" if m else sin(c)
    ok2 = sin(l) == c2 or (num and "..." in l) or (re.search(r"[0-9a-f]{4,6}", c2) and "..." in l) or (h[:1] != "8" and re.sub(r"\b[0-9a-f]{4,6}\b", "", c2).split() == [w for w in sin(l).split() if w in c2.split()])
    if not (ok1 and ok2): mal += 1; print("MAL:", t, "|", c, "|", h, "| cifra", e, "| lee", l)
print("RESULTADO:", "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
