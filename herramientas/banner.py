# SPDX-License-Identifier: GPL-3.0-only
"""Hace docs/img/banner.gif con el logo y las capturas de docs/img. Usa Microsoft Edge para dibujar.
    base/venv/Scripts/python herramientas/banner.py CARPETA_TEMPORAL"""
import random, subprocess, sys
from pathlib import Path
from PIL import Image
R = Path(__file__).resolve().parents[1]
T = Path(sys.argv[1]).resolve(); T.mkdir(parents=True, exist_ok=True)
EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
PANT = [("ft8", "FT8 · FT4 · FT2"), ("sstv_tx", "SSTV"), ("wspr", "WSPR"), ("rtty", "RTTY · PSK31"), ("js8_oidas", "JS8"), ("jtty", "JTTY"), ("lista", "APPS EN LA SD")]
random.seed(7300)
def barras(f):
    s = ""
    for i in range(100):
        h = 5 + random.random() * 9 + sum(a * 2.718 ** (-((i - c) / w) ** 2) for c, a, w in ((10, 24, 4), (52, 20, 3), (76, 34, 4))) * (.75 + .4 * random.random())
        s += f'<i style="height:{h:.0f}px"></i>'
    return s
css = """*{margin:0;box-sizing:border-box}body{width:1200px;height:460px;background:radial-gradient(circle at 25% 42%,#16352c 0,#0a1412 38%,#070b0d 75%);
font-family:'Segoe UI';color:#fff;overflow:hidden;position:relative}
.izq{position:absolute;left:0;top:14px;width:560px;text-align:center}.izq img{height:232px;display:block;margin:0 auto}
h1{font:italic 900 88px/84px 'Segoe UI Black';letter-spacing:7px;background:linear-gradient(#ffe2a6,#f7b04a 45%,#d9731a);-webkit-background-clip:text;color:transparent;padding-right:12px}
.n{display:inline-block;margin-top:4px;background:#38e8b0;color:#06221a;font:900 22px/32px 'Segoe UI Black';letter-spacing:5px;border-radius:8px;padding:0 14px 0 19px}
.l{font-weight:600;font-size:23px;margin-top:8px}.e{font-size:16px;color:#8fa9a2}
.p{position:absolute;right:42px;top:30px;width:576px;border:2px solid #f7b04a;border-radius:16px;background:#14191a;padding:10px;box-shadow:0 0 40px #f7b04a33}
.p img{width:100%;display:block;image-rendering:auto;border-radius:5px}.t{position:absolute;right:42px;top:384px;width:576px;text-align:center;font:700 17px 'Segoe UI';letter-spacing:3px;color:#38e8b0}
.b{position:absolute;left:0;bottom:0;width:1200px;height:60px;display:flex;align-items:flex-end;gap:3px}.b i{flex:1;background:#1f7f66;opacity:.75}"""
cuadros = []
for n, (f, t) in enumerate(PANT):
    for k in range(3):
        h = T / "b.html"; o = T / f"b{n}{k}.png"
        h.write_text(f'<meta charset="utf-8"><style>{css}</style><div class="b">{barras(k)}</div><div class="izq"><img src="{(R / "docs/brand/lince_logo.svg").as_uri()}">'
                     f'<h1>LINCE</h1><div class="n">7300</div><div class="l">oído fino para tu IC-7300</div><div class="e">sharp ears for your IC-7300</div></div>'
                     f'<div class="p"><img src="{(R / f"docs/img/{f}.png").as_uri()}"></div><div class="t">{t}</div>', encoding="utf-8")
        subprocess.run([EDGE, "--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1", f"--user-data-dir={T / 'edge'}",
                        "--window-size=1200,460", f"--screenshot={o}", h.as_uri()], check=True, capture_output=True)
        cuadros.append(Image.open(o).convert("RGB").crop((0, 0, 1200, 460)))
q = [c.quantize(160, dither=Image.Dither.NONE) for c in cuadros]
q[0].save(R / "docs/img/banner.gif", save_all=True, append_images=q[1:], duration=850, loop=0, optimize=True)
