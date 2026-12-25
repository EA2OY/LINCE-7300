# SPDX-License-Identifier: GPL-3.0-only
"""EA2OY: saca del codigo de JS8Call (GPL-3, (C) 2018 Jordan Sherer KN4CRD) lo que necesita la app JS8:
    python -I herramientas/js8_datos.py CARPETA_DE_JS8CALL
Escribe mods/js8/JS8.BIN (diccionario, va en la SD) y mods/js8/src/js8_tabla.inc (corrector de errores).

JS8.BIN, todo en little endian: "JS8D", version, palabras, palabras por bloque, bloques; por bloque: donde empieza (4 bytes) y
sus 8 primeras letras; por numero de palabra: su puesto en el orden alfabetico (3 bytes); y los bloques: por palabra, cuantas
letras repite de la anterior, cuantas nuevas, esas letras y su numero (3 bytes)."""
import re, struct, sys
from pathlib import Path
R = Path(__file__).resolve().parents[1]; J = Path(sys.argv[1]); POR = 128
ESC = {"n": 10, "\\": 92, '"': 34}


def tabla(archivo, nombre):
    t = (J / archivo).read_text(encoding="utf-8"); t = t[t.index(f"JSC::{nombre}["):]; t = t[:t.index("\n};")]
    o = []
    for s, n, k in re.findall(r'\{\s*"((?:\\.|[^"\\])*)"\s*(?:/\*.*?\*/)?\s*,\s*(\d+)\s*,\s*(\d+)\s*\}', t):
        s = re.sub(r"\\(x[0-9a-fA-F]{2}|.)", lambda m: chr(int(m[1][1:], 16)) if m[1][0] == "x" else chr(ESC[m[1]]), s)
        o.append((s.encode("latin-1"), int(n), int(k)))
    return o


if __name__ == "__main__":
    mapa, lista, pref = tabla("jsc_map.cpp", "map"), tabla("jsc_list.cpp", "list"), tabla("jsc_list.cpp", "prefix")
    N = len(mapa); assert N == len(lista) == 1 << 18 and len(pref) == 103
    assert all(k == i for i, (_, _, k) in enumerate(mapa)) and all(mapa[k][0] == s for s, _, k in lista)
    raras = [s for s, n, _ in mapa if len(s) != n]; print("largos que no cuadran en JS8Call:", raras)
    o = sorted(range(N), key=lambda i: mapa[i][0]); assert len({w for w, _, _ in mapa}) == N
    puesto = [0] * N; dirs, cuerpo = b"", b""; base = 20 + (N // POR) * 12 + N * 3; trozos = []; pos = base
    for b in range(0, N, POR):
        ant, z = b"", b""
        for k in range(b, b + POR):
            w = mapa[o[k]][0]; puesto[o[k]] = k; c = 0
            while c < min(len(w), len(ant)) and w[c] == ant[c]: c += 1
            z += bytes([c, len(w) - c]) + w[c:] + o[k].to_bytes(3, "little"); ant = w
        dirs += struct.pack("<I8s", pos, mapa[o[b]][0][:8]); trozos.append(z); pos += len(z)
    d = b"JS8D" + struct.pack("<4I", 1, N, POR, N // POR) + dirs + b"".join(p.to_bytes(3, "little") for p in puesto) + b"".join(trozos)
    (R / "mods/js8/JS8.BIN").write_bytes(d)
    print("JS8.BIN", len(d), "bytes; bloque mayor", max(map(len, trozos)), "palabra mayor", max(len(w) for w, _, _ in mapa))

    t = (J / "JS8.cpp").read_text(encoding="utf-8")
    g = re.findall(r'"([0-9a-f]{22})"', t[t.index("constexpr auto parity"):]); assert len(g) == 87
    q = t[t.index("M> Nm ="):]; q = q[:q.index("constexpr", 20)] if "constexpr" in q[20:] else q
    nm = [[int(x) for x in b.split(",")][:int(a)] for a, b in re.findall(r"\{(\d+),\s*\{([\d, ]+)\}\}", q)][:87]; assert len(nm) == 87
    # cada fila de paridad es un numero de 87 bits: 21 cifras enteras y los 3 bits altos de la ultima
    s = "/* De JS8Call (GPL-3, (C) 2018 Jordan Sherer KN4CRD), que lo hereda de WSJT-X. Lo escribe herramientas/js8_datos.py */\n"
    s += "static const uint8_t js8_gen[87][11] = {\n" + ",\n".join("{" + ",".join(f"0x{x}" for x in re.findall("..", h)) + "}" for h in g) + " };\n"
    s += "static const uint8_t js8_nr[87] = { " + ",".join(str(len(r)) for r in nm) + " };\n"
    s += "static const uint8_t js8_nm[87][7] = {\n" + ",\n".join("{" + ",".join(map(str, r)) + "}" for r in nm) + " };\n"
    (R / "mods/js8/src/js8_tabla.inc").write_text(s, encoding="ascii", newline="\n"); print("enlaces", sum(map(len, nm)))
