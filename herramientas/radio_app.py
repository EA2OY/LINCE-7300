# SPDX-License-Identifier: GPL-2.0-only
"""Una IC-7300 emulada con una sola de nuestras apps en la SD, para las pruebas de cada app."""
import os, subprocess, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import probar_navtex as p
import numpy as np
from emu_unicorn import run7300
from emu_unicorn.gui import shown as frame
from emu_unicorn.run import insert_sd
from tools.rza1h.fat32 import Fat32


def simbolos(elf):
    o = subprocess.run([str(p.RAIZ / "base/arm/bin/arm-none-eabi-nm"), str(elf)], capture_output=True, text=True, check=True).stdout
    return {l.split()[-1]: int(l.split()[0], 16) for l in o.splitlines() if len(l.split()) == 3}


class Aire:
    """Audio de recepcion: ruido y, encima, lo que se ponga con suena()."""
    def __init__(self, ruido=60):
        self.n, self.cosas, self.ruido, self.rng = 0, [], ruido, np.random.default_rng(3)

    def raw(self, frames):
        y = self.rng.normal(size=frames) * self.ruido * 256
        for at, x in self.cosas:
            a, b = max(self.n, at), min(self.n + frames, at + len(x))
            if a < b:
                y[a - self.n:b - self.n] += x[a - at:b - at]
        self.n += frames
        w = np.zeros((frames, 2), dtype=np.int64)
        w[:, 0] = np.clip(y, -8388608, 8388607).astype(np.int64)
        return ((w & 0xFFFFFF) << 8).astype("<u4").tobytes()

    def __call__(self, frames):
        w = np.frombuffer(self.raw(frames), "<i4").reshape(-1, 2) >> 8
        return [tuple(int(v) for v in f) for f in w]


