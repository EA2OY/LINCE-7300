# SPDX-License-Identifier: GPL-2.0-only
"""Un QSO completo de la app FT8 en la IC-7300 emulada, contra una estacion simulada.

    base/venv/Scripts/python herramientas/probar_ft8.py FT8|FT4|FT2 contesta|llama [carpeta_compilacion] [opciones]

contesta: la estacion llama CQ y la app le responde. llama: la app llama CQ y la estacion le responde.
Opciones: sin-carpeta (la SD no tiene VoiceTx), grabacion (T8 tiene una grabacion corta del usuario),
hora=MS (la estacion va MS milisegundos retrasada respecto al reloj de la radio), solo-oir=N (N turnos de recepcion),
snr=DB (fuerza de la estacion en 2500 Hz; +37 si no se dice), de-fabrica (sin indicativo ni locator y con 1 hora de UTC, como sale la app: debe pedirlo y no transmitir hasta tenerlo),
cambia (en FT4: espera el ajuste de hora, pasa a FT2 con el boton y sigue oyendo), para (STOP TX a media transmision), tono=HZ (el del ajuste).
Lo que la radio transmite se toma donde la radio lo entrega a su DSP, se descifra con el banco del PC
(tests/compilar_ft8_rx.sh, ruta en FT8PC) y la estacion contesta segun lo que ha oido.
Nada sale a una radio. El audio de recepcion se activa a mano (ver probar_navtex.py).
"""
import os, subprocess, sys, tempfile, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import probar_navtex as p
import numpy as np
import unicorn
from unicorn.arm_const import UC_ARM_REG_R0
from emu_unicorn import run7300
from emu_unicorn.gui import shown as frame
from emu_unicorn.run import insert_sd
from tools.rza1h.fat32 import Fat32

MODO = ("FT8", "FT4", "FT2").index(sys.argv[1])
CASO = sys.argv[2]
OUT = p.RAIZ / (sys.argv[3] if len(sys.argv) > 3 else "work/out")
OPC = sys.argv[4:]
hora = next((int(o[5:]) for o in OPC if o.startswith("hora=")), 0)
solo_oir = next((int(o[9:]) for o in OPC if o.startswith("solo-oir=")), 0)
snr = next((float(o[4:]) for o in OPC if o.startswith("snr=")), 37)
FABRICA, CAMBIA, PARA = "de-fabrica" in OPC, "cambia" in OPC, "para" in OPC
PC = os.environ["FT8PC"]
YO, EL = "EA2OY", "EA1ABC"
TECLAS = ["1234567890", "QWERTYUIOP", "ASDFGHJKL/", "ZXCVBNM"]   # el teclado de ui.c
TK_AN, TK_AL, TK_Y = 44, 36, 64
TURNO = (120000, 60000, 30000)[MODO]            # muestras a 8 kHz
DEST = p.RAIZ / "work/prueba" / ("_".join([sys.argv[1], CASO, *OPC, OUT.name]).replace("=", ""))
DEST.mkdir(parents=True, exist_ok=True)
TX_BL = 0x2005FA30                              # la radio entrega aqui 6 muestras de la memoria de voz


def simbolos(elf):
    o = subprocess.run([str(p.RAIZ / "base/arm/bin/arm-none-eabi-nm"), str(elf)], capture_output=True, text=True, check=True).stdout
    return {l.split()[-1]: int(l.split()[0], 16) for l in o.splitlines() if len(l.split()) == 3}


class Aire:
    """Audio de recepcion: ruido, mas lo que se programe en una posicion."""
    def __init__(self):
        self.n, self.cosas, self.rng = 0, [], np.random.default_rng(3)

    def raw(self, frames):
        y = self.rng.normal(size=frames) * 60 * 256
        for at, x in self.cosas:
            a, b = max(self.n, at), min(self.n + frames, at + len(x))
            if a < b:
                y[a - self.n:b - self.n] += x[a - at:b - at]
        self.n += frames
        w = np.zeros((frames, 2), dtype=np.int64)
        w[:, 0] = y.astype(np.int64)
        return ((w & 0xFFFFFF) << 8).astype("<u4").tobytes()

    def __call__(self, frames):
        w = np.frombuffer(self.raw(frames), "<i4").reshape(-1, 2) >> 8
        return [tuple(int(v) for v in f) for f in w]


