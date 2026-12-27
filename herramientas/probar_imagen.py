# SPDX-License-Identifier: GPL-2.0-only
"""La app IMAGEN (SSTV / fax) en la IC-7300 emulada, hasta el archivo BMP de la SD.
    base/venv/Scripts/python herramientas/probar_imagen.py sstv|fax|manual|corte|galeria|horarios [carpeta_compilacion]
sstv: Robot 36 completo. fax: tono, fase, mapa y parada, con pantalla completa, zoom y arrastre a la vez.
manual: fax empezado con el boton a mitad de mapa, borde marcado con el dedo y parado con el boton.
galeria: SSTV con FSKID, los textos sobre la foto, enviarla y las imagenes guardadas. horarios: los de fax, y el archivo de la SD (acepta en).
corte: SSTV que se queda a medias porque se cierra la app; el BMP debe quedar bien formado."""
import io, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests"))
caso, out = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else "work/out")
sys.argv = [sys.argv[0], "x", str(Path(__file__).resolve().parents[1] / "work/prueba/imagen_tmp")]
import imagen_senal as S
from radio_app import Radio, np
from PIL import Image

fax = caso in ("fax", "manual", "horarios"); EN = "en" in sys.argv


def vieja():
    b = io.BytesIO(); S.carta(320, 256).transpose(Image.FLIP_LEFT_RIGHT).save(b, "BMP"); h = bytearray(b.getvalue())      # como las guarda la app: de arriba abajo
    a = np.frombuffer(bytes(h[54:]), "u1").reshape(256, 960)[::-1].tobytes(); h[22:26] = (-256 & 0xFFFFFFFF).to_bytes(4, "little"); return bytes(h[:54]) + a


def fskid(c):
    b = [1] + [k >> i & 1 for k in (0x2A, *(ord(x) - 32 for x in c), 1, __import__("functools").reduce(lambda p, q: p ^ q, (ord(x) - 32 for x in c))) for i in range(6)]
    f = np.concatenate([np.full(1200, 2100.0), np.repeat(np.where(np.array(b) > 0, 1900.0, 2100.0), 264), np.zeros(600)]); return np.sin(2 * np.pi * np.cumsum(f) / 12000)


r = Radio("IMAGEN.ICM", "im_images", f"imagen_{caso}", out, ([("IC-7300/IMAGEN.SET", b"mode=FAX120\r\n")] if fax else []) + [("IC-7300/LINCE.SET", b"lang=" + (b"en" if EN else b"es") + b"\r\nmycall=EA2OY\r\nmygrid=IN91\r\n")] + ([] if caso != "galeria" else [("IC-7300/IMAGENES.TXT", b"SSTV_20251201_101112.BMP 14230.0 Martin M1 DE F5XYZ\r\n"), ("IC-7300/SSTV_20251201_101112.BMP", vieja())]))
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
if caso == "horarios":
    r.foto("0"); r.toca(450, 258); r.ms(700); r.foto("2_menu"); debe(int(r.log().split("imagen.horarios=")[1][:8], 16) > 130, "horarios leidos de la SD")
    r.toca(350, 180); r.ms(1500); r.foto("3_horarios"); debe(r.var("men_pag") == 9, "pagina de horarios")
    r.toca(240, 250); r.ms(1500); r.foto("4_mas_tarde"); r.toca(100, 28 + 27 * 2 + 10); r.ms(1200); r.foto("5_otra"); r.toca(400, 95); r.ms(1500); r.foto("6_puesta")
    f = r.u32(0x20390710); debe(f in (7878100, 4608100), f"dial {f}"); s = r.fs().read_file("IC-7300/FAXHORA.TXT").decode("latin1"); r.paso(s[:400])
    debe("DWD 3853.1 7878.1 13880.6\r\n" in s and ("0512 DWD PRESSURE +36H\r\n" if EN else "0512 DWD PRESION +36H\r\n") in s and "0800 GYA " in s and "+120H" in s, "archivo de horarios")
    print("RESULTADO: horarios", "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
if caso == "galeria":
    a = S.sstv_audio("Robot 36", S.carta(320, 240)); a = a[:len(a)]; k = max(i for i in range(0, len(a), 600) if np.abs(a[i:i + 600]).max() > 0.05) + 600
    dur = r.suena(np.concatenate([a[:k], fskid("DL1AAA") * np.abs(a).max()])); r.ms(int(dur) + 3500); r.foto("2_recibida")
    s = r.fs().read_file("IC-7300/IMAGENES.TXT").decode("latin1"); r.paso(repr(s)); debe(s.count("\r\n") == 2 and s.rstrip().endswith("Robot 36 DE DL1AAA"), "apuntada, con el indicativo que venia en tonos")
    r.toca(450, 258); r.ms(700); r.foto("3_menu"); r.toca(350, 120); r.ms(5000); r.foto("4_galeria"); debe(r.var("tx_pag") == 2 and r.var("gal_i") == 1 and r.var("p_rows") == 240, "galeria: la ultima")
    r.toca(400, 140); r.ms(5000); r.foto("5_anterior"); debe(r.var("gal_i") == 2 and r.var("p_rows") == 256, "la anterior")
    r.toca(400, 212); r.ms(2500); r.foto("6_transmitir"); debe(r.var("tx_pag") == 1, "ENVIAR la lleva a transmitir")
    r.toca(400, 104); r.ms(900); r.foto("7_textos"); debe(r.var("men_pag") == 8, "pagina de textos"); r.toca(400, 48); r.ms(700); r.foto("7b"); r.toca(80, 95); r.ms(700); r.toca(60, 245); r.ms(3500); r.foto("8_informe"); debe(r.var("foto_txt") == 3, "INFORME")
    r.toca(400, 104); r.ms(900); r.toca(400, 95); r.ms(900); r.foto("9_teclado"); [r.toca(26 + 47 * c, 67 + 37 * f, 80, 100) for c, f in ((5, 2), (8, 1), (8, 2), (0, 2))]; r.toca(430, 250); r.ms(900); r.toca(60, 245); r.ms(4000); r.foto("10_libre"); r.paso(r.mem("l_txt", 56))
    debe(b"HOLA" in r.mem("l_txt", 56) and b"EA2OY" in r.mem("l_txt", 28), "texto libre abajo e indicativo arriba"); s = r.fs().read_file("IC-7300/IMAGEN.SET").decode(); debe("libre=HOLA" in s, "se recuerda")
    r.toca(400, 250); r.ms(1500); r.foto("11_vuelve"); debe(r.var("tx_pag") == 0, "VOLVER")
    print("RESULTADO: galeria", "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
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
            e = S.error_lineas(g, mapa); debe(lineas - 1 <= g.size[1] <= lineas and e < 16,   # la ultima cae o no segun donde pille el tono de parada
                                                f"error medio {e:.1f}/255")
debe(v("im_lost") == 0 and v("im_file_err") == 0, "sin audio perdido ni errores de SD")
r.paso(" ".join(l for l in r.log().split() if "imagen" in l or "sdk" in l))
print("RESULTADO:", caso, "PASS" if not mal else f"FAIL {mal}")
sys.exit(bool(mal))
