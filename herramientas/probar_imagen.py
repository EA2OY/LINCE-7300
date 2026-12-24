# SPDX-License-Identifier: GPL-2.0-only
"""La app IMAGEN (SSTV / fax) en la IC-7300 emulada, hasta el archivo BMP de la SD.
    base/venv/Scripts/python herramientas/probar_imagen.py sstv|fax|manual|corte [carpeta_compilacion]
sstv: Robot 36 completo. fax: tono, fase, mapa y parada, con pantalla completa, zoom y arrastre a la vez.
manual: fax empezado con el boton a mitad de mapa, borde marcado con el dedo y parado con el boton.
corte: SSTV que se queda a medias porque se cierra la app; el BMP debe quedar bien formado."""
import io, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests"))
caso, out = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else "work/out")
sys.argv = [sys.argv[0], "x", str(Path(__file__).resolve().parents[1] / "work/prueba/imagen_tmp")]
import imagen_senal as S
from radio_app import Radio, np
from PIL import Image

fax = caso in ("fax", "manual")
r = Radio("IMAGEN.ICM", "im_images", f"imagen_{caso}", out, [("IC-7300/IMAGEN.SET", b"mode=FAX120\r\n")] if fax else [])
r.pon_hora(8, 30); r.espera("imagen.on", 8000); r.espera("imagen.ready", 8000); r.ms(400)
r.foto("1_app")
v = lambda n: r.var(n, True)
r.paso("abierta; memoria", v("im_mem_ok"), "modo", v("im_mode"))
mal = []


def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)


def bmps():
    return {n: r.fs().read_file("IC-7300/" + n) for n, d, _ in r.fs().listdir("IC-7300") if n.upper().endswith(".BMP") and not d}


debe(v("im_mem_ok") == 1, "hay memoria")
if caso in ("sstv", "corte"):
    im = S.carta(320, 240)
    dur = r.suena(S.sstv_audio("Robot 36", im))
    r.ms(int(dur * (0.55 if caso == "corte" else 0.6)))
    r.foto("2_recibiendo")
    debe(v("im_state") == 3 and v("im_lines") > 80, f"recibiendo, {v('im_lines')} lineas")
    if caso == "sstv":
        r.toca(355, 258); r.ms(1500); r.foto("3_completa")
        debe(v("im_full") == 1, "pantalla completa")
        r.ms(int(dur * 0.4) + 800); r.ms(1500); r.foto("4_final")
        r.tecla(14, 4); debe(v("im_full") == 0, "EXIT vuelve a la vista pequena"); r.ms(1500); r.foto("5_pequena")
    else:
        lin = v("im_lines")
        w = r.m.bus.front.table[13]
        r.tecla(13, 6, 1500, 500); r.toca(200, 50); r.ms(800)          # cerrar desde la lista de QUICK
        debe(v("im_on") == 0, "cerrada"); lin = v("p_rows")
    b = bmps(); debe(len(b) == 1, f"un archivo: {list(b)}")
    if b:
        n, d = next(iter(b.items())); g = Image.open(io.BytesIO(d)); g.load(); g.save(r.dest / "guardada.png")
        debe(g.size[0] == 320 and (g.size[1] == 240 if caso == "sstv" else abs(g.size[1] - lin) <= 3), f"{n} mide {g.size}")
        debe(len(d) == 54 + 960 * g.size[1], f"longitud {len(d)}")
        e = S.error(g.convert("RGB"), im.crop((0, 0, 320, g.size[1]))); debe(e < 14, f"error medio {e:.1f}/255")
else:
    lineas = 60 if caso == "fax" else 40
    mapa = S.mapa(lineas)
    x = S.fax_audio(120, mapa, True, fase=16) if caso == "fax" else S.fax_audio(120, mapa, True, fase=0, tono=0, parada=0, giro=0.4)
    if caso == "manual":
        r.suena(np.concatenate([x, x]))
        r.ms(400); r.toca(355, 258); r.ms(900); r.toca(400, 175); debe(v("im_state") == 3, "empieza con el boton")
        r.ms(4000); r.foto("2_descentrado")
        r.toca(192, 100); r.ms(500)                                    # el borde esta donde se empezo, mas o menos
        r.ms(9000); r.foto("3_centrado"); r.toca(400, 175); r.ms(1200)
        debe(v("im_state") != 3 and v("im_saved") == 1, "parado y guardado")
    else:
        dur = r.suena(x)
        r.ms(5000 + 8000 + 4000); r.foto("2_recibiendo")
        debe(v("im_state") == 3, f"en imagen, {v('im_lines')} lineas")
        r.toca(355, 258); r.ms(2500); r.foto("3_completa")
        r.toca(400, 212); r.ms(4000); r.foto("4_zoom"); debe(v("zoom") == 1, "zoom")
        r.arrastra(250, 20, 60, 20); r.ms(3500); r.foto("5_arrastrado"); debe(v("pan_x") > 292, f"arrastre {v('pan_x')}")
        r.ms(max(0, int(dur) - 5000 - 8000 - 4000 - 15000) + 3000); r.toca(400, 212); r.ms(2500); r.foto("6_final")
    b = bmps(); debe(len(b) == 1, f"un archivo: {list(b)}")
    if b:
        n, d = next(iter(b.items())); g = Image.open(io.BytesIO(d)); g.load(); g.save(r.dest / "guardada.png")
        debe(g.size[0] == 1810 and g.size[1] > 20, f"{n} mide {g.size}")
        debe(len(d) == 54 + 1024 + 1812 * g.size[1], f"longitud {len(d)}")
        if caso == "fax":
            e = S.error_lineas(g, mapa); debe(g.size[1] == lineas and e < 16, f"error medio {e:.1f}/255")
debe(v("im_lost") == 0 and v("im_file_err") == 0, "sin audio perdido ni errores de SD")
r.paso(" ".join(l for l in r.log().split() if "imagen" in l or "sdk" in l))
print("RESULTADO:", caso, "PASS" if not mal else f"FAIL {mal}")
sys.exit(bool(mal))
