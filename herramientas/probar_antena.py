# SPDX-License-Identifier: GPL-2.0-only
"""ANTENA en la radio emulada, que no tiene transmisor: la directa y la reflejada se inventan mientras la radio emite. Nada sale a una radio.
    base/venv/Scripts/python herramientas/probar_antena.py 1..6 [carpeta_compilacion] [en]
1: medir una banda entera y que todo vuelva a su sitio. 2: parar con el dedo, con EXIT y al cerrar. 3: todas las bandas, y corte por ROE.
4: ajuste, guardar, ver, comparar y borrar. 5: luz cortada a medias, y cable suelto. 6: los medidores, y sin indicativo."""
import sys
from radio_app import Radio
import unicorn as U
from unicorn.arm_const import UC_ARM_REG_R0
a = [x for x in sys.argv[1:] if x != "en"]; PARTE, OUT, EN = int(a[0]), (a[1] if a[1:] else "work/out"), "en" in sys.argv
DIR, REF, TEMP, BLOQUE, F0 = 0x203DF194, 0x203DF196, 0x203DF19C, 0x2005FA30, 7.08
veces = 0
mal, est = [], dict(suelto=0, alta=0, tonos=0, max=0, manual=0, rota=0)
MIA = b"RIFF" + (36 + 16000).to_bytes(4, "little") + b"WAVEfmt \x10\0\0\0\1\0\1\0\x40\x1f\0\0\x80\x3e\0\0\2\0\x10\0data" + (16000).to_bytes(4, "little") + bytes(range(250)) * 64
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)
def rho(hz):
    if est["alta"]: return 0.95
    x, R = 14 * (hz / 1e6 / F0 - F0 * 1e6 / hz) * 60, 60; return (((R - 50) ** 2 + x * x) / ((R + 50) ** 2 + x * x)) ** .5
def monta(extra=(), call=b"EA2OY"):
    global r, uc, veces
    veces += 1
    r = Radio("ANTENA.ICM", "M_fase", f"antena_{PARTE}" + ("_en" if EN else "") + ("_otra" if veces > 1 else ""), OUT, [("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=" + call + b"\r\nmygrid=IN91\r\n"), *extra])
    uc = r.m.uc; uc.hook_add(U.UC_HOOK_CODE, bloque, None, BLOQUE, BLOQUE); uc.hook_add(U.UC_HOOK_MEM_READ, lectura, None, DIR, DIR + 3); s = [int.from_bytes(uc.mem_read(0x20199B68 + 2 * i, 2), "little") for i in range(6)]; v = 154 * 17293 // 255; est["te"] = (v * s[1] // s[4] if v < s[4] else s[1] + (v - s[4]) * (s[2] - s[1]) // (s[5] - s[4]) + 1).to_bytes(2, "little"); uc.hook_add(U.UC_HOOK_MEM_READ, lambda u, *x: u.mem_write(TEMP, est["te"]), None, TEMP, TEMP + 1); r.espera("antena.lista", 8000); r.ms(900)
def pon(d, f): est["dr"] = int(d).to_bytes(2, "little") + int(f).to_bytes(2, "little")
def lectura(u, tipo, at, n, v, x): u.mem_write(DIR, est["dr"])      # el programa los escribe con lo que da el conversor del emulador: al leerlos, los nuestros
def bloque(u, at, n, x):                                 # cada bloque que la radio lleva al modulador
    s = bytes(u.mem_read(u.reg_read(UC_ARM_REG_R0), 12)); hay = any(abs(int.from_bytes(s[i:i + 2], "little", signed=True)) > 3000 for i in range(0, 12, 2))
    if hay and not est["suelto"]:
        est["tonos"] += 1; w = r.var("M_w"); d = 72.3 * w ** .5; pon(d, d * rho(hz_de()) * 256 / 68)
    elif not est["manual"]: pon(0, 0)
def hz_de(): return int.from_bytes(uc.mem_read(((r.M["M_p"] + r.u32(r.R["ic__mod_delta"])) & 0xFFFFFFFF) + 8 * min(r.var("M_i"), 44), 4), "little")
def orden(t):                                            # como si llegara por la clavija REMOTE: lo que tiene la radio de verdad
    b, Q = bytes.fromhex(t), 0x20396AD4
    uc.mem_write(Q + 0xCA, b"\0"); uc.mem_write(Q + 1, (b"\xE0" + b + b"\xFD").ljust(100, b"\0")); uc.mem_write(Q + 0x65, bytes([len(b) + 3])); uc.mem_write(Q, b"\1")
    for _ in range(40):
        r.ms(5)
        if not r.u8(Q): break
    s = bytes(uc.mem_read(Q + 0x66, 100)); uc.mem_write(Q + 0xCA, b"\0")
    return s[2:s.find(b"\xFD")].hex() if b"\xFD" in s else "?"
