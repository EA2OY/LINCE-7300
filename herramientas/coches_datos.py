# SPDX-License-Identifier: GPL-3.0-only
"""EA2OY - los graficos de CARRERAS, hechos aqui de cero: coches en 3D (trazado de rayos), paisajes, suelo y colores.
    base/venv/Scripts/python herramientas/coches_datos.py [hoja.png]        escribe mods/coches/COCHES.BIN
Todo en little endian. Cabecera: "LCAR", version, bloques; por bloque: donde empieza y cuanto ocupa. Bloque 0: los coches; 1 a 6: las etapas."""
import struct, sys, math
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
R = Path(__file__).resolve().parents[1]
F32 = np.float32
NP = 192                                                 # colores de cada etapa
# ================================================================ coches: distancias a las superficies
def caja(p, c, h, r): q = np.abs(p - np.array(c, F32)) - (np.array(h, F32) - r); return np.linalg.norm(np.maximum(q, 0), axis=-1) + np.minimum(q.max(-1), 0) - r
def cil(p, c, rad, largo, r=.03): d = p - np.array(c, F32); a = np.sqrt(d[..., 1] ** 2 + d[..., 2] ** 2) - rad + r; b = np.abs(d[..., 0]) - largo + r; return np.minimum(np.maximum(a, b), 0) + np.sqrt(np.maximum(a, 0) ** 2 + np.maximum(b, 0) ** 2) - r
def tubo(p, c, rad, largo): d = p - np.array(c, F32); return np.maximum(np.sqrt(d[..., 0] ** 2 + d[..., 1] ** 2) - rad, np.abs(d[..., 2]) - largo)
def suma(a, b, k): h = np.clip(.5 + .5 * (b - a) / k, 0, 1); return b * (1 - h) + a * h - k * h * (1 - h)
def cabina(p, y0, y1, z0, z1, w0, w1, dz, r=.08):        # se estrecha hacia arriba
    t = np.clip((p[..., 1] - y0) / (y1 - y0), 0, 1); q = p.copy(); q[..., 0] = p[..., 0] * (w0 / (w0 + (w1 - w0) * t)); zc = (z0 + z1) / 2; q[..., 2] = zc + (p[..., 2] - zc) * (1 / (1 - dz * t))
    return caja(q, (0, (y0 + y1) / 2, zc), (w0, (y1 - y0) / 2, (z1 - z0) / 2), r) * .62
CARR, CRIS, NEG, MET, ROJO, AMBAR, BLAN, AZUL = range(8)
def ruedas(p, x, z0, z1, r, an=.13): return [(cil(p, (sx * x, r, z), r, an), NEG) for sx in (-1, 1) for z in (z0, z1)] + [(cil(p, (sx * x, r, z), r * .6, an + .012), MET) for sx in (-1, 1) for z in (z0, z1)]
def deportivo(p):
    q = p.copy(); q[..., 1] = p[..., 1]
    b = caja(q, (0, .47, 2.15), (.96, .27, 2.1), .15); b = suma(b, caja(q, (0, .56, 1.0), (.98, .2, .95), .14), .12)
    arco = np.minimum.reduce([cil(p, (s * .95, .34, z), .41, .32) for s in (-1, 1) for z in (.85, 3.45)]); b = np.maximum(b, -arco)
    c = cabina(p, .66, 1.16, .95, 3.0, .76, .58, .42)
    s = [(b, CARR), (np.maximum(c, .0 + caja(p, (0, .9, 1.9), (2, .19, 2), 0)), CRIS), (c + .012, CARR)]
    s += [(caja(p, (0, .985, .33), (.92, .025, .16), .02), CARR), (caja(p, (-.62, .85, .36), (.03, .13, .1), .02), CARR), (caja(p, (.62, .85, .36), (.03, .13, .1), .02), CARR)]
    s += [(caja(p, (0, .62, .06), (.86, .085, .04), .02), NEG), (caja(p, (0, .3, .1), (.8, .08, .1), .03), NEG)]
    s += [(tubo(p, (x, .62, .04), .073, .035), ROJO) for x in (-.72, -.53, .53, .72)] + [(tubo(p, (x, .3, .02), .055, .1), MET) for x in (-.42, -.3, .3, .42)]
    s += [(caja(p, (0, .62, .03), (.23, .06, .025), .01), BLAN)] + [(caja(p, (x, .73, .75 + .17 * k), (.5, .012, .05), .01), NEG) for x in (0,) for k in range(3)]
    s += [(caja(p, (0, .75, 3.3), (.07, .03, 1.2), .01), BLAN), (caja(p, (x, .86, 2.55), (.1, .055, .07), .03), CARR) if 0 else (caja(p, (.95, .8, 2.6), (.1, .055, .07), .03), CARR), (caja(p, (-.95, .8, 2.6), (.1, .055, .07), .03), CARR)]
    return s + ruedas(p, .86, .85, 3.45, .34, .14)
def turismo(p):
    b = caja(p, (0, .6, 2.2), (.88, .32, 2.15), .13); arco = np.minimum.reduce([cil(p, (s * .88, .33, z), .39, .3) for s in (-1, 1) for z in (.85, 3.5)]); b = np.maximum(b, -arco)
    c = cabina(p, .88, 1.45, .55, 3.0, .78, .62, .34)
    s = [(b, CARR), (np.maximum(c, caja(p, (0, 1.14, 1.9), (2, .19, 2.4), 0)), CRIS), (c + .012, CARR), (caja(p, (0, .42, .06), (.86, .09, .07), .03), NEG), (caja(p, (0, .72, .06), (.2, .06, .03), .01), BLAN)]
    s += [(caja(p, (x * .7, .76, .07), (.15, .085, .04), .02), ROJO) for x in (-1, 1)] + [(caja(p, (x * .48, .76, .07), (.06, .085, .04), .02), AMBAR) for x in (-1, 1)] + [(tubo(p, (.5, .3, .05), .045, .1), MET), (caja(p, (.92, 1.0, 2.6), (.09, .06, .06), .03), CARR), (caja(p, (-.92, 1.0, 2.6), (.09, .06, .06), .03), CARR)]
    return s + ruedas(p, .8, .85, 3.5, .32, .12)
def compacto(p):
    b = caja(p, (0, .62, 1.75), (.84, .36, 1.7), .16); arco = np.minimum.reduce([cil(p, (s * .84, .31, z), .37, .3) for s in (-1, 1) for z in (.6, 2.85)]); b = np.maximum(b, -arco)
    c = cabina(p, .9, 1.5, .1, 2.5, .76, .6, .24)
    s = [(b, CARR), (np.maximum(c, caja(p, (0, 1.18, 1.3), (2, .18, 2.4), 0)), CRIS), (c + .012, CARR), (caja(p, (0, .4, .06), (.8, .1, .08), .04), MET), (caja(p, (0, .66, .05), (.24, .06, .03), .01), BLAN), (caja(p, (0, 1.47, .28), (.55, .02, .12), .02), CARR)]
    s += [(caja(p, (x * .72, .86, .09), (.075, .17, .05), .02), ROJO) for x in (-1, 1)] + [(caja(p, (x * .72, .64, .07), (.075, .04, .04), .02), AMBAR) for x in (-1, 1)]
    return s + ruedas(p, .77, .6, 2.85, .31, .11)
