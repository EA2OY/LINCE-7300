# SPDX-License-Identifier: GPL-2.0-only
"""NAVEGADOR en la radio emulada, con un ESP32 de mentira. probar_navegador.py leer|zoom|formu|para [carpeta], o real CARPETA pagina... (de work/red)"""
import io, sys
from PIL import Image
from radio_app import Radio
from esp32_falso import Esp32
from marco_prueba import teclea
q = sys.argv[1]; malo = 0
def debe(c, t, *a):
    global malo; malo += not c; print("  ok  " if c else "  MAL ", t, *a, flush=True)
P1 = """<!doctype html><html lang=es><head><meta charset=utf-8><title>Radio en casa &ndash; prueba</title><style>p{color:red}</style><script>if (a<b) document.write("<p>NO</p>")</script></head><body>
<nav><ul><li><a href="/uno">Uno</a><li><a href="/dos">Dos</a><li><a href="/tres">Tres</a><li>a<li>b<li>c<li>d<li>e<li>f<li>g</ul></nav>
<main><h1>Antenas para España y más</h1><p>Un <b>dipolo</b> de media onda, según la <a href="../teoria.html#dos">teoría</a>. ¿Cuánto mide? 142,5&nbsp;/&nbsp;f. Cuesta 20 €, <i>más o menos</i>.</p>
<p><img src="foto.png" alt="El dipolo"> <a href="grande.html"><img src="foto.jpg" alt="La torre"></a></p>
<h2>Medidas</h2><ol><li>Corta el hilo<li>Mide la ROE<ul><li>con 10 W<li>sin prisa</ul><li>Ajusta</ol><table><tr><th>Banda<th>Largo<tr><td>40 m<td>20,1 m<tr><td>20 m<td>10,1 m</table><hr>
<form action="/busca"><input type=hidden name=l value=es><input name=q value=""><select name=b><option value=40>40 m<option value=20 selected>20 m</select><input type=checkbox name=x> <input type=submit value="Buscar"></form>
<blockquote>Una cita con garabatos: àèìòù âêîôû äëïöü ñÑ çÇ ÁÉÍÓÚ “comillas” 5º 3ª 20°</blockquote>""" + "<p>Relleno con palabras para que la página sea larga y haya que bajar un buen rato.</p>" * 40 + "</main></body></html>"
r = Radio("NAVEGA.ICM", "red_hay", "navegador_" + q, sys.argv[2] if len(sys.argv) > 2 else "work/n_nav", [("IC-7300/MODS/BUS.TXT", b"3"), ("IC-7300/LINCE.SET", b"lang=es\r\nmycall=EA2TEST\r\nmygrid=IN91\r\n"), ("IC-7300/WEBFAV.TXT", b"Mi web|https://casa.test/a/b.html\r\nOtra|https://otra.test/\r\n")])
e = Esp32(r)
im = Image.radial_gradient("L").resize((300, 200)); im = Image.merge("RGB", (im, im.transpose(0), im.transpose(1)))
b = io.BytesIO(); im.save(b, "PNG"); c = io.BytesIO(); im.save(c, "JPEG", quality=70)
e.paginas["foto.png"] = b.getvalue(); e.paginas["foto.jpg"] = c.getvalue()
e.paginas["casa.test/a/b.html"] = P1.encode(); e.paginas["teoria.html"] = b"<h1>Teor\xeda</h1>" + b"<p>nada</p>" * 60 + b"<h2 id=dos>La dos</h2><p>Aqu\xed</p>" + b"<p>nada</p>" * 60
e.paginas["busca"] = lambda u: b"<title>Resultado</title><p>" + u.encode(); e.paginas["otra.test"] = b"<html><head><script>" + b"x" * 65530; e.paginas["frogfind"] = b"<title>FrogFind</title><p>Continue"
def baja(n=9000):
    for _ in range(n // 200):
        r.ms(200)
        if not r.var("carga"): break
r.ms(4000); r.foto("1_portada"); r.toca(100, 112); baja(); r.ms(400); r.foto("2_pagina"); debe(r.var("carga") == 0 and r.var("vista") == 1, "pagina cargada", r.var("carga"), r.var("vista"), e.pedido)
z = lambda: [(int.from_bytes(m[i:i+2], "little", signed=True), int.from_bytes(m[i+2:i+4], "little", signed=True), int.from_bytes(m[i+4:i+6], "little", signed=True), int.from_bytes(m[i+6:i+8], "little", signed=True), int.from_bytes(m[i+8:i+10], "little"), m[i+10]) for m in [r.mem("pg_z", 12 * r.var("pg_nz"))] for i in range(0, len(m), 12)]
def toca_z(tipo, k=0): v = [x for x in z() if x[5] == tipo and x[1] >= 32 and x[3] < 270]; x = v[k]; r.toca((x[0] + x[2]) // 2, (x[1] + x[3]) // 2, 90, 300); return x
if q == "leer":
    r.toca(200, 100) if False else None
    r.arrastra(240, 220, 240, 80); r.ms(500); r.arrastra(240, 220, 240, 100); r.ms(700); r.foto("3_baja"); debe(r.var("barra_v") == 0, "la barra se esconde"); r.arrastra(240, 80, 240, 130); r.ms(600); r.foto("4_sube"); debe(r.var("barra_v") == 32, "y vuelve")
    for _ in range(8):
        if [x for x in z() if x[5] == 7 and 40 < x[1] and x[3] < 250]: break
        r.arrastra(470, 200, 470, 150); r.ms(400)
elif q == "zoom":
    r.toca(397, 16); r.toca(397, 16); r.foto("3_mas"); debe(r.mem("cfg", 5)[4] == 3, "A+ dos veces"); [r.toca(357, 16) for _ in range(3)]; r.foto("4_menos"); r.toca(470, 120, 60, 60); r.toca(470, 120, 60, 500); r.foto("5_doble"); debe(r.mem("cfg", 5)[4] == 3, "dos toques", r.mem("cfg", 5)[4])
if q == "leer":
    v = z(); print("  zonas", v); toca_z(7, 0); r.foto("5_foto_baja"); baja(16000); r.ms(1500); r.foto("6_foto"); debe(r.var("vista") == 2, "la foto", e.pedido[-1:]); r.toca(200, 100); r.ms(500); debe(r.var("vista") == 1, "y vuelve")
    toca_z(2, 0); baja(); r.ms(300); debe("teoria.html" in e.pedido[-1][1], "enlace con ..", e.pedido[-1]); r.foto("7_enlace"); debe(r.var("li") > 500, "va al ancla", r.var("li")); r.tecla(14, 4); baja(); r.ms(400); r.foto("8_vuelve"); debe("b.html" in e.pedido[-1][1], "atras")
if q == "formu":
    for _ in range(12):
        if [x for x in z() if x[5] == 8 and x[3] < 250 and x[1] > 40]: break
        r.arrastra(470, 200, 470, 130); r.ms(500)
    r.foto("3_formu"); toca_z(8, 1); r.ms(300); r.foto("4_lista"); r.toca(200, 30); r.ms(400); toca_z(8, 2); toca_z(8, 0); r.ms(500); r.foto("5_teclado"); teclea(r, "dipolo 40"); r.ms(300); baja(); r.ms(400); r.foto("6_resultado")
    debe(e.pedido[-1][1].endswith("/busca?l=es&q=Dipolo+40&b=40&x=on") or e.pedido[-1][1].endswith("/busca?l=es&q=dipolo+40&b=40&x=on"), "el formulario", e.pedido[-1])
    r.tecla(14, 4); baja(); r.tecla(14, 4); r.ms(500); debe(r.var("vista") == 0, "a la portada"); r.toca(340, 112); baja(30000); r.ms(300); r.foto("7_cortada"); debe(r.var("cortada") == 1, "avisa de que se corta")
if q == "para":                                          # dejar una pagina a medias y pedir otra; y sin ESP32
    r.tecla(14, 4); r.ms(400); r.toca(340, 112); r.ms(1500); debe(r.var("carga") == 1, "bajando"); r.toca(320, 16); r.ms(400); debe(r.var("carga") == 0, "parada"); r.foto("3_parada")
    r.toca(430, 16); r.ms(500); r.foto("4_menu"); r.toca(300, 22); r.ms(600); debe(r.var("vista") == 0, "a la portada"); r.toca(100, 112); baja(); r.ms(300); r.foto("5_otra"); debe(r.var("P") and r.var("vista") == 1 and "b.html" in e.pedido[-1][1], "la otra llega bien", e.pedido[-1:])
if q == "real":                                          # paginas de verdad, bajadas antes
    from pathlib import Path
    for n in sys.argv[3:]:
        e.paginas["otra.test"] = Path(__file__).parents[1].joinpath("work/red/" + n + ".htm").read_bytes()[:65536]
        if r.var("vista"): r.tecla(14, 4); baja(); r.ms(300)
        while r.var("vista"): r.tecla(14, 4); baja(); r.ms(300)
        r.toca(340, 112); baja(30000); r.ms(500); r.foto(n + "_1"); debe(r.var("vista") == 1, n)
        for k in (2, 3): r.arrastra(240, 230, 240, 60); r.ms(1200); r.foto(f"{n}_{k}")
print(r.log()[-300:] if malo else ""); print("RESULTADO:", "FAIL" if malo else "PASS")
