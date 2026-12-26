# SPDX-License-Identifier: GPL-3.0-only
"""Une INSTALACION, USO y DUDAS en docs/LINCE-7300-Manual.pdf. Necesita `pip install markdown pymdown-extensions` y Microsoft Edge.
    python herramientas/manual_pdf.py CARPETA_TEMPORAL"""
import re, subprocess, sys
from datetime import date
from pathlib import Path
import markdown
R = Path(__file__).resolve().parents[1]; D = R / "docs"
T = Path(sys.argv[1]).resolve(); T.mkdir(parents=True, exist_ok=True)
EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
WEB = "https://github.com/EA2OY/LINCE-7300/blob/main/docs/"
DOCS = [("INSTALACION", "Instalación"), ("USO", "Manual de las apps"), ("DUDAS", "Dudas frecuentes")]
def ancla(doc, t): return doc + "--" + re.sub(r"[^\w -]", "", t.lower()).strip().replace(" ", "-")
cuerpo, indice = "", ""
for doc, titulo in DOCS:
    s = (D / f"{doc}.md").read_text(encoding="utf-8")
    s = re.sub(r"^# .*$", f"# {titulo}", s, count=1, flags=re.M)
    s = re.sub(r"^((?:> .*\n)+)", r"\1\n", s, flags=re.M)
    s = re.sub(r"([^\n|])\n(\|.*\|\n\|[-: |]+\|)", r"\1\n\n\2", s)
    s = re.sub(r"^(?![-\d|>\s#`])(.+)\n((?:- |1\. ))", r"\1\n\n\2", s, flags=re.M)      # GitHub no pide linea en blanco antes de una lista
    h = markdown.markdown(s, extensions=["tables", "pymdownx.superfences", "sane_lists"], tab_length=2)
    h = re.sub(r"<h([1-3])>(.*?)</h\1>", lambda m: f'<h{m[1]} id="{ancla(doc, re.sub("<.*?>", "", m[2]))}">{m[2]}</h{m[1]}>', h)
    def enlace(m):
        u = m[1]
        if u.startswith("http"): return m[0]
        a, _, f = u.partition("#"); d = a[:-3] if a.endswith(".md") else (doc if not a else "")
        if d in [x for x, _ in DOCS]:
            return f'href="#{ancla(d, f) if f else ancla(d, dict(DOCS)[d])}"'
        return f'href="{WEB.replace("docs/", "") + u[3:] if u.startswith("../") else WEB + u}"'
    h = re.sub(r'href="([^"]+)"', enlace, h)
    cuerpo += f'<section>{h}</section>'
    indice += f'<li><a href="#{ancla(doc, titulo)}"><b>{titulo}</b></a><ul>' + "".join(
        f'<li><a href="#{i}">{t}</a></li>' for i, t in re.findall(r'<h2 id="([^"]+)">(.*?)</h2>', h)) + "</ul></li>"
for a in set(re.findall(r'href="#([^"]+)"', cuerpo + indice)):
    assert f'id="{a}"' in cuerpo, "enlace roto: " + a
css = """@page{size:A4;margin:17mm 16mm}body{font:10.5pt/1.5 'Segoe UI';color:#1c2422}h1{font-size:23pt;color:#b25a10;border-bottom:3px solid #f7b04a;margin:0 0 5mm}
h2{font-size:14.5pt;color:#14614d;margin:6mm 0 2mm;break-after:avoid}h3{font-size:12pt;break-after:avoid}section{break-before:page}a{color:#14715a;text-decoration:none}
code{font:9pt Consolas;background:#eef3f1;padding:1px 4px;border-radius:3px}pre{background:#0f1a17;padding:9px 12px;border-radius:6px;break-inside:avoid;white-space:pre-wrap}pre code{background:none;color:#d8f5ea;padding:0}
table{border-collapse:collapse;width:100%;margin:3mm 0}td,th{border:1px solid #c9d6d2;padding:5px 8px;text-align:left;vertical-align:top}th{background:#e6f1ed}tr{break-inside:avoid}
section img{display:block;width:94mm;margin:3mm auto;border-radius:5px;break-inside:avoid}li{margin:1mm 0}blockquote{margin:3mm 0;border-left:4px solid #d9731a;background:#fff4e2;padding:2mm 4mm}
.portada{height:255mm;text-align:center;box-sizing:border-box;padding-top:26mm}.portada img{height:92mm}.portada h1{font:italic 900 54pt 'Segoe UI Black';border:0;margin:4mm 0 0;color:#d9731a;letter-spacing:4px}
.portada .n{font:900 22pt 'Segoe UI Black';color:#14715a;letter-spacing:8px}.portada .av{margin:16mm 12mm 0;border:2px solid #c0392b;border-radius:8px;padding:4mm}.ind{break-before:page}.ind ul{list-style:none;padding-left:6mm}.ind>ul{padding:0}"""
html = f'''<!doctype html><html lang="es"><meta charset="utf-8"><title>LINCE 7300 - Manual</title><style>{css}</style>
<div class="portada"><img src="brand/lince_logo.svg"><h1>LINCE</h1><div class="n">7300</div><p style="font-size:15pt"><b>oído fino para tu IC-7300</b><br>Manual de instalación y uso</p>
<div class="av"><b>Beta 0.4, probada en un emulador. En una IC-7300 real se probó la 0.3: se instala, arranca y abre las apps. Recibir con antena y transmitir, de momento, solo en un emulador.</b><br>Solo para la IC-7300 original con firmware 1.43. Firmware no oficial, sin relación con Icom.<br><b>Lo instalas por tu cuenta y riesgo, sin garantía de ningún tipo:</b> puede averiar la radio o hacerte perder la garantía. En la medida en que lo permita la ley, ni EA2OY ni los autores de los proyectos en que se basa responden de daños.</div>
<p>EA2OY · {date.today():%d-%m-%Y} · github.com/EA2OY/LINCE-7300</p></div><div class="ind"><h1>Contenido</h1><ul>{indice}</ul></div>{cuerpo}</html>'''
html = re.sub(r'src="(?!file:)([^"]+)"', lambda m: f'src="{(D / m[1]).as_uri()}"', html)     # sin <base>: los enlaces internos llevarian la ruta del PC
(T / "manual.html").write_text(html, encoding="utf-8")
subprocess.run([EDGE, "--headless=new", "--disable-gpu", "--no-pdf-header-footer", f"--user-data-dir={T / 'edge'}",
                f"--print-to-pdf={D / 'LINCE-7300-Manual.pdf'}", (T / "manual.html").as_uri()], check=True, capture_output=True)
