# SPDX-License-Identifier: GPL-3.0-only
"""EA2OY: JS8. Las tramas de la app contra las reglas de JS8Call (varicode.cpp y jsc.cpp, GPL-3, KN4CRD), copiadas aqui con sus mismas
expresiones regulares; ida y vuelta; sensibilidad, falsos y lo que emite la app.
    python tests/test_js8.py js8.exe carpeta_temporal [carpeta con las grabaciones de JS8Call pasadas a 8 kHz]"""
import random, re, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
EXE, TMP = sys.argv[1], Path(sys.argv[2]); TMP.mkdir(exist_ok=True); R = Path(__file__).resolve().parents[1]; mal = []
FS = 8000; MODOS = ((1280, 15, .5), (800, 10, .2), (400, 6, .1), (2560, 30, .5))


def debe(c, t):
    print("bien:" if c else "MAL: ", t, flush=True)
    if not c: mal.append(t)


def corre(*a, entra=""): return subprocess.run([EXE, *map(str, a)], input=entra.encode("latin1"), capture_output=True, check=True).stdout.decode("latin1").replace("\r", "").split("\n")[:-1]


# ---- el diccionario ----
d = (R / "mods/js8/JS8.BIN").read_bytes(); _, N, POR, B = struct.unpack("<4I", d[4:20]); NUM, PAL = {}, [None] * N; p = 20 + 12 * B + 3 * N; w = b""
for i in range(N):
    if i % POR == 0: w = b""
    c, m = d[p], d[p + 1]; w = w[:c] + d[p + 2:p + 2 + m]; p += 5 + m; k = int.from_bytes(d[p - 3:p], "little"); NUM[w.decode("latin1")] = k; PAL[k] = w.decode("latin1")
assert p == len(d)
# ---- JS8Call ----
T = (R / "mods/js8/src/texto.c").read_text(encoding="utf-8")
GR = re.findall(r'"([^"]*)"', T[T.index("grupo[54]"):T.index("orden[32]")]); BASE = 37 * 36 * 10 * 27 ** 3
CMD = {" SNR?": 0, "?": 0, " DIT DIT": 1, " HEARING?": 3, " GRID?": 4, ">": 5, " STATUS?": 6, " STATUS": 7, " HEARING": 8, " MSG": 9, " MSG TO:": 10, " QUERY": 11, " QUERY MSGS": 12,
       " QUERY MSGS?": 12, " QUERY CALL": 13, " GRID": 15, " INFO?": 16, " INFO": 17, " FB": 18, " HW CPY?": 19, " SK": 20, " RR": 21, " QSL?": 22, " QSL": 23, " CMD": 24, " SNR": 25, " NO": 26,
       " YES": 27, " 73": 28, " NACK": 2, " ACK": 14, " HEARTBEAT SNR": 29, " AGN?": 30, "  ": 31, " ": 31}
SUMA = {5, 9, 10, 11, 12, 13, 24}; AN = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ /@"; A41 = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-./?"
opt = r"(?P<cmd>\s?(?:AGN[?]|QSL[?]|HW CPY[?]|MSG TO[:]|SNR[?]|INFO[?]|GRID[?]|STATUS[?]|QUERY MSGS[?]|HEARING[?]|(?:(?:STATUS|HEARING|QUERY CALL|QUERY MSGS|QUERY|CMD|MSG|NACK|ACK|73|YES|NO|HEARTBEAT SNR|SNR|QSL|RR|SK|FB|INFO|GRID|DIT DIT)(?=[ ]|$))|[?> ]))?"
num = r"(?P<num>(?<=SNR)\s?[-+]?(?:3[01]|[0-2]?[0-9]))?"
DIR = re.compile(r"^(?P<callsign>[@]?[A-Z0-9/]+)" + opt + num)
HBR = re.compile(r"^\s*(?P<callsign>[@](?:ALLCALL|HB)\s+)?(?P<type>CQ CQ CQ|CQ DX|CQ QRP|CQ CONTEST|CQ FIELD|CQ FD|CQ CQ|CQ|HB|HEARTBEAT(?!\s+SNR))(?:\s(?P<grid>[A-R]{2}[0-9]{2}))?\b")
CQ = ["CQ CQ CQ", "CQ DX", "CQ QRP", "CQ CONTEST", "CQ FIELD", "CQ FD", "CQ CQ", "CQ"]
BAS = re.compile(r"\b([0-9A-Z])?([0-9A-Z])([0-9])([A-Z])?([A-Z])?([A-Z])?([/][P])?\b"); CMP = re.compile(r"(?:[@]?|\b)([A-Z0-9/@][A-Z0-9/]{0,2}[/]?[A-Z0-9/]{0,3}[/]?[A-Z0-9/]{0,3})\b"); AL = re.compile("[0-9][A-Z]|[A-Z][0-9]")
HUFF = dict(zip(re.search(r'HL\[\] = "(.*)";', T)[1].replace('\\"', '"'), re.findall(r'"([01]+)"', T[T.index("HB[44]"):T.index("lee_letras")])))
b_ = lambda v, n: format(v, f"0{n}b")