def ajustes(): return [orden(x) for x in ("140a", "2600", "0f", "2102", "1c01", "03", "1644", "1646")]
def sobre(): return any(n.upper().startswith("ANTENA.TMP") for n, _, _ in r.fs().listdir("IC-7300"))
V = dict(BANDA=40, TODAS=120, AJUSTE=200, DATOS=280, TARJETA=360, OPCIONES=440)
def pest(n): r.toca(V[n], 12, 90, 500)
def medir(x=394): r.toca(x, 250, 90, 600); debe(r.var("vista") == 7 and r.var("M_fase") == 0, "antes de emitir, pregunta"); r.foto(f"plan_{len(r.log())}"); debe(est["tonos"] == est["antes"], "y aun no ha emitido"); r.toca(363, 248, 90, 300)
def espera_fin(tope=90000, cada=0):
    n = 0; picos = []
    while r.var("M_fase") and n < tope:
        r.ms(150); n += 150
        if r.var("voz_estado") == 3 and r.var("M_fase") == 9 and n % 1200 < 150: picos.append(orden("140a"))
        if cada and n // cada != (n - 150) // cada: r.foto(f"midiendo_{n // cada}")
    est["antes"] = est["tonos"]; r.ms(300); r.paso("fin", r.var("M_fin"), "punto", r.var("M_i"), "voz", r.var("voz_fin", True), "medidor", r.var("M_po"), "directa", r.var("M_dir"), "muestras", r.var("voz_n")); return picos
est["antes"] = 0; est["dr"] = b"\0\0\0\0"
def prepara():
    # sin avisos CI-V: el emulador se los devuelve a la radio, y al volver le quitan DATA. Asi paso sin verse que en USB-D la radio no emite la memoria de voz
    debe(orden("1a05007100") == "fb", "avisos CI-V apagados")
    for x in ("2600010001", "164401", "164601"): orden(x)                                # compresor y VOX puestos
    for x in ("050000071400", "2600030001" if PARTE % 2 else "2600010101", "140a0180", "0f01", "1c0101"): orden(x)      # 14,070 MHz, CW, 71 %, SPLIT y acoplador
    r.ms(300); return ajustes()

if PARTE == 1:
    monta([("IC-7300/VoiceTx/voicetx8.wav", MIA)]); a0 = prepara(); r.foto("0_inicio"); medir(); r.ms(1500)
    p = espera_fin(120000, 6000); r.foto("1_curva"); debe(r.var("M_fin") == 1 and r.var("M_i") == 21, f"acaba bien: fin {r.var('M_fin')}, punto {r.var('M_i')}")
    debe(p and all(x in ("140a0013", "140a0026") for x in p), f"la potencia al emitir: {sorted(set(p))}")
    r.toca(170, 100); m = r.mem("marca", 4); r.foto("2_marca"); debe(6990000 < int.from_bytes(m, "little") < 7210000, f"la marca A va al dedo: {int.from_bytes(m, 'little')}")
    a1 = ajustes(); debe(145 < r.var("M_temp") < 160, f"con el medidor de temperatura al 60 %, como una radio de verdad: {r.var('M_temp')}"); debe(a0 == a1, f"todo como estaba: {a0} -> {a1}"); debe(not sobre(), "sin marca en la SD")
    M = r.mem("med", 8 + 8 * 45); pts = [(int.from_bytes(M[8 + 8 * i:12 + 8 * i], "little"), int.from_bytes(M[12 + 8 * i:14 + 8 * i], "little")) for i in range(M[0])]
    e = max(abs(q / 4096 - rho(h)) for h, q in pts); debe(len(pts) == 21 and e < 0.02, f"lo medido es lo inventado: error maximo {e:.3f}")
    r.paso("emision:", r.var("M_aire"), "ms de tono en 21 puntos")
    for n in ("DATOS", "AJUSTE", "TODAS", "TARJETA", "OPCIONES"): pest(n); r.foto("3_" + n)
    r.toca(420, 120 + 60); r.ms(3000); debe("antena.off" in r.log(), "CERRAR la cierra")
    for _ in range(30):
        n = [x.lower() for x, d, _ in r.fs().listdir("IC-7300/VoiceTx") if not d]
        if n == ["voicetx8.wav"]: break
        r.ms(500)
    debe(n == ["voicetx8.wav"] and r.fs().read_file("IC-7300/VoiceTx/voicetx8.wav") == MIA, f"las memorias de voz, como estaban: {n}")