def camion(p):
    s = [(caja(p, (0, 1.75, 2.9), (1.18, 1.2, 2.8), .04), BLAN), (caja(p, (0, 1.6, 2.9), (1.2, .22, 2.82), .02), CARR), (caja(p, (0, 1.9, .07), (.02, 1.0, .03), .01), NEG), (caja(p, (0, .52, .1), (1.1, .07, .05), .02), MET), (caja(p, (0, .62, 3), (.7, .12, 2.9), .02), NEG)]
    s += [(caja(p, (x * .95, .66, .06), (.14, .07, .04), .02), ROJO) for x in (-1, 1)] + [(caja(p, (x * .66, .66, .06), (.09, .07, .04), .02), AMBAR) for x in (-1, 1)] + [(caja(p, (x * 1.08, 2.84, .08), (.07, .04, .03), .01), ROJO) for x in (-1, 1)] + [(caja(p, (x * .16, 1.75, .05), (.02, .5, .03), .01), MET) for x in (-1, 1)] + [(caja(p, (0, .7, .05), (.24, .06, .03), .01), BLAN)]
    return s + ruedas(p, .95, 1.0, 4.6, .46, .2)
def furgo(p):
    b = caja(p, (0, 1.05, 2.3), (.95, .78, 2.2), .2); arco = np.minimum.reduce([cil(p, (s * .95, .36, z), .42, .3) for s in (-1, 1) for z in (.85, 3.6)]); b = np.maximum(b, -arco)
    s = [(b, CARR), (caja(p, (0, 1.36, .11), (.7, .23, .04), .06), CRIS), (caja(p, (0, .82, 2.3), (.965, .07, 2.05), .03), BLAN), (caja(p, (0, .45, .08), (.92, .09, .08), .03), MET), (caja(p, (0, .75, .08), (.24, .06, .03), .01), BLAN), (caja(p, (0, 1.88, 2.2), (.6, .02, 1.4), .02), MET)]
    s += [(caja(p, (x * .82, 1.0, .12), (.07, .16, .05), .02), ROJO) for x in (-1, 1)] + [(caja(p, (x * .82, .78, .12), (.07, .05, .05), .02), AMBAR) for x in (-1, 1)]
    return s + ruedas(p, .85, .85, 3.6, .35, .13)
