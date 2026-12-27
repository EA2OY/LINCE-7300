# SPDX-License-Identifier: GPL-3.0-only
"""WXFAX en la radio emulada.
    probar_wxfax.py auto|manual|menus|hora|foto [carpeta] [en]
auto: tono, fase, mapa y parada; el BMP, comparado. manual: mapa empezado a medias, centrado con el dedo y guardado ya centrado.
menus: emisoras, horarios, programados, ajustes, idioma y lo que se guarda. hora: a la hora programada cambia de emisora sola."""
import io, sys
from pathlib import Path
RAIZ = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(RAIZ / "tests"))
caso, out, EN = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else "work/w1"), "en" in sys.argv[3:]
sys.argv = [sys.argv[0], "x", str(RAIZ / "work/prueba/imagen_tmp")]
import imagen_senal as S
from radio_app import Radio, np
from PIL import Image
def isobaras(w=1810, h=1200):                             # un mapa del tiempo inventado, para las fotos de los manuales
    from PIL import ImageDraw, ImageFont
    y, x = np.mgrid[0:h, 0:w]; p = np.full((h, w), 1013.0)
    for cx, cy, a, s in ((420, 380, -34, 330), (1250, 760, 24, 420), (1500, 200, -18, 260), (150, 1000, 14, 300), (820, 1050, -9, 200)): p += a * np.exp(-((x - cx) ** 2 + (y - cy) ** 2) / (2.0 * s * s))
    k = np.floor(p / 4); b = (k != np.roll(k, 1, 0)) | (k != np.roll(k, 1, 1)); g = 255 * (1 - b.astype(float)); q = b | np.roll(b, 1, 0) | np.roll(b, 1, 1); g[q] = 0
    im = Image.fromarray(g.astype("u1")); d = ImageDraw.Draw(im); F = lambda n: ImageFont.load_default(n)
    for i in range(0, w, 300): d.line([(i + 200, 0), (i - 60, h)], fill=150, width=2)
    for i in range(150, h, 260): d.line([(0, i), (w, i + 60)], fill=150, width=2)
    for cx, cy, l, n in ((420, 380, "L", 979), (1250, 760, "H", 1037), (1500, 200, "L", 995), (150, 1000, "H", 1027)): d.text((cx - 30, cy - 60), l, fill=0, font=F(110)); d.text((cx - 50, cy + 50), str(n), fill=0, font=F(48))
    d.rectangle([0, 0, w - 1, h - 1], outline=0, width=6); d.rectangle([1120, 1080, 1790, 1180], fill=255, outline=0, width=4); d.text((1140, 1095), "SURFACE ANALYSIS  06 UTC", fill=0, font=F(46))
    a = np.asarray(im); cab = b"BM" + (1078 + 1812 * h).to_bytes(4, "little") + bytes(4) + (1078).to_bytes(4, "little") + (40).to_bytes(4, "little") + w.to_bytes(4, "little") + (-h & 0xFFFFFFFF).to_bytes(4, "little") + bytes((1, 0, 8, 0)) + bytes(4) + (1812 * h).to_bytes(4, "little") + bytes(8) + (256).to_bytes(4, "little") + bytes(4)
    return cab + b"".join(bytes((i, i, i, 0)) for i in range(256)) + np.hstack([a, np.zeros((h, 2), "u1")]).tobytes()
r = Radio("WXFAX.ICM", "n_or", "wxfax_" + caso + ("_en" if EN else ""), out, [("IC-7300/FAX_20261224_094512.BMP", isobaras())] if caso == "foto" else [], idioma=not EN)
mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
bmps = lambda: {n: r.fs().read_file("IC-7300/" + n) for n, d, _ in r.fs().listdir("IC-7300") if n.upper().endswith(".BMP") and not d}
st = lambda: (r.mem("st", 1)[0], int.from_bytes(r.mem("st", 4)[2:], "little"))
dial = lambda: r.u32(0x20390710)
r.pon_hora(8, 30); r.espera("wxfax.listo", 8000); r.ms(1500)
debe(r.var("copia") != 0 and r.var("gh") >= 1500, f"memoria: {r.var('gh')} filas"); r.foto("1_app")
if caso == "auto":
    m = S.mapa(110); dur = r.suena(S.fax_audio(120, m, True, fase=16)); r.ms(3500); r.foto("2_tono"); debe(st()[0] in (1, 2), f"tono {st()}")
    r.ms(16000); r.foto("3_mapa"); debe(st()[0] == 3, f"mapa {st()}"); r.toca(357, 250); r.ms(900); r.foto("4_zoom"); debe(r.var("zoom") == 1, "zoom"); r.arrastra(300, 100, 100, 100); r.ms(700); r.foto("5_movido"); debe(r.var("vx") > 100, f"arrastre {r.var('vx')}")
    r.toca(240, 100); r.ms(900); r.foto("6_entera"); debe(r.var("entera") == 1, "pantalla entera"); r.tecla(14, 4); r.ms(400); debe(r.var("entera") == 0, "EXIT")
    r.ms(max(0, int(dur) - 25000) + 4000); r.foto("7_fin"); b = bmps(); debe(len(b) == 1, f"guardado {list(b)}")
    for n, d in b.items(): g = Image.open(io.BytesIO(d)); g.load(); g.save(r.dest / "guardada.png"); debe(g.size == (1810, 110) and len(d) == 1078 + 1812 * 110, f"mide {g.size}"); e = S.error_lineas(g, m); debe(e < 16, f"error {e:.1f}")
    debe(b" FAX 120" in r.fs().read_file("IC-7300/IMAGENES.TXT"), "en la lista de imagenes")
    r.toca(280, 250); r.ms(900); r.foto("8_guardados"); debe(r.var("n_maps") == 1, "lista"); r.toca(120, 48); r.ms(1500); r.foto("9_abierto"); debe(r.var("g_n") == 55, f"abre: {r.var('g_n')} filas")
    r.toca(280, 250); r.ms(700); r.toca(438, 48); r.ms(500); r.foto("10_borrar"); r.toca(340, 168); r.ms(900); debe(not bmps(), "borrado")
