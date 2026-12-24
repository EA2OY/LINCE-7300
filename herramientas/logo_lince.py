# SPDX-License-Identifier: GPL-3.0-only
"""Dibuja el logo de LINCE (docs/brand/lince_logo.svg y lince_icono.svg). Dibujo propio, hecho con poligonos.
Los pinceles de las orejas son dos antenas. Uso: python herramientas/logo_lince.py"""
from pathlib import Path
D = Path(__file__).resolve().parents[1] / "docs/brand"
C = 130


def pol(p, color, lado=0):
    """lado 0: media cara reflejada en las dos mitades; 1 derecha; -1 izquierda."""
    s = ""
    for k in ((1, -1) if lado == 0 else (lado,)):
        s += f'<polygon points="{" ".join(f"{C + k * x:g},{y:g}" for x, y in p)}" fill="{color}"/>'
    return s


cabeza = [(0, 72), (26, 67), (42, 50), (76, 6), (84, 62), (90, 100), (110, 142), (90, 141), (98, 174), (75, 167), (70, 204),
          (48, 184), (30, 206), (0, 216)]
def lince(ondas=True):
    s = pol([(71, 14), (92, -34), (81, 20)], "#9a5522")                                     # pinceles
    if ondas:
        for k in (1, -1):
            for r, o in ((15, 1), (27, .7), (39, .4)):
                x, y = C + k * 92, -34
                s += (f'<path d="M{x + k * r * .26:g},{y - r * .97:g} A{r},{r} 0 0 {1 if k > 0 else 0} {x + k * r * .97:g},{y + r * .26:g}" '
                      f'fill="none" stroke="#38e8b0" stroke-width="5" stroke-linecap="round" opacity="{o}"/>')
    s += pol(cabeza, "#e8952f", 1) + pol(cabeza, "#f7b04a", -1)
    s += pol([(50, 55), (72, 24), (77, 66)], "#5a2c10")                                     # oreja por dentro
    s += pol([(84, 62), (90, 100), (110, 142), (90, 141), (98, 174), (75, 167), (70, 204), (48, 184), (58, 150), (72, 112)], "#c96a1c", 1)
    s += pol([(84, 62), (90, 100), (110, 142), (90, 141), (98, 174), (75, 167), (70, 204), (48, 184), (58, 150), (72, 112)], "#de8328", -1)
    s += pol([(48, 184), (58, 150), (40, 158), (30, 206)], "#fff0d2")                       # barbas
    s += pol([(66, 152), (90, 157), (69, 163)], "#2a160a") + pol([(66, 128), (92, 128), (72, 137)], "#2a160a")
    s += pol([(0, 78), (6, 76), (3, 106), (0, 110)], "#6b3410") + pol([(15, 75), (23, 73), (15, 101)], "#6b3410")
    s += pol([(34, 70), (43, 63), (32, 92)], "#6b3410")
    s += pol([(10, 124), (30, 101), (64, 97), (52, 121), (28, 130)], "#1c120a")              # ojos
    s += pol([(18, 121), (33, 106), (56, 102), (47, 118), (29, 125)], "#38e8b0")
    s += pol([(37, 104), (41, 113), (37, 123), (33, 113)], "#08130f")
    s += pol([(0, 134), (13, 136), (37, 152), (32, 182), (14, 196), (0, 200)], "#fff0d2")    # hocico
    s += pol([(0, 146), (17, 146), (8, 160), (0, 166)], "#4a2412")
    s += f'<path d="M{C - 20},181 Q{C - 6},184 {C},172 Q{C + 6},184 {C + 20},181" fill="none" stroke="#4a2412" stroke-width="4" stroke-linecap="round"/>'
    for x, y in ((22, 164), (28, 171), (19, 173)):
        s += "".join(f'<circle cx="{C + k * x}" cy="{y}" r="1.8" fill="#4a2412"/>' for k in (1, -1))
    return s


if __name__ == "__main__":
    D.mkdir(parents=True, exist_ok=True)
    cab = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="{}" role="img" aria-label="LINCE 7300">'
    (D / "lince_logo.svg").write_text(cab.format("-10 -80 280 302") + lince() + "</svg>\n", encoding="utf-8")
    (D / "lince_icono.svg").write_text(cab.format("5 -40 250 262") + lince(False) + "</svg>\n", encoding="utf-8")
