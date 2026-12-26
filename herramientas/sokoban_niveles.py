# SPDX-License-Identifier: GPL-3.0-only
"""EA2OY - Niveles propios de Sokoban: salas al azar, resueltas con un buscador, de menos a mas empujones.
   python sokoban_niveles.py SALIDA.h     los hace
   python sokoban_niveles.py -c ARCHIVO.h comprueba que todos tienen solucion"""
import random, re, sys, time
from collections import deque

def resuelve(suelo, metas, cajas, yo, tope=60000):
    """empujones de la solucion mas corta, o None"""
    muertas = {s for s in suelo if s not in vivas(suelo, metas)}
    def zona(yo, cajas):
        v, p = {yo}, [yo]
        while p:
            x, y = p.pop()
            for d in ((x+1, y), (x-1, y), (x, y+1), (x, y-1)):
                if d in suelo and d not in cajas and d not in v: v.add(d); p.append(d)
        return v
    z = zona(yo, cajas)
    ini = (frozenset(cajas), min(z)); visto = {ini}; cola = deque([(ini[0], z, 0)])
    while cola:
        cs, z, n = cola.popleft()
        if cs == metas: return n
        for x, y in cs:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                a = (x+dx, y+dy)
                if (x-dx, y-dy) in z and a in suelo and a not in cs and a not in muertas:
                    n2 = frozenset((cs - {(x, y)}) | {a}); z2 = zona((x, y), n2); k = (n2, min(z2))
                    if k in visto: continue
                    visto.add(k); cola.append((n2, z2, n+1))
                    if len(visto) > tope: return None
    return None

def vivas(suelo, metas):                                 # casillas desde las que una caja sola aun llega a una meta
    v = set(metas); p = list(metas)
    while p:
        x, y = p.pop()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            a, b = (x+dx, y+dy), (x+2*dx, y+2*dy)
            if a in suelo and b in suelo and a not in v: v.add(a); p.append(a)
    return v

def lee(t):
    s, m, c, yo = set(), set(), set(), None
    for y, f in enumerate(t.split('|')):
        for x, q in enumerate(f):
            if q in ' .$*@': s.add((x, y))
            if q in '.*': m.add((x, y))
            if q in '$*': c.add((x, y))
            if q == '@': yo = (x, y)
    return s, frozenset(m), c, yo

def sala(r, w, h, n):
    t = [['#']*w for _ in range(h)]
    x, y = r.randrange(1, w-1), r.randrange(1, h-1); t[y][x] = ' '; k = 1
    while k < (w-2)*(h-2)*r.uniform(.5, .7):
        dx, dy = r.choice(((1, 0), (-1, 0), (0, 1), (0, -1)))
        if 0 < x+dx < w-1 and 0 < y+dy < h-1:
            x += dx; y += dy
            if t[y][x] == '#': t[y][x] = ' '; k += 1
    libres = [(i, j) for j in range(h) for i in range(w) if t[j][i] == ' ']
    if len(libres) < 2*n+3: return None
    r.shuffle(libres)
    for i, j in libres[:n]: t[j][i] = '.'
    for i, j in libres[n:2*n]: t[j][i] = '$'
    i, j = libres[2*n]; t[j][i] = '@'
    return '|'.join(''.join(f) for f in t)

if sys.argv[1] == '-c':
    ns = [resuelve(*lee(t), 10**6) for t in re.findall(r'"([^"]+)"', open(sys.argv[2]).read())]
    print('empujones:', ns); mal = [i+1 for i, n in enumerate(ns) if not n]
    print('FAIL sin solucion: %s' % mal if mal else 'PASS: %d niveles con solucion' % len(ns)); sys.exit(bool(mal))
r = random.Random(7300); t0 = time.time(); hechos = []
while time.time() - t0 < 50:
    n = r.choice((2, 2, 3, 3, 4)); t = sala(r, r.randrange(7, 11), r.randrange(6, 9), n)
    if not t: continue
    s, m, c, yo = lee(t)
    if not c <= vivas(s, m): continue
    e = resuelve(s, m, c, yo, 6000)
    if e and e >= 5 + 2*n: hechos.append((e, n, t))
hechos.sort(); META = (6, 9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 31, 33, 35, 38, 41, 45, 50, 60); sal = []
for m in META:
    q = [h for h in hechos if h not in sal]
    if q: sal.append(min(q, key=lambda h: (abs(h[0]-m), -h[1])))
sal.sort()
open(sys.argv[1], 'w', newline='\n').write('/* hecho con herramientas/sokoban_niveles.py */\n' + ''.join('"%s",\n' % t for _, _, t in sal))
print(len(hechos), 'salas; niveles:', [(e, n) for e, n, _ in sal])