if caso == "manual":
    m = S.mapa(70); r.suena(S.fax_audio(120, m, True, fase=0, tono=0, parada=0, giro=0.4)); r.ms(600); r.toca(200, 250); r.ms(9000); r.foto("2_partido"); debe(st()[0] == 3, f"empieza {st()}")
    r.toca(280, 250); r.ms(400); debe(r.var("centra") == 1, "centrar"); r.arrastra(100, 60, 300, 60); r.ms(700); r.foto("3_centrando"); g = r.var("gira_", True); debe(g < -200, f"girado {g}"); r.toca(280, 250); r.ms(12000); r.foto("4_despues")
    r.toca(200, 250); r.ms(3000); b = bmps(); debe(len(b) == 1 and st()[0] != 3, f"parado y guardado {list(b)}"); debe("wxfax.centrado=00000001" in r.log(), "archivo centrado")
    for n, d in b.items():
        g = Image.open(io.BytesIO(d)).convert("L"); g.save(r.dest / "guardada.png"); a = np.asarray(g, float); c = a[8:-3].mean(0); debe(c.min() < 90, f"la raya de arriba abajo, recta en todo el archivo: {c.min():.0f}")
if caso == "menus":
    r.toca(40, 250); r.ms(700); r.foto("2_emisoras"); debe(r.var("pag") == 1, "emisoras"); r.toca(115, 30 + 40); r.ms(1200); r.foto("3_puesta"); debe(dial() == 7878100, f"dial {dial()}")
    r.toca(120, 250); r.ms(700); r.foto("4_horarios"); debe(r.var("n_or") == 48, f"horarios {r.var('n_or')}"); r.toca(200, 50); r.ms(500); r.toca(200, 126); r.ms(500); r.foto("5_marcados"); r.toca(330, 14); r.ms(500); debe(r.var("n_or") == 2, "programados"); r.foto("6_programados"); r.toca(20, 14); r.ms(400)
    r.toca(440, 250); r.ms(600); r.foto("7_ajustes"); a = r.var("idioma"); r.toca(200, 50); r.ms(700); debe(r.var("idioma") != a, "idioma"); r.foto("8_idioma"); r.toca(200, 50); r.ms(500); r.toca(200, 88); r.ms(500); debe(r.mem("cfg", 32)[29] == 1, "90 lineas"); r.toca(200, 88); r.ms(300); r.toca(200, 88); r.ms(300); r.tecla(14, 4); debe(r.var("pag") == 0, "EXIT vuelve")
    r.toca(360, 250); r.ms(600); r.foto("9_ayuda"); r.tecla(14, 4); r.ms(300); f = dial(); from radio_app import run7300; run7300.front_set(r.m, {25: (r.m.bus.front.table[25] + 24) & 255}); r.ms(900); debe(0 < dial() - f <= 60, f"DIAL {dial() - f} Hz")
    s = r.fs().read_file("IC-7300/WXFAX.SET"); debe(len(s) >= 160, f"ajustes guardados {len(s)}"); r.toca(40, 250); r.ms(500); r.arrastra(200, 250, 200, 40); r.ms(900); r.foto("10_mas"); r.arrastra(200, 250, 200, 40); r.arrastra(200, 250, 200, 40); r.arrastra(200, 250, 200, 40); r.arrastra(200, 250, 200, 40); r.ms(900); r.foto("11_fin"); r.toca(20, 14); r.ms(300)
    r.toca(40, 250); r.ms(500); r.arrastra(200, 250, 200, 40); r.ms(1200); r.toca(300, 60); r.ms(900); r.toca(120, 250); r.ms(700); r.foto("12_otra")
if caso == "foto":
    r.toca(280, 250); r.ms(900); r.foto("lista"); r.toca(120, 48); r.ms(9000); r.foto("mapa"); debe(r.var("g_n") == 600, f"filas {r.var('g_n')}"); r.toca(360, 250); r.ms(900); r.foto("mapa_zoom"); r.toca(200, 120); r.ms(900); r.foto("mapa_entero"); r.arrastra(300, 200, 100, 60); r.ms(700); r.foto("mapa_mov"); r.tecla(14, 4); r.toca(360, 250); r.ms(700); r.foto("mapa_doble")
if caso == "hora":
    r.toca(40, 250); r.ms(700); r.toca(40, 70); r.ms(900); r.toca(120, 250); r.ms(700); h = r.mem("orden", 2); i = int.from_bytes(h, "little"); r.toca(200, 50); r.ms(500); r.foto("2_marcado"); s = r.mem("cfg", 168); hm = int.from_bytes(s[36:38], "little"); r.paso(hm, s[:32].hex())
    r.toca(20, 14); r.ms(300); r.toca(40, 250); r.ms(600); r.toca(115, 30 + 61 + 40); r.ms(900); debe(dial() == 4608100, f"en otra {dial()}")
    t = (hm // 100 * 60 + hm % 100 - 1 + 60) % 1440; r.pon_hora(t // 60, t % 60); r.ms(2500); r.foto("3_programado"); debe(dial() == 3853100, f"vuelve a DWD {dial()}")
debe(r.var("perdido") == 0 and r.var("sd_mal") == 0, "sin audio perdido ni errores de SD")
r.paso(" ".join(l for l in r.log().split() if "wxfax" in l))
print("RESULTADO:", caso, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
