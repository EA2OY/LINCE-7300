# SPDX-License-Identifier: GPL-2.0-only
"""Prueba NAVTEX en la IC-7300 emulada, de principio a fin y sin transmitir nada.

Arranca el firmware con cargador (work/out/flash_a.bin) con una SD virtual, abre la app como lo haria el
usuario (QUICK mantenido y toque en la lista), mete una emision NAVTEX con ruido por el audio de recepcion
y comprueba el archivo que queda en la SD. Las capturas quedan en work/prueba.

    base/venv/Scripts/python herramientas/probar_navtex.py [anadir]
"""
import os, re, subprocess, sys, time
from pathlib import Path

RAIZ = Path(__file__).resolve().parents[1]
EMU = RAIZ / "base" / "ic705-emulator"
OUT = RAIZ / next((a for a in sys.argv[1:] if a.startswith("work")), "work/out") if __name__ == "__main__" else RAIZ / "work/out"
DEST = RAIZ / "work" / "prueba"
sys.path.insert(0, str(EMU))
os.chdir(EMU)
import numpy as np
from emu_unicorn import run7300
from emu_unicorn.gui import shown as frame
from emu_unicorn.run import insert_sd
from tools.rza1h.fat32 import Fat32
from tools.rza1h.ssif import samples_source

MENSAJE = "ZCZC EA47\nMAR GRUESA 35 KT\nNNNN\n"
MS = 0x203903C4                      # contador de milisegundos del firmware


def emision(texto, fc=1715.0, snr_db=12.0, fase=10):
    """SITOR-B a 48 kHz, 24 bits. La tabla se lee del propio decodificador."""
    src = (RAIZ / "mods/navtex/src/navtex.c").read_text(encoding="utf-8")
    ltr, fig = {" ": 0x5C}, {" ": 0x5C}
    for c, a, b in re.findall(r"\{ 0x([0-9A-F]{2})u, '([A-Z])', (0|'.+?')", src):
        ltr[a] = int(c, 16)
        if b != "0" and len(b) == 3:
            fig[b[1]] = int(c, 16)
    plano, figs = [0x5A], False
    for ch in texto:
        if ch == "\n":
            plano += [0x78, 0x6C]
            continue
        quiere = figs if ch == " " else ch not in ltr
        if quiere != figs:
            plano.append(0x36 if quiere else 0x5A)
            figs = quiere
        plano.append((fig if figs else ltr)[ch])
    plano += [0x0F] * 6
    huecos = [0x0F, 0x66] * fase
    for k in range(len(plano) + 3):
        huecos += [plano[k] if k < len(plano) else 0x0F, plano[k - 2] if 0 <= k - 2 < len(plano) else 0x66]
    bits = np.array([(w >> b) & 1 for w in huecos for b in range(7)])
    f = np.repeat(np.where(bits, fc - 85, fc + 85), 480)
    x = 0.3 * np.sin(2 * np.pi * np.cumsum(f) / 48000)
    # ruido limitado a la banda de audio (3 kHz), SNR medida en 300 Hz
    r = np.fft.rfft(np.random.default_rng(7).normal(size=len(x)))
    r[np.fft.rfftfreq(len(x), 1 / 48000) > 3000] = 0
    r = np.fft.irfft(r, len(x))
    r *= np.sqrt(0.045 / 10 ** (snr_db / 10) * 10) / r.std()
    return [int(v) for v in np.clip((x + r) * (1 << 23), -(1 << 23), (1 << 23) - 1)]


def activar_audio(m):
    """Solo en el emulador. El firmware 1.43 espera flancos del reloj de audio en P2_9 y P3_5 (0x20060058)
    y despues pone a 1 la bandera 0x2039038C. El modelo de la IC-7300 no conecta esas patillas, y si se
    conectan, hasta el firmware original se para al arrancar (error 2 de su sistema operativo). Con la
    radio ya en marcha y el DMA de audio activo, se pone aqui esa bandera."""
    m.uc.mem_write(0x2039038C, b"\x01")