def valido(c):
    if c in GR: return True, False
    m = BAS.match(c)
    if m and m.end() == len(c): return len(c) > 2 and bool(AL.search(c)), False
    m = CMP.match(c)
    if not m or m.end() != len(c) or len(c) - c.count("/") > 9: return False, False
    v = c[:c.index("/")] not in GR if "/" in c else c[0] == "@" or (len(c) > 2 and bool(AL.search(c)))
    return v, v


def pack28(c):
    if c in GR: return BASE + 1 + GR.index(c), 0
    port = c.endswith("/P"); c = c[:-2] if port else c
    if c.startswith("3DA0"): c = "3D0" + c[4:]
    if c.startswith("3X") and "A" <= c[2:3] <= "Z": c = "Q" + c[2:]
    n, r = len(c), None
    if n < 2 or n > 6: return 0, port
    for q in [c] + {2: [" " + c + "   "], 3: [" " + c + "  ", c + "   "], 4: [" " + c + " ", c + "  "], 5: [" " + c, c + " "]}.get(n, []):
        m = re.search("([0-9A-Z ])([0-9A-Z])([0-9])([A-Z ])([A-Z ])([A-Z ])", q)
        if m: r = m[0]
    if not r: return 0, port
    v = 0
    for ch, k, o in zip(r, (1, 36, 10, 27, 27, 27), (0, 0, 0, 10, 10, 10)): v = v * k + AN.index(ch) - o
    return v, port


def grid(g):
    lon = 180 - 20 * (ord(g[0]) - 65) - 2 * int(g[2]) - 5 * 12.5 / 60; lat = -90 + 10 * (ord(g[1]) - 65) + int(g[3]) + 2.5 * 12.5 / 60
    return (int(lon) + 180) // 2 * 180 + int(lat + 90)


def comp(c, tipo, v, b3=0):
    w = re.sub("[^A-Z0-9 /@]", "", c)
    if len(w) > 3 and w[3] != "/": w = w[:3] + " " + w[3:]
    if len(w) > 7 and w[7] != "/": w = w[:7] + " " + w[7:]
    w = w.ljust(11); x = 0
    for i, ch in enumerate(w[:11]): x = x * (2 if i in (3, 7) else 38 if i else 39) + (int(ch == "/") if i in (3, 7) else AN.index(ch))
    return b_(tipo, 3) + b_(x, 50) + b_(v, 16) + b_(b3, 3)


def jsc(t):
    o, W = [], t.split(" ")
    for i, w in enumerate(W):
        ult, solo = i == len(W) - 1, False
        if not w and not ult: w, solo = " ", True
        while w:
            k = next((q for q in range(min(len(w), 26), 0, -1) if w[:q] in NUM), 0)
            if not k: break
            v = NUM[w[:k]]; w = w[k:]; esp = not w and not solo and not ult
            c = b_((v % 7) << 1 | esp, 5); x = v // 7
            while x: x -= 1; c = b_(x % 9 + 7, 4) + c; x //= 9
            o.append((c, k + esp))
    return o


def llena(pre, pares):
    n = 0
    for c, k in pares:
        if len(pre) + len(c) >= 72: break
        pre += c; n += k
    return pre + "0" + "1" * (71 - len(pre)) if len(pre) < 72 else pre, n