COCHES = [("deportivo", deportivo, (0, 5, 11, 17), 106), ("turismo", turismo, (0, 7, 15), 78), ("compacto", compacto, (0, 7, 15), 74), ("furgo", furgo, (0, 7, 15), 84), ("camion", camion, (0, 7, 15), 104)]
SOL = np.array((-.45, .78, -.45), F32); SOL /= np.linalg.norm(SOL)
def traza(f, giro, ancho_px, dist=5.2, cam=2.35, ss=3):
    """el coche visto desde la camara del juego: el centro de atras, a dist metros"""
    foc = ancho_px * dist / 1.95; W, H = int(ancho_px * 1.5) & ~1, int(ancho_px * 1.35); hy = int(H - foc * cam / (dist - .35)) - 2 if 0 else None
    suelo = foc * cam / dist; H = int(suelo * 1.12 - foc * (cam - 3.1) / dist * 0) ; H = min(H, int(ancho_px * 1.5))
    x = (np.arange(W * ss, dtype=F32) + .5) / ss - W / 2; y = (np.arange(H * ss, dtype=F32) + .5) / ss            # y desde abajo: el pie, 10 % por encima
    X, Y = np.meshgrid(x, y[::-1]); base_px = suelo - ancho_px * .16                 # filas entre el horizonte y el borde de abajo
    d = np.stack([X / foc, (Y - suelo - ancho_px * .16) / foc, np.ones_like(X)], -1); d /= np.linalg.norm(d, axis=-1, keepdims=True)
    g = math.radians(giro); co, se = math.cos(g), math.sin(g); piv = np.array((0, 0, 2.0), F32)
    def alcoche(v, punto=True):
        q = v - (piv if punto else 0); r = np.stack([q[..., 0] * co - q[..., 2] * se, q[..., 1], q[..., 0] * se + q[..., 2] * co], -1); return r + (piv if punto else 0)
    o = alcoche(np.array((0, cam, -dist), F32)[None])[0]; d = alcoche(d, False).astype(F32).reshape(-1, 3)
    t = np.full(len(d), dist * .8, F32); vivo = np.ones(len(d), bool); toca = np.zeros(len(d), bool)
    def campo(p): s = f(p); D = np.stack([a for a, _ in s]); k = D.argmin(0); return D.min(0), np.array([m for _, m in s])[k]
    for _ in range(70):
        i = np.where(vivo)[0]
        if not len(i): break
        e = campo(o + d[i] * t[i, None])[0]; t[i] += e * .9; ok = e < .003; toca[i[ok]] = 1; vivo[i[ok | (t[i] > dist + 9)]] = 0
    i = np.where(toca)[0]; p = o + d[i] * t[i, None]; m = campo(p)[1]; e = .004
    n = np.stack([campo(p + np.array(v, F32) * e)[0] - campo(p - np.array(v, F32) * e)[0] for v in ((1, 0, 0), (0, 1, 0), (0, 0, 1))], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True) + 1e-9
    sol = alcoche(SOL[None], False)[0]; dif = np.clip(n @ sol, 0, 1); som = np.ones(len(p), F32); tt = np.full(len(p), .05, F32)
    for _ in range(14): h = campo(p + n * .02 + sol * tt[:, None])[0]; som = np.minimum(som, np.clip(h * 9 / tt, 0, 1)); tt += np.clip(h, .04, .3)
    oc = np.clip(campo(p + n * .14)[0] / .14, .25, 1); amb = (.42 + .3 * n[:, 1]) * oc
    ref = d[i] - 2 * (d[i] * n).sum(-1, keepdims=True) * n; esp = np.clip(ref @ sol, 0, 1) ** 40 * som; cielo = np.clip(ref[:, 1] * 1.5, 0, 1) ** .8; fr = .12 + .55 * (1 - np.clip(-(d[i] * n).sum(-1), 0, 1)) ** 3
    L = np.clip(amb + .75 * dif * som, 0, 1.15)
    bri = np.array([1, 1.1, .1, .8, .25, .25, .4, .5])[m]; val = L * .74 + (cielo * fr * .55 + esp * .7) * bri
    val = np.where(m == CRIS, .12 + .75 * cielo * (fr + .25) + esp * .8 + .1 * L, val); val = np.where((m == ROJO) | (m == AMBAR), .3 + .45 * L + .3 * esp, val)
    V = np.zeros(len(d), F32); M = np.full(len(d), -1); V[i] = val; M[i] = m
    # la sombra en el suelo
    ys = o[1] / np.maximum(-d[:, 1], 1e-3); ps = o + d * ys[:, None]; en = (~toca) & (d[:, 1] < -1e-3); j = np.where(en)[0]; ds = np.minimum.reduce([caja(ps[j], (0, 0, 2.1), (1.0, .05, 2.15), .02)]); M[j[ds < .1]] = 8
    M = M.reshape(H, ss, W, ss).transpose(0, 2, 1, 3).reshape(H, W, -1); V = V.reshape(H, ss, W, ss).transpose(0, 2, 1, 3).reshape(H, W, -1); out = np.zeros((H, W), np.uint8)
    cu = np.stack([(M == k).sum(-1) for k in range(-1, 9)], -1); solido = cu[..., 1:9].sum(-1) * 2 >= ss * ss; k = cu[..., 1:9].argmax(-1); s = np.where((M == k[..., None]), V, 0).sum(-1) / np.maximum(cu[..., 1:9].max(-1), 1)
    out[solido] = (1 + k * 15 + np.clip(np.round(s * 14), 0, 14).astype(int))[solido]; out[~solido & (cu[..., 9] * 2 >= ss * ss)] = 127
    ys_, xs_ = np.where(out); y0, y1 = ys_.min(), ys_.max() + 1; xm = max(W // 2 - xs_.min(), xs_.max() + 1 - W // 2); out = out[y0:y1, W // 2 - xm:W // 2 + xm]
    pie = H - 1 - int(ancho_px * .16) - y0                          # la fila donde pisa la rueda de atras
    return out, pie
RAMPA = lambda c: np.array([np.array(c) * (.12 + .88 * k / 9) if k < 10 else np.array(c) + (np.array((1, 1, 1)) - np.array(c)) * (k - 9) / 5.5 for k in range(15)])       # de sombra a brillo
CARROC = [(.85, .06, .05), (.10, .30, .85), (.95, .72, .08), (.08, .55, .25), (.80, .82, .86), (.95, .42, .06)]
OTROS = [(.16, .24, .34), (.13, .13, .15), (.62, .65, .70), (.85, .05, .05), (1., .55, .08), (.93, .93, .90), (.10, .25, .70)]
# ================================================================ ruido
rng = np.random.default_rng(7300)
def ruido(h, w, fx, fy, oct=5, gan=.5, s=0):
    """fractal que se repite por los cuatro lados"""
    g = np.random.default_rng(s); T = np.zeros((h, w), F32); a, tot = 1., 0.
    for _ in range(oct):
        fx_, fy_ = max(1, min(fx, w)), max(1, min(fy, h)); r = g.random((fy_, fx_)).astype(F32); X = np.arange(w) * fx_ / w; Y = np.arange(h) * fy_ / h; x0 = X.astype(int); y0 = Y.astype(int); u = X - x0; v = Y - y0; u = u * u * (3 - 2 * u); v = (v * v * (3 - 2 * v))[:, None]
        A = r[np.ix_(y0 % fy_, x0 % fx_)] * (1 - u) + r[np.ix_(y0 % fy_, (x0 + 1) % fx_)] * u; B = r[np.ix_((y0 + 1) % fy_, x0 % fx_)] * (1 - u) + r[np.ix_((y0 + 1) % fy_, (x0 + 1) % fx_)] * u
        T += a * (A * (1 - v) + B * v); tot += a; a *= gan; fx *= 2; fy *= 2
    return T / tot
mez = lambda a, b, t: np.asarray(a, F32) * (1 - np.asarray(t, F32)[..., None]) + np.asarray(b, F32) * np.asarray(t, F32)[..., None]
hexa = lambda s: np.array([int(s[i:i + 2], 16) for i in (0, 2, 4)], F32) / 255
suave = lambda a, b, x: np.clip((x - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((x - a) / (b - a), 0, 1))
# ================================================================ el fondo: 1024 x 112, el horizonte abajo
PW, PH = 1024, 112
def cielo(arr, med, hor, sol=None, nubes=(.5, .72), cn=((1, 1, 1), (.8, .85, .92)), s=1, semi=0):
    y = np.arange(PH, dtype=F32)[:, None] / (PH - 1); t = np.repeat(y, PW, 1); im = np.where((t < .55)[..., None], mez(hexa(arr), hexa(med), t / .55), mez(hexa(med), hexa(hor), (t - .55) / .45))
    if sol:
        x, yy, r, c, halo = sol; X = np.arange(PW)[None]; d = np.hypot(X - x, np.arange(PH)[:, None] - yy); im = mez(im, hexa(halo), np.exp(-d / 60) * .75); im = mez(im, hexa(c), np.clip(r - d + .5, 0, 1))
    n = ruido(PH * 2, PW, 7, 9, 5, .55, s)[:PH]; dens = suave(nubes[0], nubes[1], n) * suave(0, .2, 1.02 - t); luz = np.clip((n - np.roll(n, (3, 4), (0, 1))) * 6 + .6, 0, 1); im = mez(im, mez(np.array(cn[1]), np.array(cn[0]), luz), dens * .92); return im
def sierra(im, alto, base, c_luz, c_som, fx, s, nieve=None, det=.25, sol=1):
    h = ruido(1, PW, fx, 1, 6, .52, s)[0]; h = (h - h.min()) / (h.max() - h.min()); H = PH - base - alto * h; Y = np.arange(PH)[:, None]; den = Y >= H[None]
    n = ruido(PH, PW, 40, 14, 4, .6, s + 50); inc = np.gradient(h) * 60 * sol; luz = np.clip(.5 + inc[None] + (n - .5) * 1.6 + (n - np.roll(n, 3, 1)) * 3, 0, 1); col = mez(hexa(c_som), hexa(c_luz), luz)
    if nieve is not None: q = suave(0, .22, h[None] - (Y - H[None]) / max(alto, 1) * .9 - nieve + (n - .5) * .35); col = mez(col, mez(np.array((.62, .70, .84)), np.array((1, 1, 1)), luz), q)
    im[den] = np.broadcast_to(col, im.shape)[den]; return im
def bruma(im, c, alto, f=.8): t = np.clip(1 - (PH - np.arange(PH)) / alto, 0, 1)[:, None]; return mez(im, hexa(c), np.repeat(t * f, PW, 1))
def arbolado(im, base, c0, c1, s, alto=6):
    h = ruido(1, PW, 90, 1, 4, .7, s)[0] * alto * 1.5 + base; Y = PH - np.arange(PH)[:, None]; den = Y <= h[None]; n = ruido(PH, PW, 200, 30, 3, .6, s + 1); im[den] = mez(hexa(c0), hexa(c1), n)[den]; return im
def ciudad(im):
    g = np.random.default_rng(5)
    for capa, (c, lum) in enumerate((("1a1f3c", .35), ("12152b", .6), ("0a0c18", .95))):
        x = 0
        while x < PW:
            w = int(g.integers(14, 38)); h = int(g.integers(18, 62) * (1.15 - capa * .22)); h = min(h, PH - 4); im[PH - h:, x:x + w] = hexa(c) * (1 + .15 * g.random())
            for yy in range(PH - h + 3, PH - 2, 4 if capa else 3):
                for xx in range(x + 2, min(x + w - 2, PW - 1), 3 + capa // 2):
                    if g.random() < .42: im[yy:yy + 1 + capa // 1 % 2, xx] = np.array([(1, .85, .5), (.7, .85, 1), (1, .6, .35)][g.integers(3)]) * lum
            if g.random() < .3: im[max(0, PH - h - 7):PH - h, (x + w // 2) % PW] = hexa("30365a"); im[max(0, PH - h - 7), (x + w // 2) % PW] = (1, .15, .1)
            x += w + int(g.integers(0, 5))
    return im
# ================================================================ el suelo: 256 x 64
V_, U_ = np.mgrid[0:64, 0:256].astype(F32); XR = (U_ - 127.5) / 100
def carretera(asf, bor, piano=("d02020", "f0f0f0"), linea="f4f4f0", nieve=0):
    n = ruido(64, 256, 128, 32, 2, .7, 11); n2 = ruido(64, 256, 9, 1, 3, .5, 12); im = mez(hexa(asf) * .86, hexa(asf) * 1.14, np.clip(n * .8 + n2 * .35 - .1, 0, 1)); im *= np.where(V_ < 32, 1.045, .955)[..., None]
    a = np.abs(XR); rod = np.exp(-((a % .667 - .333) ** 2 - .02) ** 2 * 900); im *= (1 - .10 * rod)[..., None]
    ln = hexa(linea) * (.86 + .14 * n[..., None]); im = np.where((np.abs(a - .333) < .017)[..., None] & (V_ < 26)[..., None], ln, im); im = np.where((np.abs(a - .925) < .02)[..., None], ln, im)
    p = np.where(((V_ // 16) % 2 == 0)[..., None], hexa(piano[0]), hexa(piano[1])) * (.88 + .24 * n[..., None]); im = np.where(((a > 1.0) & (a < 1.13))[..., None], p, im); return np.where((a >= 1.13)[..., None], bor, im)
def tierra(c0, c1, s, c2=None, fx=48, band=.03):
    n = ruido(64, 256, fx, fx // 4, 4, .6, s); im = mez(hexa(c0), hexa(c1), np.clip(n * 1.6 - .3, 0, 1)); im *= np.where(V_ < 32, 1 + band, 1 - band)[..., None]
    if c2: m = ruido(64, 256, 90, 24, 2, .6, s + 3); im = mez(im, hexa(c2), suave(.70, .77, m) * .85)
    return im
def playa():
    im = tierra("e2c892", "f2deb0", 21); n = ruido(64, 256, 12, 6, 4, .6, 22); m = ruido(64, 256, 30, 20, 4, .6, 23); o = 150 + 14 * n; ag = mez(hexa("1c9fb4"), hexa("56d0d4"), np.clip(m * 1.8 - .4, 0, 1)); ag = mez(ag, np.array((1, 1, 1)), suave(.66, .72, m) * .7)
    im = mez(im, hexa("b89a68"), suave(-16, -2, U_ - o)); im = np.where((U_ > o)[..., None], ag, im); return mez(im, np.array((1, 1, 1)), np.exp(-((U_ - o - 4) / 4) ** 2) * .95)
# ================================================================ lo de los lados, en PIL a 4 veces y reducido
SS = 4
class Lz:
    def __init__(s, w, h): s.w, s.h = w, h; s.im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0)); s.d = ImageDraw.Draw(s.im)
    def c(s, c): return tuple(int(max(0, min(1, v)) * 255) for v in c) + (255,)
    def pol(s, pts, c): s.d.polygon([(x * SS, y * SS) for x, y in pts], fill=s.c(c))
    def el(s, x, y, a, b, c): s.d.ellipse(((x - a) * SS, (y - b) * SS, (x + a) * SS, (y + b) * SS), fill=s.c(c))
    def re(s, x, y, w, h, c): s.d.rectangle((x * SS, y * SS, (x + w) * SS - 1, (y + h) * SS - 1), fill=s.c(c))
    def li(s, pts, w, c): s.d.line([(x * SS, y * SS) for x, y in pts], fill=s.c(c), width=max(1, int(w * SS)), joint="curve")
    def tx(s, x, y, t, tam, c): f = ImageFont.load_default(tam * SS); b = f.getbbox(t); s.d.text((x * SS - (b[0] + b[2]) / 2, y * SS - (b[1] + b[3]) / 2), t, font=f, fill=s.c(c), stroke_width=1, stroke_fill=s.c(c))
    def fin(s):
        a = np.asarray(s.im, F32) / 255; a = a.reshape(s.h, SS, s.w, SS, 4).mean((1, 3)) if 0 else (a.reshape(s.h, SS, s.w, SS, 4) * np.array((1, 1, 1, 1), F32)); al = a[..., 3:].sum((1, 3)); rgb = (a[..., :3] * a[..., 3:]).sum((1, 3)) / np.maximum(al, 1e-6); return np.concatenate([rgb, (al >= SS * SS * .45)], -1)
def copa(z, cx, cy, rx, ry, n, col, g, hoja=2.6, plano=.0):  # una copa hecha de hojas, de atras a delante, con luz
    q = g.normal(size=(n, 3)); q /= np.linalg.norm(q, axis=1, keepdims=True); q *= (g.random(n)[:, None] ** .22); q = q[np.argsort(-q[:, 2])]; luz = np.clip(q @ np.array((-.45, .75, -.45)) * .55 + .5 + g.normal(size=n) * .11, 0, 1)
    for (x, y, _), l in zip(q, luz): r = hoja * (.7 + .6 * g.random()); z.el(cx + x * rx, cy - y * ry, r, r * .7, mez(hexa(col[0]), hexa(col[1]), l) if l < .6 else mez(hexa(col[1]), hexa(col[2]), (l - .6) / .4))
def tronco(z, x0, y0, x1, y1, w0, w1, c0, c1):
    for k in range(6): f = k / 6; z.pol([(x0 - w0 + 2 * w0 * f, y0), (x0 + w0, y0), (x1 + w1, y1), (x1 - w1 + 2 * w1 * f, y1)], mez(hexa(c1), hexa(c0), f))
def arbol(w, h, col, s, tr=("4a3222", "8a6240"), nieve=0):
    z = Lz(w, h); g = np.random.default_rng(s); tronco(z, w / 2, h, w / 2, h * .45, w * .06, w * .035, *tr)
    for x, y, r in ((.5, .30, .30), (.28, .42, .24), (.72, .43, .24), (.4, .22, .22), (.62, .2, .2), (.5, .5, .26)): copa(z, w * x, h * y, w * r, h * r * .78, 260, col, g)
    return z.fin()
def pino(w, h, col, s, nieve=0):
    z = Lz(w, h); g = np.random.default_rng(s); tronco(z, w / 2, h, w / 2, h * .7, w * .055, w * .04, "35251a", "6d4c33"); N = 9
    for k in range(N):
        f = k / (N - 1); y = h * (.90 - .80 * f); r = w * (.47 * (1 - f) + .045); a = h * .17 * (1.1 - .5 * f)
        for j in range(70):
            u = g.uniform(-1, 1); l = np.clip(.45 - .45 * u + g.normal() * .15, 0, 1); x = w / 2 + u * r; yb = y + a * (.25 + .28 * abs(u)) + g.uniform(-1, 1); c = mez(hexa(col[0]), hexa(col[1]), l); z.pol([(w / 2 + u * r * .15, y - a * .75), (x - 2.0, yb - 2), (x, yb + 2), (x + 2.0, yb - 2)], c)
            if nieve and g.random() < .55: z.el(x * .9 + w * .05, yb - a * .3, 2.6, 1.3, mez(np.array((.70, .78, .92)), np.array((1, 1, 1)), l))
    return z.fin()
def palmera(w, h, s, inc=.18):
    z = Lz(w, h); g = np.random.default_rng(s); P = [(w * (.42 + inc * t ** 1.8), h - (h * .70) * t) for t in np.linspace(0, 1, 24)]
    for k in range(23): (x0, y0), (x1, y1) = P[k], P[k + 1]; r = w * (.045 - .018 * k / 23); [z.pol([(x0 - r + 2 * r * f, y0), (x0 + r, y0), (x1 + r * .94, y1), (x1 - r * .94 + 2 * r * f, y1)], mez(hexa("b08a5c"), hexa("5d4226"), f) * (1 if k % 2 else .88)) for f in (0, .3, .6, .8)]
    cx, cy = P[-1]
    for k, an in enumerate(np.array([200, 340, 170, 10, 225, 315, 150, 30, 250, 290, 265])):
        a = math.radians(an); L = w * (.47 + .06 * g.random()); pts = []
        for t in np.linspace(0, 1, 16): pts.append((cx + math.cos(a) * L * t, cy + math.sin(a) * L * .62 * t + h * .20 * t * t))
        for i, (x, y) in enumerate(pts[1:]):
            la = w * .13 * math.sin(math.pi * min(1, (i + 2) / 16) ** .8) + 1; lu = .35 + .5 * (math.sin(a) < 0) + .15 * g.random()
            for sg in (-1, 1): dx = math.cos(a) * la * .5; z.pol([(x - 1.0, y), (x + 1.0, y), (x + dx + sg * la * .25, y + la * (.85 if sg > 0 else .55))], mez(hexa("1c5a24"), hexa("8fcf4a"), np.clip(lu - (.25 if sg > 0 else 0), 0, 1)))
        z.li(pts, .9, hexa("a8c860"))
    for k in range(4): z.el(cx - 4 + 3 * k, cy + 3 + k % 2 * 2, 2.4, 2.6, hexa("7a4a20") * (1 + .25 * (k % 2)))
    return z.fin()
def mata(w, h, col, s, flor=None):
    z = Lz(w, h); g = np.random.default_rng(s)
    for x, r in ((.25, .22), (.75, .22), (.5, .3)): copa(z, w * x, h * (.95 - r * .9), w * r, h * r * 1.45, 160, col, g, 2.2)
    if flor: [z.el(w * g.uniform(.12, .88), h * g.uniform(.35, .85), 1.7, 1.7, hexa(flor) * g.uniform(.85, 1.1)) for _ in range(26)]
    return z.fin()
def roca(w, h, c0, c1, s, nieve=0, alt=1.):
    """una piedra: alturas con ruido y luz"""
    n = ruido(h, w, 4, 4, 5, .55, s); Y, X = np.mgrid[0:h, 0:w].astype(F32); u = (X - w / 2) / (w / 2); per = (1 - np.abs(u) ** 2.4) * (.62 + .5 * ruido(1, w, 5, 1, 4, .5, s + 9)[0]) * alt; den = (h - Y) / h < per; den &= np.abs(u) < .97
    al = n * 10 + np.sqrt(np.clip(per * h - (h - Y), 0, 400)) * 1.7; gy, gx = np.gradient(al); l = np.clip(.52 - gx * .35 + gy * .28, 0, 1); im = mez(hexa(c0), hexa(c1), l)
    if nieve: im = mez(im, np.array((.96, .98, 1)), suave(.0, .5, gy * .5 + (per * h - (h - Y) < h * .2) * .6 - .1))
    return np.concatenate([im, den[..., None]], -1)
def cactus(w, h, s):
    z = Lz(w, h)
    def brazo(p, r):
        for k in range(9): f = k / 8 * 2 - 1; c = mez(hexa("1f5a30"), hexa("7fbf5c"), np.clip(.75 - .6 * f - (.18 if k % 2 else 0), 0, 1)); z.li([(x + f * r * .85, y) for x, y in p], r * .36, c)
        z.el(p[-1][0], p[-1][1], r, r * .9, hexa("5f9f4c"))
    brazo([(w * .25, h * .55), (w * .16, h * .52), (w * .14, h * .30)], w * .07); brazo([(w * .72, h * .66), (w * .84, h * .63), (w * .86, h * .38)], w * .07); brazo([(w * .5, h * .62), (w * .24, h * .57)], w * .055); brazo([(w * .5, h * .70), (w * .78, h * .665)], w * .055); brazo([(w * .5, h), (w * .5, h * .1)], w * .115); return z.fin()
def cartel(w, h, t, fondo, tinta, sub=None, neon=0):
    z = Lz(w, h); a = h * .62
    for x in (.2, .8): z.re(w * x - 2, a - 2, 4, h - a + 2, hexa("55595f")); z.re(w * x - 2, a - 2, 1.4, h - a + 2, hexa("9aa0a8"))
    z.re(0, 0, w, a, hexa("2a2d33") if not neon else hexa("ff40c0")); [z.re(2, 2 + k * (a - 4) / 12, w - 4, (a - 4) / 12 + .3, np.clip(hexa(fondo) * (1.12 - .03 * k), 0, 1)) for k in range(12)]
    z.tx(w / 2, a * (.5 if not sub else .40), t, int(min(a * .5, w * 1.5 / len(t))), hexa(tinta))
    if sub: z.tx(w / 2, a * .78, sub, int(a * .2), hexa(tinta))
    return z.fin()
def flecha(w, h, der):
    z = Lz(w, h); a = h * .66; z.re(w / 2 - 2.5, a, 5, h - a, hexa("6a6e74")); z.re(0, 0, w, a, hexa("f4f4f4")); z.re(2, 2, w - 4, a - 4, hexa("c81818")); s = 1 if der else -1
    for k in (-1, 0, 1): x = w / 2 + k * w * .27; q = s * w * .11; z.pol([(x - q, a * .16), (x + q * .2, a * .16), (x + q * 1.3, a * .5), (x + q * .2, a * .84), (x - q, a * .84), (x + q * .1, a * .5)], hexa("ffffff"))
    return z.fin()
def torre(w, h, noche=0):                                # una torre con su antena: esto es de radioaficionados
    z = Lz(w, h); c0, c1 = hexa("8a929c"), hexa("d8dee6")
    for k in range(11):
        y0, y1 = h * (1 - k * .078), h * (1 - (k + 1) * .078); c = hexa("d03028") if k % 2 else c1; z.li([(w * .46, y0), (w * .46, y1)], 1.6, c); z.li([(w * .54, y0), (w * .54, y1)], 1.6, c * .75); z.li([(w * .46, y0), (w * .54, y1)], .9, c0); z.li([(w * .54, y0), (w * .46, y1)], .9, c0 * .8)
    z.re(w * .49, h * .03, 2, h * .13, c1); z.li([(w * .12, h * .115), (w * .9, h * .085)], 1.8, c1)
    for t, L in ((.02, .11), (.3, .10), (.62, .092), (.97, .085)): x, y = w * (.12 + .78 * t), h * (.115 - .03 * t); z.li([(x - w * .1, y - h * L * .55), (x + w * .1, y + h * L * .55)], 1.2, c0 * 1.1)
    if noche: z.el(w * .5, h * .025, 2.4, 2.4, (1, .2, .15))
    return z.fin()
def sombrilla(w, h):
    z = Lz(w, h); z.li([(w * .5, h * .12), (w * .5, h)], 2.4, hexa("c8b090")); N = 8
    for k in range(N): a0, a1 = [math.pi * (1 - (k + e) / N) for e in (0, 1)]; z.pol([(w / 2, h * .06)] + [(w / 2 + math.cos(a) * w * .48, h * .50 - math.sin(a) * h * .16) for a in np.linspace(a0, a1, 4)], (hexa("f04a3a") if k % 2 else hexa("fff4e0")) * (1.05 - .05 * k))
    z.pol([(w * .08, h), (w * .16, h * .82), (w * .42, h * .9), (w * .40, h)], hexa("3aa0d8")); return z.fin()
def edificio(w, h, s, neon):
    z = Lz(w, h); g = np.random.default_rng(s); f = w * .72; z.re(0, 0, f, h, hexa("20243c")); z.pol([(f, 0), (w, h * .06), (w, h), (f, h)], hexa("12142a"))
    for y in np.arange(5, h - 16, 7):
        for x in np.arange(4, f - 6, 8):
            if g.random() < .62: z.re(x, y, 5, 4, np.array([(1, .87, .55), (.65, .85, 1), (1, .72, .4), (.35, .4, .6)][g.integers(4)]) * g.uniform(.7, 1))
        for x in np.arange(f + 3, w - 4, 6):
            if g.random() < .4: z.re(x, y + 2, 3, 4, np.array((.8, .65, .4)) * g.uniform(.5, .9))
    z.re(4, h - 14, f - 8, 11, hexa(neon) * .35); z.re(4, h - 15, f - 8, 1.8, hexa(neon)); z.re(4, h - 4, f - 8, 1.6, hexa(neon)); z.re(f * .4, 12, f * .22, h * .4, hexa("0a0a14")); z.li([(f * .4, 12), (f * .62, 12), (f * .62, 12 + h * .4), (f * .4, 12 + h * .4), (f * .4, 12)], 1.5, hexa(neon)); [z.re(f * .45, 17 + k * h * .09, f * .12, h * .055, hexa(neon) * .95) for k in range(4)]; return z.fin()
def farola(w, h):
    z = Lz(w, h); z.re(w * .2, h * .06, 3, h * .94, hexa("5a6070")); z.re(w * .2, h * .06, 1, h * .94, hexa("a0a8b8")); z.li([(w * .23, h * .07), (w * .8, h * .04)], 2.4, hexa("7a8090")); z.el(w * .82, h * .055, w * .15, 2.6, (1, .95, .7)); z.el(w * .82, h * .06, w * .09, 1.8, (1, 1, 1)); return z.fin()
def casa(w, h, par, tej, nieve=0):
    z = Lz(w, h); z.re(w * .1, h * .42, w * .8, h * .58, hexa(par)); [z.re(w * .1, h * (.42 + .058 * k), w * .8, .8, hexa(par) * .8) for k in range(10)]; z.pol([(0, h * .46), (w * .5, h * .05), (w, h * .46), (w * .94, h * .5), (w * .5, h * .14), (w * .06, h * .5)], hexa("ffffff") if nieve else hexa(tej)); z.pol([(w * .1, h * .46), (w * .5, h * .13), (w * .9, h * .46)], hexa(par) * .92)
    for x in (.22, .62): z.re(w * x, h * .54, w * .16, h * .17, hexa("f8e8c0")); z.re(w * x + 1, h * .55, w * .16 - 2, h * .15, hexa("ffd070") if nieve else hexa("6aa8d0")); z.re(w * (x + .075), h * .55, 1, h * .15, hexa("f8e8c0"))
    z.re(w * .43, h * .66, w * .14, h * .34, hexa("5a3420")); z.re(w * .43, h * .32, w * .14, h * .11, hexa("f8e8c0")); return z.fin()
def muneco(w, h):
    z = Lz(w, h)
    for y, r in ((.78, .22), (.47, .165), (.23, .115)): [z.el(w / 2 - k * .5, h * y - k * .5, w * r * 1.55 * (1 - k * .11), h * r * (1 - k * .11), mez(hexa("8fa6c8"), np.array((1, 1, 1)), k / 6)) for k in range(7)]
    z.li([(w * .2, h * .38), (w * .02, h * .26)], 1.6, hexa("5a3a20")); z.li([(w * .78, h * .4), (w * .98, h * .3)], 1.6, hexa("5a3a20")); z.el(w * .42, h * .2, 1.5, 1.5, (0, 0, 0)); z.el(w * .58, h * .2, 1.5, 1.5, (0, 0, 0)); z.pol([(w * .5, h * .22), (w * .5, h * .26), (w * .74, h * .25)], hexa("f07818")); z.re(w * .33, h * .32, w * .34, h * .045, hexa("d02828")); z.re(w * .3, h * .11, w * .4, h * .03, hexa("20222a")); z.re(w * .37, 0, w * .26, h * .12, hexa("2c2f3a")); return z.fin()
def barrera(w, h): z = Lz(w, h); z.re(w * .1, h * .4, 3, h * .6, hexa("60646c")); z.re(w * .84, h * .4, 3, h * .6, hexa("60646c")); [z.pol([(w * k / 6, h * .1), (w * (k + 1) / 6, h * .1), (w * (k + 1) / 6, h * .55), (w * k / 6, h * .55)], hexa("e03020") if k % 2 else hexa("f4f4f4")) for k in range(6)]; return z.fin()
def portico(w, h, c):                                    # la salida, los controles y la meta; el rotulo lo escribe la app
    z = Lz(w, h)
    for x in (.012, .962): z.re(w * x, h * .08, w * .026, h * .92, hexa("d8dce4")); z.re(w * (x + .017), h * .08, w * .009, h * .92, hexa("7a808c")); [z.re(w * x, h * (.3 + .09 * k), w * .026, h * .045, hexa(c)) for k in range(8)]
    z.re(0, h * .04, w, h * .22, hexa("20242c")); z.re(0, h * .04, w, h * .02, hexa("e8ecf4")); z.re(0, h * .24, w, h * .02, hexa("e8ecf4")); [z.re(w * k / 24, h * (.045 + .1 * (k % 2)), w / 24, h * .1, hexa("f0f0f0")) for k in list(range(3)) + list(range(21, 24))]; [z.re(w * k / 24, h * (.145 - .1 * (k % 2)), w / 24, h * .1, hexa("101216")) for k in list(range(3)) + list(range(21, 24))]; return z.fin()
OT = ["6a1c08", "d8601c", "ffc040"]; OT2 = ["6a3a08", "d89a20", "ffe870"]; VE = ["12401a", "3c8a30", "a0d850"]; VO = ["0c3420", "2c7040"]
# nombre, tinte de los coches, niebla (fuerza), fondo, suelo izq, suelo der, carretera, cosas: (dibujo, alto en metros)
def etapas():
    com = lambda c, n=0: [(flecha(56, 44, 0), 2.6), (flecha(56, 44, 1), 2.6), (portico(230, 104, c), 6.6)]
    t = tierra("d8bc84", "ecd6a4", 21); im = cielo("1a6fd0", "4fa8ec", "c8ecf8", (760, 26, 9, "ffffe8", "fff6c8"), (.52, .74), s=3); im = sierra(im, 26, 6, "6f9fc4", "4c7eae", 9, 31); im = sierra(im, 15, 3, "5aa07a", "2c6c58", 13, 32); im[PH - 7:, 330:900] = mez(hexa("2f93c8"), hexa("7fd4ec"), ruido(PH, PW, 200, 60, 2, .6, 9)[PH - 7:, 330:900]); im = bruma(im, "d8f0f8", 26, .55)
    yield "COSTA", (1, 1, 1), 1., im, playa(), tierra("5a9a3c", "8cc454", 24, "e4d088"), carretera("74767c", t), com("2080d0") + [(palmera(96, 150, 1), 9.5), (palmera(84, 120, 2, -.12), 7.5), (mata(64, 40, VE, 3, "ff5a8a"), 1.7), (sombrilla(56, 60), 2.6), (cartel(96, 72, "LINCE", "1c4a8c", "ffffff", "7300"), 5.), (torre(70, 170), 15.)]
    t = tierra("c88a50", "e0a868", 41, "9c6034"); im = cielo("3a2a6c", "e0683c", "ffd070", (300, 82, 13, "fff4b0", "ffb040"), (.55, .78), ((1, .75, .5), (.62, .3, .4)), 5); im = sierra(im, 30, 4, "b8583c", "6c2c40", 7, 41, det=.4); m = ruido(1, PW, 11, 1, 1, .5, 43)[0]; Y = PH - np.arange(PH)[:, None]; mes = (Y < np.clip((m - .55) * 260, 0, 34)[None]) & (Y < 32); im[mes] = mez(hexa("6e2c2c"), hexa("d0704a"), ruido(PH, PW, 60, 40, 3, .6, 44))[mes]; im = bruma(im, "f8c080", 30, .7)
    yield "DESIERTO", (1.05, .9, .78), 1.1, im, tierra("b8743c", "dc9c58", 42, "8c5428"), tierra("c07c40", "dc9c58", 45, "8c5428"), carretera("6c6058", t, linea="f8e8c0"), com("c05020") + [(cactus(70, 110, 1), 6.), (roca(100, 62, "6a2c20", "f0a060", 5), 3.6), (mata(56, 34, ["5a4418", "a88838", "e8cc78"], 6), 1.3), (roca(110, 130, "5c2420", "e88c50", 8, 0, 1.1), 15.), (cartel(96, 72, "CQ DX", "e8b020", "201810", "14 MHz"), 5.), (torre(70, 170), 15.)]
    t = tierra("4c8434", "74ac48", 51); im = cielo("2a62b8", "6eaae4", "d8ecf4", None, (.46, .68), s=8); im = sierra(im, 62, 14, "8494a8", "4a5a78", 6, 55, .42); im = sierra(im, 26, 6, "5c8a58", "2c5644", 11, 56); im = arbolado(im, 5, "1c4430", "3c7444", 57); im = bruma(im, "cfe4ee", 30, .5)
    yield "ALPES", (1, 1, 1.02), 1., im, tierra("3f7a2c", "72ae44", 52, "e8e060"), tierra("3f7a2c", "72ae44", 53, "f0f0f0"), carretera("6a6e74", t), com("209050") + [(pino(76, 130, VO, 1), 10.), (pino(64, 100, VO, 2), 7.5), (roca(76, 46, "4c5058", "b8c0c8", 5), 2.3), (casa(110, 84, "a87848", "7a2c20"), 7.), (cartel(96, 72, "SOTA", "f4f4f0", "187038", "10 PTS"), 5.), (torre(70, 170), 15.)]
    t = tierra("7c5a30", "a47c40", 61, "d08028"); im = cielo("5a7ca8", "b8b8b0", "f8e0b0", (520, 60, 10, "fffbe0", "ffe8b0"), (.48, .76), ((1, .96, .88), (.72, .70, .74)), 12); im = sierra(im, 34, 6, "a88868", "6c5c64", 8, 61); im = arbolado(im, 12, "8a3c14", "e09030", 62, 9); im = arbolado(im, 4, "5c2c14", "b86020", 63, 7); im = bruma(im, "f4dcb0", 32, .6)
    yield "OTOÑO", (1.02, .95, .86), 1.35, im, tierra("6c5426", "a08038", 64, "e07820"), tierra("6c5426", "a08038", 65, "f0b030"), carretera("66625e", t), com("b06018") + [(arbol(104, 120, OT, 1), 9.5), (arbol(96, 110, OT2, 2), 8.5), (arbol(80, 126, ["5c1408", "b83018", "f07038"], 3, ("5a5450", "d8d4cc")), 9.5), (mata(60, 36, OT, 6), 1.5), (cartel(96, 72, "73", "6c2018", "ffe8b0", "FT8"), 5.), (torre(70, 170), 15.)]
    t = tierra("2a2c38", "3c404e", 71); im = cielo("05060f", "141338", "5a2c68", (830, 24, 8, "f8f4dc", "5a5aa0"), (.6, .85), ((.35, .25, .5), (.12, .1, .25)), 15); g = np.random.default_rng(3); [im.__setitem__((g.integers(0, 60), g.integers(0, PW)), g.uniform(.4, 1)) for _ in range(260)]; im = ciudad(im)
    yield "CIUDAD", (.72, .74, .95), .9, im, tierra("20222e", "343848", 72), tierra("20222e", "343848", 73), carretera("3c3e4a", t, ("ff30a0", "30d0ff"), "ffffd8"), com("e030a0") + [(edificio(100, 150, 1, "ff40b0"), 17.), (edificio(90, 130, 2, "30e0ff"), 15.), (farola(54, 130), 7.5), (barrera(60, 34), 1.4), (cartel(96, 72, "ON AIR", "2a0a38", "ff70d0", "50 MHz", 1), 5.), (torre(70, 170, 1), 15.)]
    t = tierra("dce6f0", "f8fcff", 81); im = cielo("4a78b0", "a4c4e0", "f0f4f8", None, (.42, .7), s=18); im = sierra(im, 58, 12, "9aaac4", "6478a0", 7, 81, .12); im = sierra(im, 24, 6, "c8d8ea", "8ca4c8", 10, 82, .1); im = arbolado(im, 4, "3c5c6c", "a8c0d0", 83); im = bruma(im, "eef4fa", 34, .65)
    yield "NIEVE", (.96, 1, 1.08), 1.45, im, tierra("c8d8ec", "f8fcff", 84), tierra("c8d8ec", "f8fcff", 85), carretera("7c8490", t), com("3060b0") + [(pino(76, 130, ["143c34", "2c6450"], 11, 1), 10.), (pino(64, 100, ["143c34", "2c6450"], 12, 1), 7.5), (roca(76, 46, "5c6878", "b8c4d4", 5, 1), 2.3), (casa(110, 84, "8c5c38", "ffffff", 1), 7.), (muneco(40, 56), 2.2), (torre(70, 170), 15.)]
# ================================================================ colores
NIEB = np.array([0, .09, .19, .31, .44, .58, .72, .85], F32)
def paleta(pan, tex, cosas, coch, fog, fuerza):
    g = np.random.default_rng(1); M, P = [], []
    def mete(c, n, w): c = c.reshape(-1, 3); c = c[g.integers(0, len(c), n)] if len(c) > n else c; M.append(c); P.append(np.full(len(c), w, F32))
    mete(pan, 14000, 1.)
    for t in tex: mete(t, 3000, 1.); mete(mez(t, fog, np.full(t.shape[:2], .45, F32)), 1000, 1.)
    for a, _ in cosas: c = a[..., :3][a[..., 3] > 0]; mete(c, 1400, 1.); mete(c * .6 + fog * .4, 500, 1.)
    mete(coch, 9999, 26.); C_ = np.concatenate(M); W = np.concatenate(P); u = lambda c: np.clip(c, 0, 1) * np.array((.9, 1.15, .75), F32); X = u(C_)
    c = X[g.choice(len(X), NP, replace=False, p=W / W.sum())]
    for _ in range(14):
        k = cerca(X, c); n = np.bincount(k, W, NP); s = np.stack([np.bincount(k, W * X[:, j], NP) for j in range(3)], -1); v = n > 0; c[v] = s[v] / n[v, None]
        if (~v).any(): e = ((X - c[k]) ** 2).sum(-1) * W; c[~v] = X[np.argsort(-e)[:(~v).sum()]]
    c = c[np.argsort(c.sum(-1))]; return c.astype(F32), u
def cerca(X, c):
    o = np.empty(len(X), int); cc = (c * c).sum(-1)
    for i in range(0, len(X), 20000): o[i:i + 20000] = (cc - 2 * X[i:i + 20000] @ c.T).argmin(-1)
    return o
BAY = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]], F32) / 16 - .47
def ind(im, c, u, dit=0.): h, w = im.shape[:2]; b = np.tile(BAY, (h // 4 + 1, w // 4 + 1))[:h, :w, None] * dit; return cerca(u(np.clip(im + b, 0, 1)).reshape(-1, 3), c).reshape(h, w).astype(np.uint8)
def medio(a):                                            # mitad de tamano, con transparencia
    h, w = a.shape[0] // 2 * 2, a.shape[1] // 2 * 2; q = a[:h, :w].reshape(h // 2, 2, w // 2, 2, 4); al = q[..., 3:].sum((1, 3)); return np.concatenate([(q[..., :3] * q[..., 3:]).sum((1, 3)) / np.maximum(al, 1e-6), al >= 2], -1)
def al4(b): return b + bytes(-len(b) % 4)
def tejido(im, c, u):                                    # anchos 256, 128, 64, 32; de cada uno, largos 64, 16 y 1
    o = b""
    for k in range(4):
        w = 256 >> k; a = im.reshape(64, w, 1 << k, 3).mean(2)
        for f in (1, 4, 64): o += ind(a.reshape(64 // f, f, w, 3).mean(1), c, u).tobytes()
    return al4(o)
def mitad_ind(a):                                        # coches: el material que mas sale
    h, w = a.shape[0] // 2 * 2, a.shape[1] // 2 * 2; q = a[:h, :w].reshape(h // 2, 2, w // 2, 2).transpose(0, 2, 1, 3).reshape(h // 2, w // 2, 4); s = np.sort(q, -1); v = (q > 0).sum(-1); return np.where(v >= 2, s[..., 2], 0).astype(np.uint8)
def bloque_dibujos(L):                                   # por dibujo y tamano: ancho, alto, pie, donde; luego los puntos
    cab, dat = b"", b""; ini = 8 * sum(len(x) for x in L)
    for mips in L:
        for a, pie in mips: cab += struct.pack("<BBhI", a.shape[1], a.shape[0], pie, ini + len(dat)); dat += al4(a.astype(np.uint8).tobytes())
    return cab + dat
if __name__ == "__main__":
    import time; t0 = time.time(); D = []
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(6) as ex: r = list(ex.map(traza, *zip(*[(f, g, w) for _, f, G, w in COCHES for g in G])))
    L = []
    for a, pie in r: b = mitad_ind(a); c = mitad_ind(b); L.append([(a, pie), (b, pie // 2), (c, pie // 4)])
    D.append(bloque_dibujos(L)); print("coches", len(D[0]), [x[0][0].shape for x in L], round(time.time() - t0))
    hojas = []
    for nom, tinte, fuerza, pan, iz, de, ca, cosas in etapas():
        fog = pan[-3:].mean((0, 1)); ramp = np.clip(np.concatenate([np.stack([RAMPA(c) for c in CARROC]), np.stack([RAMPA(c) for c in OTROS])]) * np.array(tinte), 0, 1).astype(F32)
        if nom == "CIUDAD": ramp[6 + 3] = np.clip(RAMPA((1, .1, .08)) * 1.1, 0, 1)
        c, u = paleta(pan, (iz, de, ca), cosas, ramp, fog, fuerza); rgb = np.clip(c / np.array((.9, 1.15, .75), F32), 0, 1); T = np.minimum(NIEB * fuerza, .93)
        pal = b"".join(struct.pack("<I", int(r_ * 255 + .5) << 16 | int(g_ * 255 + .5) << 8 | int(b_ * 255 + .5)) for r_, g_, b_ in rgb)
        lut = b"".join(cerca(u(rgb * (1 - t) + fog * t), c).astype(np.uint8).tobytes() for t in T); osc = cerca(u(rgb * .52), c).astype(np.uint8).tobytes()
        lco = b""
        for col in range(6):
            for t in T:
                f = np.zeros(128, np.uint8); f[1:16] = cerca(u(ramp[col] * (1 - t) + fog * t), c)
                for m in range(7): f[16 + 15 * m:31 + 15 * m] = cerca(u(ramp[6 + m] * (1 - t) + fog * t), c)
                lco += f.tobytes()
        fr = cerca(u(np.clip(np.stack([np.array((1, .25 + .5 * k / 14, .2 + .5 * k / 14)) for k in range(15)]).astype(F32), 0, 1)), c).astype(np.uint8).tobytes() + b"\0"       # las luces al frenar
        dib = []
        for a, m in cosas:
            q = []
            for k in range(3): q.append((np.where(a[..., 3] > 0, ind(a[..., :3], c, u) + 1, 0), a.shape[0])); a = medio(a)
            dib.append(q)
        assert max(int(x[0].max()) for q in dib for x in q) <= NP
        alt = b"".join(struct.pack("<HH", int(m * 256), a.shape[0]) for a, m in cosas); bd = bloque_dibujos(dib); pi = ind(pan, c, u, .035)
        cab = struct.pack("<I", len(cosas)); partes = [pal, lut, osc, lco, fr, al4(alt), pi.tobytes(), tejido(iz, c, u), tejido(de, c, u), tejido(ca, c, u), bd]; of, o = [], 4 + 4 * len(partes)
        for p in partes: of.append(o); assert len(p) % 4 == 0; o += len(p)
        D.append(cab + struct.pack(f"<{len(of)}I", *of) + b"".join(partes)); print(nom, len(D[-1]), "cosas", len(bd), round(time.time() - t0)); hojas.append((rgb, pi, [ind(x, c, u) for x in (iz, ca, de)], dib, lco))
    o = 12 + 8 * len(D); cab = b"LCAR" + struct.pack("<II", 1, len(D))
    for b in D: cab += struct.pack("<II", o, len(b)); o += len(b)
    (R / "mods/coches/COCHES.BIN").write_bytes(cab + b"".join(D)); print("COCHES.BIN", o)
    if sys.argv[1:]:
        H = Image.new("RGB", (1300, 6 * 330), (90, 0, 90)); y = 0
        for rgb, pi, tx, dib, lco in hojas:
            P = (rgb * 255).astype(np.uint8); H.paste(Image.fromarray(P[pi]), (0, y)); x = 1030
            for t in tx[1:2]: H.paste(Image.fromarray(P[t]), (x, y))
            H.paste(Image.fromarray(P[tx[0]]), (1030, y + 68)); x = 0
            for q in dib: a = q[0][0]; im = np.where((a > 0)[..., None], P[np.maximum(a.astype(int) - 1, 0)], np.array((110, 130, 150))).astype(np.uint8); H.paste(Image.fromarray(im), (x, y + 116)); x += a.shape[1] + 4
            x = 0
            for i, m in enumerate(L[::3] if 0 else [L[0], L[2], L[3], L[4], L[5], L[6], L[9], L[11], L[12]]): a = m[0][0]; F = np.frombuffer(lco, np.uint8).reshape(6, 8, 128)[i % 6, 0]; im = P[F[np.minimum(a, 126)]]; im[a == 0] = (110, 130, 150); im[a == 127] = (50, 60, 70); H.paste(Image.fromarray(im), (x, y + 116 + 90 if x + 0 > 900 else y + 230 - 0)) if 0 else H.paste(Image.fromarray(im), (x, y + 290 - a.shape[0] + 38)); x += a.shape[1] + 6
            y += 330
        H.save(sys.argv[1])