elif PARTE == 2:
    monta(); a0 = prepara()
    for i, (como, f) in enumerate((("el dedo", lambda: r.toca(200, 100, 90, 60)), ("EXIT", lambda: r.tecla(14, 4, 90, 60)), ("el dedo mientras emite", None))):
        r.toca(200, 12) if 0 else None; medir(); n = 0
        while (r.var("M_i") < 2 or (i == 2 and not (r.var("M_fase") == 9 and r.var("voz_n") > 2300))) and n < 60000: r.ms(20); n += 20
        (f or (lambda: r.toca(200, 100, 60, 20)))(); t = est["tonos"]; r.ms(150); u = est["tonos"]; r.ms(700); debe(est["tonos"] == u, f"con {como} calla enseguida ({(u - t) * .75:.0f} ms mas)")
        espera_fin(); debe(r.var("M_fin") == 2 and r.var("vista") == 0, f"fin {r.var('M_fin')}: parado"); a1 = ajustes(); debe(a0 == a1, f"y todo vuelve: {a1}"); r.foto(f"parado_{i}")
    medir(); r.ms(4000); r.lista(); t = est["tonos"]; r.ms(3000); debe(est["tonos"] == t, "al abrir la lista de apps, calla"); a1 = ajustes(); debe(a0 == a1, f"y todo vuelve: {a1}"); debe(not sobre(), "sin marca en la SD")
elif PARTE == 3:
    monta(); a0 = prepara(); pest("TODAS"); r.toca(69, 250); r.foto("elige")
    for i in (0, 1, 4, 5, 6, 7, 8, 9, 10): r.toca(46 + 37 * i, 150, 90, 200)                 # quita todas menos 40 m
    r.toca(46 + 37 * 11, 150, 90, 200); r.toca(69, 250); medir(); espera_fin(); r.foto("todas"); T = r.mem("tod", 8 * 12)
    debe(T[8 * 3 + 2] == 1 and r.var("M_n") == 6, f"40 y 4 m: {r.var('M_n')} puntos, fin {r.var('M_fin')}"); debe(T[8 * 11 + 2] == 3 and r.var("M_fin") == 1, "4 m: esta radio no transmite ahi, y sigue"); a1 = ajustes(); debe(a0 == a1, f"y todo vuelve: {a1}")
    r.toca(46 + 37 * 3, 150, 90, 500); debe(r.var("vista") == 0, "tocar la columna abre la banda")
    est["alta"] = 1; medir(); espera_fin(); debe(r.var("M_fin") == 3 and r.var("M_i") == 1, f"con mucha ROE para en el segundo punto: fin {r.var('M_fin')}, {r.var('M_i')}"); r.foto("alta"); a1 = ajustes(); debe(a0 == a1, f"y todo vuelve: {a1}")