def main():
    DEST.mkdir(parents=True, exist_ok=True)
    sd = DEST / "sd.img"
    sd.unlink(missing_ok=True)
    t0 = time.time()
    m = run7300.machine((OUT / "flash_a.bin").read_bytes())
    m.bus.riic[2].targets.memory[0x50] = bytearray((EMU / "work/ic7300/eeprom_after_init.bin").read_bytes())
    card = insert_sd(m, sd, 1024 * 1024 * 1024)     # con 256 MB la radio la toma por FAT16
    fs = Fat32.open(card.image)
    for f in (OUT / "MODS").iterdir():
        if f.name == "NAVTEX.ICM":
            fs.write_file(f"IC-7300/MODS/{f.name}", f.read_bytes())
    fs.write_file("IC-7300/MODS/LIST.TXT", b"NAVTEX.ICM\r\n")
    fs.write_file("IC-7300/LINCE.SET", b"lang=es\r\n")
    previo = "ANTERIOR\r\n" if "anadir" in sys.argv else ""      # ya hay un archivo: la app debe anadir
    if previo:
        fs.write_file("IC-7300/NAVTEX.TXT", previo.encode())
    nm = subprocess.run([str(RAIZ / "base/arm/bin/arm-none-eabi-nm"), str(OUT / "obj/resident.elf")],
                        capture_output=True, text=True, check=True).stdout
    sim = {l.split()[-1]: int(l.split()[0], 16) for l in nm.splitlines() if len(l.split()) == 3}
    u32 = lambda a: int.from_bytes(m.uc.mem_read(a, 4), "little")

    def log():
        n, d = u32(sim["ic__log"] + 4), bytes(m.uc.mem_read(sim["ic__log"] + 8, 2048))
        return (d[:n] if n <= 2048 else d[n % 2048:] + d[:n % 2048]).decode("ascii", "replace")

    def ms(n):
        fin = u32(MS) + n
        while u32(MS) < fin:
            m.run(20_000_000)

    def foto(nombre):
        frame(m).save(DEST / f"{nombre}.png")       # capas mezcladas, como en la pantalla de la radio

    def espera(texto, limite):
        fin = u32(MS) + limite
        while texto not in log():
            if u32(MS) >= fin:
                foto("fallo")
                sys.exit(f"FALLO: no aparece {texto!r}. Registro:\n{log()}")
            ms(100)

    def paso(s):
        print(f"[{time.time() - t0:5.0f} s] {s}", flush=True)

    run7300.power_on_at_standby(m)
    m.run(2_400_000_000)
    espera("loader.listed", 8000)
    foto("1_arranque")
    paso("arrancada. Registro:\n" + log())
    v = m.bus.front.table[13]
    run7300.front_set(m, {13: v | 0x40})        # QUICK mantenido
    ms(1500)
    run7300.front_set(m, {13: v})
    ms(500)
    foto("2_lista")
    run7300.touch(m, 200, 50, True)
    ms(120)
    run7300.touch(m, 200, 50, False)
    espera("navtex.on", 8000)
    ms(500)
    foto("3_navtex")
    paso("NAVTEX abierta; empieza la emision")
    audio = emision(MENSAJE)
    activar_audio(m)
    m.bus.ssif.sources[0] = samples_source(audio, lead=4800)
    for i in range(int(len(audio) / 48000) + 2):
        ms(1000)
    foto("4_recibido")
    paso("fin de la emision")
    ms(1500)
    fs = Fat32.open(card.image)
    try:
        texto = fs.read_file("IC-7300/NAVTEX.TXT").decode("ascii", "replace")
    except Exception as e:
        texto = f"(sin archivo: {e!r})"
    paso("archivo de la SD:\n" + texto + "\nRegistro:\n" + log())
    ok = texto.startswith(previo) and MENSAJE.strip().replace("\n", "\r\n") in texto
    print("RESULTADO:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