def suma(t):
    c = 0
    for x in t.encode("latin1"):
        c ^= x
        for _ in range(8): c = c >> 1 ^ 0x8408 if c & 1 else c >> 1
    return A41[c // 1681] + A41[c % 1681 // 41] + A41[c % 41]


def tramas(yo, loc, l, modo):
    o, dirig, datos = [], False, False; yoc = yo not in GR and valido(yo)[1]
    l = l.strip(" ")
    if l.startswith((yo + ":", yo + " ")): l = l[len(yo) + 1:].lstrip()
    while l:
        hb = HBR.match(l); m = DIR.match(l); ok = False
        if m and m["cmd"] and m["callsign"] != yo:
            v, tc = valido(m["callsign"]); cmd = m["cmd"]; ok = v and (cmd in CMD or cmd.strip() in CMD)
            a, y = pack28("<....>" if tc else m["callsign"]), pack28("<....>" if yoc else yo); ok = ok and a[0] and y[0]
        if not o and not ok and not hb and yo not in l: l = f"{yo}: {l}"
        if not dirig and not datos and hb:
            v, b3 = grid(hb["grid"]) if hb["grid"] else 32767, 0
            if hb["type"] in CQ: v |= 32768; b3 = CQ.index(hb["type"])
            o.append([comp(yo, 0, v, b3), 0]); l = l[hb.end():]
        elif not dirig and not datos and ok:
            cs = cmd if cmd in CMD else cmd.strip(); n = m["num"]; inum = max(-30, min(31, int(n))) + 31 if n else 0
            if yoc or tc:
                o.append([comp(yo, 1, grid(loc)), 0]); c = CMD[cs]; o.append([comp(m["callsign"], 2, 32410 + ((2 | (c == 29)) << 6 | inum if c in (25, 29) else c)), 0])
            else: o.append([b_(3, 3) + b_(y[0], 28) + b_(a[0], 28) + b_(CMD[cs], 5) + b_(y[1] << 7 | a[1] << 6 | inum, 8), 0])
            dirig, l = True, l[m.end():]
            if (" " in cs or CMD[cs] in SUMA | {15}) and l:
                l = l.lstrip()
                if CMD[cs] in SUMA: l += " " + suma(l)
        else:
            if modo: f, n = llena("", jsc(l))
            else:
                f, n = llena("11", jsc(l)); h = llena("10", [(HUFF[c], 1) for c in l]) if all(c in HUFF for c in l) else ("", 0)
                if h[1] > n: f, n = h
            if not n: return []
            o.append([f, 4 if modo else 0]); datos, l = True, l[n:]
    if o: o[0][1] |= 1; o[-1][1] |= 2
    return o


# ---- 1: tramas identicas y texto de vuelta ----
rng = random.Random(8); PALA = [w for w in PAL[:20000] if re.fullmatch("[A-Z0-9.?/-]+", w)]
def call():
    c = rng.choice(["EA", "K", "3X", "3DA", "VK", "G", "2E", "9A", "", "EA8", "@"]) + str(rng.randrange(10)) + "".join(rng.choice("ABCDEFGHIJKLMNOPQRSTUVWXYZ") for _ in range(rng.randrange(4)))
    return rng.choice([c, c, c, c + "/P", "F/" + c, c + "/QRP", c + "/M", rng.choice(GR[1:]), "VP8/" + c + "/P", "TNX4", "EG90XYZ"])
def frase0(): return "".join(rng.choice([" ", " ", " ", "  ", ""]) + (rng.choice(PALA) if rng.random() < .8 else "".join(rng.choice("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789./-?") for _ in range(rng.randrange(1, 9)))) for _ in range(rng.randrange(0, 9))).strip()
def frase(): return re.sub("^[?>]+", "", frase0())        # "EA1ABC ?X" es la orden SNR?, no texto
def frase1():
    c, f = call(), frase(); o = rng.choice(list(CMD))
    return rng.choice([f, f"{c} {f}", f"{c}{o}", f"{c}{o} {f}", f"{c}{o}{f}", f"{c} SNR {rng.randrange(-40, 40):+03d} {f}", f"{c} SNR {rng.randrange(-9, 33)}", rng.choice(CQ) + " IN91", rng.choice(CQ), "HB IN91", "HEARTBEAT", "@HB HB JN01 " + f, "HB SNR", "CQCQ " + f, f"{c} ?{f}", f"{c}?"]).strip()
for yo in ("EA2OY", "F/EA2OY/P", "EA2OY/P", "EG90ABC", "M0A"):
    for modo in (0, 1):
        L = [re.sub("[^A-Z0-9 ./?@>:-]", "", frase1())[:200] for _ in range(1500)]; L = [x for x in L if x and ":" not in x.replace("MSG TO:", "")]
        sal = corre("cod", modo, yo, "IN91", entra="\n".join(L) + "\n"); dif = []
        for l, s in zip(L, sal):
            q = [(int(x.split()[0], 16), int(x.split()[1])) for x in s.split(",")] if s else []; e = [(int(a, 2), b) for a, b in tramas(yo, "IN91", l, modo)]
            if len(e) > 58: continue
            if q != e: dif.append((l, len(q), len(e), corre("lee", entra="".join(f"{a:018x} {b}\n" for a, b in q)), corre("lee", entra="".join(f"{a:018x} {b}\n" for a, b in e))) if len(dif) < 3 else 0)
        debe(not dif and len(sal) == len(L), f"{yo} modo {modo}: {len(L)} mensajes, {len(dif)} distintos de JS8Call"); [print("   ", x) for x in dif[:3]]
# texto largo de ida y vuelta
for modo in (0, 1):
    L = [re.sub("[^A-Z0-9 ./?-]", "", re.sub(" +", " ", f"EA1ABC {frase()} {frase()}")).strip() for _ in range(300)]; f = 0
    for l, s in zip(L, corre("cod", modo, "EA2OY", "IN91", entra="\n".join(L) + "\n")):
        t = "".join(x.split("|", 1)[1] for x in corre("lee", entra=s.replace(",", "\n") + "\n")); f += re.sub(" +", " ", t).strip() != "EA2OY: " + l
        if f == 1 and re.sub(" +", " ", t).strip() != "EA2OY: " + l: print("   ", l, "|", t)
    debe(not f, f"ida y vuelta, modo {modo}: {len(L) - f} de {len(L)}")
s = corre("sin", "cod", 0, "EA2OY", "IN91", entra="EA1ABC HOLA QUE TAL\n")[0]; t = corre("sin", "lee", entra=s.replace(",", "\n") + "\n"); debe("".join(x[2:] for x in t) == "EA2OY: EA1ABC  HOLA QUE TAL", f"sin diccionario tambien escribe, en modo normal: {t}")

# ---- 2: la onda ----
TR = [x.replace(",", "\n").split("\n")[0] for x in corre("cod", 0, "EA2OY", "IN91", entra="".join(f"EA{i % 9 + 1}A{chr(65 + i % 26)}{chr(65 + i // 26)} SNR {i % 30:02d}\n" for i in range(64)))]
def onda(tr, m, hz, dt=0.0, deriva=0.0):              # hecha aqui, no con el emisor de la app
    n, turno, esp = MODOS[m]; to = np.array([int(c) for c in corre("tonos", m, entra=tr + "\n")[0]]); f = hz + np.repeat(to, n) * FS / n
    f = f + deriva * np.arange(len(f)) / FS; x = np.sin(2 * np.pi * np.cumsum(f) / FS); y = np.zeros(turno * FS + 48000); a = int((3 + esp + dt) * FS); y[a:a + len(x)] = x
    return y
def fichero(y, nom, g=1000): f = TMP / nom; (y * g).clip(-32768, 32767).astype("<i2").tofile(f); return f
def ruido(sem, n): return np.random.default_rng(sem).normal(size=n)
AMP = lambda snr: np.sqrt(2 * 10 ** (snr / 10) * 2500 / (FS / 2))
def curva(a):
    m, snr = a; r = np.random.default_rng(100 * m - snr); fs, q = [], []
    for k in range(8):                                # 4 senales por turno
        y = ruido(int(r.integers(1 << 30)), MODOS[m][1] * FS + 48000)
        for j in range(4):
            tr = TR[(4 * k + j) % 64]; hz = 500 + 500 * j + r.uniform(-30, 30); dt = r.uniform(-.8, .8) if m == 2 else r.uniform(-1.3, 1.3) if m == 1 else r.uniform(-2.2, 2.2); y += AMP(snr) * onda(tr, m, hz, dt); q.append((k, tr, hz, dt))
        fs.append(fichero(y, f"c{m}_{snr}_{k}.s16"))
    o = corre("rxp", m, *fs); [f.unlink() for f in fs]; k, H, falso, ds, dd = -1, 0, 0, [], []
    for l in o:
        if l[0] == "#": k += 1; continue
        c, z = l.split("|")[0].split(), [x for x in q if x[0] == k and x[1] == " ".join(l.split("|")[0].split()[:2])]
        if z and abs(z[0][2] - float(c[2])) < 4: H += 1; ds.append(int(c[3]) - snr); dd.append(abs(int(c[4]) - z[0][3] * 1000))
        else: falso += 1; print("falso", l)
    return m, snr, H / 32, falso, np.mean(ds) if ds else 0, max(dd) if dd else 0
C = [(0, s) for s in (0, -17, -20, -22)] + [(1, s) for s in (0, -15, -18)] + [(2, s) for s in (0, -12, -15)] + [(3, s) for s in (0, -20, -23)]
with ThreadPoolExecutor(6) as ex: res = list(ex.map(curva, C))
for m, s, h, f, ds, dd in res: print(f"  modo {m} a {s:+d} dB: {h * 100:.0f}%, falsos {f}, error de SNR {ds:+.1f} dB, de hora {dd:.0f} ms")
debe(all(h == 1 for m, s, h, *_ in res if s >= (-17, -15, -12, -20)[m]), "se oye todo a -17 (normal), -15 (rapido), -12 (turbo) y -20 (lento)"); debe(all(h > .5 for m, s, h, *_ in res if s == (-20, -18, -15, -23)[m]), "y mas de la mitad 3 dB por debajo"); debe(not sum(r[3] for r in res), "ningun mensaje inventado")
debe(all(abs(r[4]) < 2 and r[5] < 60 for r in res if r[1] > -19), "SNR y hora")
def nada(k): return fichero(ruido(5000 + k, 144000), f"n{k}.s16")
with ThreadPoolExecutor(6) as ex: o = sum(ex.map(lambda b: corre("rx", 0, *[nada(k) for k in range(b * 10, b * 10 + 10)]), range(6)), [])
[f.unlink() for f in TMP.glob("n*.s16")]; inv = [l for l in o if l[0] != "#"]; debe(len(inv) <= 1, f"60 turnos de ruido solo: {len(inv)} inventados {inv}")
# lo que emite la app
for m in range(4):
    f = TMP / f"tx{m}.s16"; corre("tx", m, 1234.0, f, entra=TR[5] + "\n"); x = np.fromfile(f, "<i2").astype(float); n, turno, esp = MODOS[m]
    y = onda(TR[5], m, 1234.0)[int((3 + esp) * FS):][:len(x)]; c = abs(np.sum(x * np.exp(-1j * np.unwrap(np.angle(np.fft.ifft(np.where(np.arange(len(y)) < len(y) // 2, 2, 0) * np.fft.fft(y))))))) * 2 / np.sqrt(np.sum(x * x) * len(x) * 2)
    P = np.abs(np.fft.rfft(x)) ** 2; fr = np.arange(len(P)) * FS / len(x); fu = 10 * np.log10(P[np.abs(fr - 1234 - 3.5 * FS / n) > 12 * FS / n].sum() / P.sum())
    z = np.zeros(turno * FS); z[int(esp * FS):][:len(x)] = x / 16384; l = corre("rx", m, fichero(z + ruido(m, len(z)) * .05, f"r{m}.s16")); (TMP / f"r{m}.s16").unlink(); f.unlink()
    debe(len(x) == 79 * n and c > .99 and fu < -20 and len(l) == 2 and l[1].startswith(TR[5]), f"emisor modo {m}: {len(x) / FS:.2f} s, parecido {c:.4f}, fuera {fu:.0f} dB, {l[1:]}")
if len(sys.argv) > 3:
    n = {f: len(corre("rx", 0 if f.name[0] == "A" else 3, f)) - 1 for f in sorted(Path(sys.argv[3]).glob("*.s16"))}; print("grabaciones de JS8Call:", {f.stem: k for f, k in n.items()})
    debe(sum(n.values()) >= 30, f"{sum(n.values())} mensajes en las grabaciones reales")
print("RESULTADO: js8", "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