elif PARTE == 4:
    monta(); a0 = prepara(); [r.toca(197, 250, 90, 250) for _ in range(2)]; medir(); espera_fin(); debe(r.var("M_n") == 9 and r.var("M_fin") == 1, f"con 9 puntos: {r.var('M_n')}"); r.foto("nueve")
    pest("TARJETA"); r.toca(61, 250, 90, 1500); r.foto("guardada"); debe(r.var("seguro") == 3, "GUARDAR")
    s = r.fs().read_file("IC-7300/ANTENA1.CSV").decode(); debe(s.startswith("ANTENA;3;") and s.count("\n") == 11, "ANTENA1.CSV: " + repr(s[:90]))
    r.toca(61, 250, 90, 600); debe(r.var("seguro") == 1, "si esta ocupado, pide otro toque"); r.toca(300, 250, 90, 1500); debe(r.var("vista") == 0 and r.mem("otra", 1)[0] == 9, "COMPARAR"); r.foto("compara")
    r.toca(340, 250); debe(r.mem("otra", 8)[7] == 0, "QUITAR"); r.toca(40, 250); r.foto("bandas"); r.toca(50, 137, 90, 500); debe(r.mem("med", 1)[0] == 0, "otra banda, curva nueva"); pest("TARJETA"); r.toca(180, 250, 90, 1500); debe(r.mem("med", 1)[0] == 9 and r.var("vista") == 0, "VER la trae")
    pest("AJUSTE"); r.foto("ajuste"); [r.toca(54, 250, 90, 250) for _ in range(2)]; medir(); n = 0
    while r.var("his_n") < 5 and n < 40000: r.ms(200); n += 200
    r.foto("ajustando"); debe(r.var("his_n") >= 5, f"golpes seguidos: {r.var('his_n')}"); r.toca(100, 100); espera_fin(); a1 = ajustes(); debe(a0 == a1, f"y todo vuelve: {a1}"); pest("DATOS"); r.foto("datos")
    pest("TARJETA"); r.toca(418, 250, 90, 400); debe(r.var("seguro") == 2, "BORRAR pregunta"); r.toca(418, 250, 90, 1500); debe(not any(n.upper() == "ANTENA1.CSV" for n, _, _ in r.fs().listdir("IC-7300")), "y borra")
elif PARTE == 5:
    monta(); a0 = prepara(); medir(); n = 0
    while r.var("M_i") < 2 and n < 60000: r.ms(100); n += 100
    debe(sobre(), "midiendo, los ajustes estan apuntados en la SD"); marca = r.fs().read_file("IC-7300/ANTENA.TMP"); mitad = ajustes(); debe(mitad != a0, f"a medias: {mitad}")
    r.toca(200, 100); espera_fin(); est["suelto"] = 1; medir(); espera_fin(); debe(r.var("M_fin") == 4 and r.var("M_i") == 0, f"sin potencia, para en el primero: fin {r.var('M_fin')}"); r.foto("suelto"); a1 = ajustes(); debe(a0 == a1, f"y todo vuelve: {a1}")
    est["suelto"] = 0; monta([("IC-7300/ANTENA.TMP", marca)]); r.ms(3000); a1 = ajustes(); debe(a0 == a1, f"tras el corte de luz, al abrir la app: {a1}"); debe(r.var("M_fin") == 13 and not sobre(), "lo dice, y borra la marca"); r.foto("devuelto")
else:
    monta(call=b""); r.toca(394, 250, 90, 900); r.foto("teclado"); debe(r.var("tec_abierto") == 1 and not est["tonos"], "sin indicativo, abre el teclado y no emite")
    r.toca(40, 250, 90, 900); pest("OPCIONES"); r.toca(300, 120, 90, 900); debe(r.var("vista") == 8, "MEDIDORES"); r.foto("espera")
    est["manual"] = 1; E, S15 = 0x203903F0, 0
    pon(209, 209 * .2 * 256 / 68); est["tx"] = 1; uc.hook_add(U.UC_HOOK_CODE, lambda u, *x: est["tx"] and u.mem_write(E, b"\1"), None, r.R["ic_tx_state"], r.R["ic_tx_state"]); r.ms(1500); r.foto("tx"); debe(r.mem("mv", 4)[0] == 1, "ve que el operador transmite"); m = [int.from_bytes(r.mem("mv", 16)[i:i + 4], "little") for i in (4, 8, 12)]
    q = 100 * (4096 + m[2]) // (4096 - m[2]); debe(m[0] == 209 and 145 <= q <= 155, f"directa y reflejada {m[:2]}, ROE {q / 100}"); r.paso("medidor de la radio:", orden("1512"), orden("1511")); est["tx"] = 0; uc.mem_write(E, b"\0"); r.ms(500)
    f = int.from_bytes(r.mem("mv", 52)[48:52], "little") if len(r.mem("mv", 52)) == 52 else 0; r.toca(360, 250, 90, 1500); r.foto("apuntado")
    if f: debe(b"directa" in r.fs().read_file("IC-7300/ANTSONDA.CSV"), f"ANTSONDA.CSV, {f} filas")
    debe(not est["tonos"], "la app no ha emitido nada")
r.paso(" ".join(l for l in r.log().split() if "antena.aj" not in l)[-900:], "fin de la voz", r.var("voz_fin", True), "medidor", r.var("M_po"))
print("RESULTADO: antena", PARTE, "PASS" if not mal else f"FAIL {mal}"); sys.exit(bool(mal))