def genera(texto, hz):
    f = tempfile.mktemp(suffix=".s16")
    subprocess.run([PC, "genera", str(MODO), texto, str(hz), f], check=True, stderr=subprocess.DEVNULL)
    x = np.fromfile(f, "<i2").astype(float)
    os.unlink(f)
    X = np.fft.rfft(x)                          # a 48 kHz, sin imagenes
    return np.fft.irfft(np.concatenate([X, np.zeros(len(x) * 3 + 1 - len(X))]), len(x) * 6) * 6 * 256 * 0.25 * 10 ** ((snr - 37) / 20)


def parecido(b, texto, modo, hz):
    """1 = la misma onda (aparte de la fase) que la de referencia de Decodium / WSJT-X, tests/test_ft8_rx.c"""
    f = tempfile.mktemp(suffix=".s16")
    subprocess.run([PC, "genera", str(modo), texto, str(hz), f], check=True, stderr=subprocess.DEVNULL)
    x = np.fromfile(f, "<i2").astype(float)
    os.unlink(f)
    N = len(b) + len(x)
    X, B = np.fft.fft(x, N), np.fft.fft(b.astype(float), N)
    X[N // 2:] = 0
    c = np.abs(np.fft.ifft(B * np.conj(X))) * 2
    return c.max() / np.sqrt((x ** 2).sum() * (b.astype(float) ** 2).sum())


def descifra(x):
    f = tempfile.mktemp(suffix=".s16")
    np.asarray(x, "<i2").tofile(f)
    o = subprocess.run([PC, "descifra", str(MODO), f], capture_output=True, text=True).stdout
    os.unlink(f)
    return [l.split(" ", 2) for l in o.splitlines()]


def main():
    global MODO, TURNO
    t0 = time.time()
    sd = DEST / "sd.img"
    sd.unlink(missing_ok=True)
    m = run7300.machine((OUT / "flash_a.bin").read_bytes())
    m.bus.riic[2].targets.memory[0x50] = bytearray((p.EMU / "work/ic7300/eeprom_after_init.bin").read_bytes())
    card = insert_sd(m, sd, 1 << 30)
    fs = Fat32.open(card.image)
    fs.write_file("IC-7300/MODS/FT8.ICM", (OUT / "MODS/FT8.ICM").read_bytes())
    fs.write_file("IC-7300/MODS/LIST.TXT", b"FT8.ICM\r\n")
    fs.write_file("IC-7300/FT8.SET", "".join(f"{k}={v}\r\n" for k, v in [("mode", sys.argv[1])] + [("tx_hz", o[5:]) for o in OPC if o.startswith("tono=")]).encode() + (b"" if FABRICA else b"mycall=EA2OY\r\nmygrid=IN91\r\nutc_offset=0\r\n"))
    fs.write_file("IC-7300/LINCE.SET", b"lang=es\r\n")
    corta = b"RIFF" + (36 + 8000).to_bytes(4, "little") + bytes.fromhex("57415645666d74201000000001000100401f0000803e00000200100064617461") + (8000).to_bytes(4, "little") + bytes(range(250)) * 32
    if "grabacion" in OPC:
        fs.write_file("IC-7300/VoiceTx/voicetx8.wav", corta)
    elif "sin-carpeta" not in OPC:
        fs.mkdir("IC-7300/VoiceTx")
    R, M = simbolos(OUT / "obj/resident.elf"), simbolos(next(q for q in (OUT / "obj").glob("*.elf") if q.name != "resident.elf" and "slot_seq" in simbolos(q)))
    u32 = lambda a: int.from_bytes(m.uc.mem_read(a, 4), "little")

    visto = [0, ""]

    def log():
        n, d = u32(R["ic__log"] + 4), bytes(m.uc.mem_read(R["ic__log"] + 8, 2048))
        nuevo = n - visto[0]
        if nuevo:
            t = (d[:n] if n <= 2048 else d[n % 2048:] + d[:n % 2048])[-min(nuevo, 2048):]
            visto[0], visto[1] = n, visto[1] + t.decode("ascii", "replace")
        return visto[1]

    def ms(n):
        fin = u32(p.MS) + n
        while u32(p.MS) < fin:
            m.run(20_000_000)

    def foto(nombre):
        frame(m).save(DEST / f"{nombre}.png")

    def paso(s):
        print(f"[{time.time() - t0:5.0f} s] {s}", flush=True)

    def fin(ok, s):
        foto("fin")
        (DEST / "registro.txt").write_text(log(), encoding="utf-8")
        paso(s)
        print("RESULTADO:", sys.argv[1:], "PASS" if ok else "FAIL")
        raise SystemExit(0 if ok else 1)

    def espera(texto, limite):
        f = u32(p.MS) + limite
        while texto not in log():
            if u32(p.MS) >= f:
                fin(False, f"no aparece {texto!r}\n{log()[-1500:]}")
            ms(50)

    def toca(x, y, dur=120):
        run7300.touch(m, x, y, True); ms(dur); run7300.touch(m, x, y, False); ms(250)

    run7300.power_on_at_standby(m)
    m.run(2_400_000_000)
    espera("loader.listed", 8000)
    aire = Aire()
    m.bus.ssif.sources[0] = aire
    p.activar_audio(m)
    v = m.bus.front.table[13]
    run7300.front_set(m, {13: v | 0x40}); ms(1500); run7300.front_set(m, {13: v}); ms(500)
    foto("1_lista")
    toca(200, 50)
    espera("ft8.voice_ready", 30000)
    ms(500)
    foto("2_app")
    paso("app en marcha: " + " ".join(l for l in log().split() if l.startswith("ft8."))[-700:])
    toca(240, 200)
    ms(600)
    foto("3_panel")
    if "ft8.panel_open" not in log():
        fin(False, "el panel no se abre")
    # transmision: las muestras que la radio da a su DSP
    tx = []

    def en_tx(uc, addr, size, ud):
        if u32(M["tx_active"]):
            tx.append((u32(M["wr"]), bytes(uc.mem_read(uc.reg_read(UC_ARM_REG_R0), 12))))
    m.uc.hook_add(unicorn.UC_HOOK_CODE, en_tx, begin=TX_BL, end=TX_BL)
    if FABRICA:                                 # CQ sin indicativo: teclado, y nada al aire
        toca(226, 247)
        ms(1500)
        foto("3b_pide")
        if u32(M["page"]) != 2 or u32(M["state"]) or tx or "ft8.ask_call" not in log():
            fin(False, "sin indicativo no lo pide, o transmite")
        toca(400, 247)                          # OK con el campo vacio: sigue pidiendo
        if u32(M["page"]) != 2:
            fin(False, "acepta un indicativo vacio")
        for c in YO:
            if c == "O":                        # EA2, a medias: el OK no lo acepta
                toca(400, 247)
                if u32(M["page"]) != 2:
                    fin(False, "acepta medio indicativo")
            f = next(i for i, l in enumerate(TECLAS) if c in l)
            toca(4 + TECLAS[f].index(c) * (TK_AN + 2) + TK_AN // 2, TK_Y + f * (TK_AL + 4) + TK_AL // 2)
        foto("3c_escrito")
        toca(400, 247)
        ms(500)
        foto("3c_locator")
        if u32(M["page"]) != 2 or u32(M["kb_item"]) != 1:
            fin(False, "tras el indicativo no pide el locator")
        toca(46, 247)                           # VOLVER: se queda sin locator, pero el indicativo se guarda
        espera("ft8.cfg_saved", 5000)
        ms(500)
        foto("3d_guardado")
        if u32(M["page"]) or u32(M["state"]) or tx:
            fin(False, "al guardar el indicativo no vuelve al panel, o transmite solo")
        paso("pide el indicativo y lo guarda sin transmitir")
    if CASO == "llama":
        toca(226, 247)
    sec, oido, decir, turnos, dichos, tocada, ondas = u32(M["slot_seq"]), [], None, 0, [], 0, []
    mia = None                                  # paridad de la estacion simulada
    if CASO == "contesta":
        decir, mia = f"CQ {EL} IN73", 0
    antes = 0
    ultima, seq, fines = (u32(M["slot_mark"]), u32(M["slot_parity"])), u32(M['last_seq']), []     # ya puede emitir en el turno en curso
    retraso = 500 + hora + (300 if MODO == 2 else 0)      # Decodium arranca algo tarde
    limite = u32(p.MS) + (260000, 160000, 100000)[MODO]
    while u32(p.MS) < limite:
        ms(20)
        if PARA and len(tx) > 2000:
            paso("STOP TX a media transmision; estado de la radio " + str(m.uc.mem_read(0x203903F0, 1)[0]))
            toca(328, 247)
            ms(500)
            n, est = len(tx), m.uc.mem_read(0x203903F0, 1)[0]
            ms(TURNO // 8 * 3)
            fin(est == 0 and len(tx) == n and u32(M["state"]) == 0 and not u32(M["pend_valid"]), f"despues: estado {est}, muestras nuevas {len(tx) - n}")
        if CAMBIA and MODO == 1 and "time_adj_ms" in log():
            ms(1500)
            toca(134, 247)
            espera("ft8.mode=00000002", 5000)
            MODO, TURNO, turnos, sec = 2, 30000, 0, u32(M["slot_seq"])
            aire.cosas.clear()
            antes = log().count(f"CQ {EL} IN73")
            paso("boton de modo: FT2")
            continue
        if u32(M['last_seq']) != seq:            # lista nueva: cuanto tarda desde el fin del turno
            seq = u32(M['last_seq'])
            if seq % 2 == 0:
                fines.append((u32(M['wr']) - u32(M['slot_mark'])) // 8)
        if u32(M["slot_seq"]) == sec:
            # una linea con CQ en la lista: tocarla dos veces la contesta
            if CASO == "contesta" and tocada < 3 and u32(M["state"]) == 0 and f"CQ {EL}" in log() and not solo_oir and "ft8.answer" not in log():
                tocada += 1
                foto("4_cq_oido")
                toca(200, 32); toca(200, 32)
                paso("CQ en pantalla: tocada dos veces")
            continue
        sec = u32(M["slot_seq"])
        turnos += 1
        marca, par = u32(M["slot_mark"]), u32(M["slot_parity"])
        if len(tx) > 200:                       # lo que la app acaba de transmitir (unas pocas son ya del turno que empieza)
            b = np.frombuffer(b"".join(x for _, x in tx), "<i2")
            ini = (tx[0][0] - ultima[0]) & 0xFFFFFFFF
            nz = np.flatnonzero(b)
            y = np.zeros(TURNO + 8000, "<i2")
            y[ini:ini + len(b)] = b[:max(0, len(y) - ini)]
            r = descifra(y)
            hz = int(([x for x in log().split() if x.startswith("ft8.tx_free_hz=")] or ["=5DC"])[-1].split("=")[1], 16)     # el hueco que ha elegido
            q = parecido(b, r[0][2], MODO, hz) if r else 0
            ondas.append(q)
            paso(f"la radio transmite (paridad {ultima[1]}, {hz} Hz, empieza a {(ini + (nz[0] if len(nz) else 0)) / 8:.0f} ms, {len(nz) / 8000:.2f} s, onda {q:.4f}, pico {np.abs(b.astype(int)).max()}): {r}")
            dichos.append((ultima[1], (ini + nz[0]) / 8 if len(nz) else -1, r))
            tx.clear()
            for hz, dt, texto in r:
                t = texto.replace("<", "").replace(">", "").split()
                if t[0] == "CQ" and t[1] == YO:
                    mia, decir = 1 - ultima[1], f"{YO} {EL} IN73"
                elif t[0] == EL and t[1] == YO:
                    x = t[2] if len(t) > 2 else ""
                    decir = {"RR73": f"{YO} {EL} 73", "73": None}.get(x, f"{YO} {EL} RR73" if x[:1] == "R" else
                                                                         f"{YO} {EL} R-07" if x and x[0] in "+-" else f"{YO} {EL} -07")
        ultima = (marca, par)
        if solo_oir and turnos > solo_oir:
            break
        if "ft8.log_written" in log() and decir in (None, f"{YO} {EL} 73") and not tx:
            ms(TURNO // 8)
            break
        if decir and (par == mia if hora >= 0 else par != mia):     # reloj adelantado: se prepara un turno antes
            adj = (u32(M['slot_adj']) ^ 0x80000000) - 0x80000000      # la estacion va con el reloj, no con el ajuste
            at = aire.n + ((TURNO if hora < 0 else 0) + (500 + hora if CAMBIA else retraso) * 8 - adj - ((u32(M["wr"]) - marca) & 0xFFFFFFFF)) * 6
            for d in range(5 if hora else 1):   # con hora=: varias estaciones, para que la app ajuste el reloj
                aire.cosas.append((at, genera(decir if not d else f"CQ EA{d + 2}AAA IN7{d}", 1200 + 250 * d)))
            paso(f"la estacion transmite (paridad {par}): {decir}")
    ms(300)
    foto("5_final")
    l = log()
    paso(f"lista lista, ms desde el cambio de turno: {fines}")
    paso("decode_ms " + " ".join(x.split("=")[1] for x in l.split() if x.startswith("ft8.decode_ms")) + " | heap " + " ".join(x for x in l.split() if x.startswith("ft8.heap_left")))
    if solo_oir:
        paso("ajustes " + " ".join(x for x in l.split() if "time_adj" in x))
        n = l.count(f"CQ {EL} IN73") - antes
        adjs = [(int(x.split("=")[1], 16) ^ 0x80000000) - 0x80000000 for x in l.split() if x.startswith("ft8.time_adj_ms")]
        quiere = hora + (300 if sys.argv[1] == "FT2" else 0)      # en FT2 las estaciones salen algo tarde: se deja como esta
        bien = all(abs(a - quiere) < 60 for a in adjs) and (bool(adjs) or not hora or (sys.argv[1] == "FT2" and quiere > -150)) and (not CAMBIA or MODO == 2)
        fin(bien and "ft8.overrun" not in l and n >= solo_oir // 2 - (hora < 0), f"CQ oido {n} veces en {turnos} turnos")
    toca(46, 247)                               # CLOSE
    v = m.bus.front.table[13]
    run7300.front_set(m, {13: v | 0x40}); ms(1500); run7300.front_set(m, {13: v}); ms(500)
    toca(200, 50)                               # otra vez en la lista: se para
    espera("ft8.stopped", 5000)
    ms(6000)
    fs = Fat32.open(card.image)

    def lee(f):
        try:
            return fs.read_file(f)
        except Exception:
            return None
    adi = lee("IC-7300/FT8LOG.ADI")
    paso("log de la SD:\n" + (adi or b"(no hay)").decode("ascii", "replace"))
    ok = bool(adi) and f"<CALL:6>{EL}".encode() in adi and b"<GRIDSQUARE:4>IN73" in adi and b"<RST_RCVD:3>-07" in adi
    if MODO:
        ok = ok and f"<MODE:4>MFSK <SUBMODE:3>{sys.argv[1]}".encode() in adi
    ok = ok and bool(dichos) and all(r for _, _, r in dichos) and len({q for q, _, _ in dichos}) == 1
    ok = ok and min(ondas) > 0.99
    ok = ok and ((b"MY_GRIDSQUARE" not in adi and b"<TIME_ON:6>21" in adi) if FABRICA else (b"<MY_GRIDSQUARE:4>IN91" in adi and b"<TIME_ON:6>22" in adi))
    voz = lee("IC-7300/VoiceTx/voicetx8.wav")
    paso(f"T8 al salir: {'nada' if voz is None else len(voz)}")
    ok = ok and voz == (corta if "grabacion" in OPC else None)
    fin(ok, "fin")


if __name__ == "__main__":
    main()