class Radio:
    def __init__(self, app, marca, dest, out="work/out", archivos=(), ruido=60, todas=False, idioma=True):
        """app: archivo .ICM; marca: una variable global que solo tiene esa app; archivos: (ruta en la SD, bytes)"""
        self.t0, self.out, self.dest = time.time(), p.RAIZ / out, p.RAIZ / "work/prueba" / (dest + ("_grande" if os.environ.get("GRANDE") else ""))
        self.dest.mkdir(parents=True, exist_ok=True)
        (self.dest / "sd.img").unlink(missing_ok=True)
        m = self.m = run7300.machine((self.out / "flash_a.bin").read_bytes())
        m.bus.riic[2].targets.memory[0x50] = bytearray((p.EMU / "work/ic7300/eeprom_after_init.bin").read_bytes())
        self.card = insert_sd(m, self.dest / "sd.img", 1 << 30)
        fs = self.fs()
        fs.write_file(f"IC-7300/MODS/{app}", (self.out / "MODS" / app).read_bytes())
        fs.write_file("IC-7300/MODS/LIST.TXT", (self.out / "MODS/LIST.TXT").read_bytes() if todas else app.encode() + b"\r\n")
        if todas:                               # las de verdad, con su lista; la prueba elige
            for f in (self.out / "MODS").iterdir():
                if f.name not in (app, "LIST.TXT"):
                    fs.write_file(f"IC-7300/MODS/{f.name}", f.read_bytes())
        if idioma and not any("LINCE.SET" in n for n, _ in archivos):     # si no, ingles, como de fabrica
            archivos = [*archivos, ("IC-7300/LINCE.SET", b"lang=es\r\n")]
        for n, b in archivos:                   # GRANDE=1: con la pantalla grande y el texto verde, para mirar las fotos
            fs.write_file(n, b + (b"big=1\r\ngreen=1\r\n" if "LINCE.SET" in n and os.environ.get("GRANDE") else b""))
        self.R = simbolos(self.out / "obj/resident.elf")
        k = (self.out / "MODS/LIST.TXT").read_text().split().index(app)       # el mapa de esta app: van en el orden de la lista
        suyo = self.out / f"obj/m{k}/module.elf"
        self.M = simbolos(suyo) if suyo.exists() else {}
        if marca not in self.M:                 # una compilacion de una sola app, o con otro orden
            self.M = next(s for s in map(simbolos, (self.out / "obj").rglob("*.elf")) if marca in s)
        self.visto = [0, ""]
        run7300.power_on_at_standby(m)
        m.run(2_400_000_000)
        self.espera("loader.listed", 8000)
        self.aire = Aire(ruido)
        m.bus.ssif.sources[0] = self.aire
        p.activar_audio(m)
        self.lista()
        if not todas:
            self.toca(200, 50)

    def lista(self):
        """mantener QUICK: abre la lista de apps"""
        m = self.m
        v = m.bus.front.table[13]
        run7300.front_set(m, {13: v | 0x40}); self.ms(1500); run7300.front_set(m, {13: v}); self.ms(500)

    def fs(self): return Fat32.open(self.card.image)
    def pon_hora(self, h, mi, s=0, dia=24, mes=12, ano=26):
        """copia que el programa guarda del reloj (BCD): el del emulador no anda y arranca con basura"""
        d = lambda v: v // 10 << 4 | v % 10
        for i, v in ((0, d(ano)), (1, d(mes)), (2, d(dia)), (3, 1), (4, d(h)), (5, d(mi)), (6, d(s))):
            self.m.uc.mem_write(0x2039031F + i, bytes([v]))

    def u32(self, a): return int.from_bytes(self.m.uc.mem_read(a, 4), "little")
    def u8(self, a): return self.m.uc.mem_read(a, 1)[0]

    def var(self, n, signo=False):
        """una variable de la app (el cargador la mueve: ic__mod_delta)"""
        v = self.u32((self.M[n] + self.u32(self.R["ic__mod_delta"])) & 0xFFFFFFFF)
        return v - (1 << 32) if signo and v >> 31 else v

    def mem(self, n, k):
        """k octetos de una variable de la app"""
        return bytes(self.m.uc.mem_read((self.M[n] + self.u32(self.R["ic__mod_delta"])) & 0xFFFFFFFF, k))

    def log(self):
        R = self.R["ic__log"]
        n, d = self.u32(R + 4), bytes(self.m.uc.mem_read(R + 8, 2048))
        k = n - self.visto[0]
        if k:
            t = (d[:n] if n <= 2048 else d[n % 2048:] + d[:n % 2048])[-min(k, 2048):]
            self.visto = [n, self.visto[1] + t.decode("ascii", "replace")]
        return self.visto[1]

    def ms(self, n):
        fin = self.u32(p.MS) + n
        while self.u32(p.MS) < fin:
            self.m.run(20_000_000)
        self.log()

    def foto(self, n): frame(self.m).save(self.dest / f"{n}.png")
    def paso(self, *a): print(f"[{time.time() - self.t0:5.0f} s]", *a, flush=True)

    def primer_idioma(self, debe, pag, en, menu=(440, 258)):
        """la primera vez: la app sale en ingles, sin preguntar nada, y en su menu se cambia"""
        self.foto("1_primera"); debe(self.var(pag) == 0 and self.var("idioma") == 1, "de fabrica, en ingles y sin preguntar")
        self.toca(*menu); self.ms(900); self.toca(100, 180); self.ms(900); self.foto("1b_idioma"); self.toca(120 if en else 350, 83); self.ms(1200)
        debe(self.var(pag) in (0, 3) and self.var("idioma") == en, "idioma elegido en el menu")

    def espera(self, texto, limite):
        f = self.u32(p.MS) + limite
        while texto not in self.log():
            if self.u32(p.MS) >= f:
                self.foto("fallo")
                sys.exit(f"RESULTADO: FAIL, no aparece {texto!r}\n{self.log()[-1500:]}")
            self.ms(50)

    def toca(self, x, y, dur=120, luego=300):
        run7300.touch(self.m, x, y, True); self.ms(dur); run7300.touch(self.m, x, y, False); self.ms(luego)

    def arrastra(self, x0, y0, x1, y1):
        run7300.touch(self.m, x0, y0, True); self.ms(80)
        for k in range(1, 6):
            run7300.touch(self.m, x0 + (x1 - x0) * k // 5, y0 + (y1 - y0) * k // 5, True); self.ms(60)
        run7300.touch(self.m, x1, y1, False); self.ms(300)

    def tecla(self, byte, bit, dur=120, luego=400):
        v = self.m.bus.front.table[byte]
        run7300.front_set(self.m, {byte: v | 1 << bit}); self.ms(dur); run7300.front_set(self.m, {byte: v}); self.ms(luego)

    def suena(self, x12, nivel=0.25, dentro_ms=200):
        """audio a 12 kHz (amplitud 1) dentro de dentro_ms"""
        N = len(x12)
        X = np.fft.rfft(x12)
        x = np.fft.irfft(np.concatenate([X, np.zeros(N * 2 + 1 - len(X))]), N * 4) * 4 * nivel * 8388608
        self.aire.cosas = [(self.aire.n + dentro_ms * 48, x)]
        return len(x) / 48 + dentro_ms
