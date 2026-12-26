# SPDX-License-Identifier: GPL-2.0-only
"""Arranque del firmware modificado con tarjetas malas: la radio debe arrancar igual y rechazar solo lo estropeado.
    base/venv/Scripts/python herramientas/probar_tarjeta.py sin-tarjeta|sin-lista|lista-basura|byte|cortado|otra-clave|activo-malo"""
import json, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import probar_navtex as p
from emu_unicorn import run7300
from emu_unicorn.run import insert_sd
from tools.rza1h.fat32 import Fat32
import hmac, hashlib, zlib
caso = sys.argv[1]
m = run7300.machine((p.OUT / "flash_a.bin").read_bytes())
m.bus.riic[2].targets.memory[0x50] = bytearray((p.EMU / "work/ic7300/eeprom_after_init.bin").read_bytes())
if caso != "sin-tarjeta":
    d = p.DEST / f"tarjeta_{caso}"; d.mkdir(parents=True, exist_ok=True)
    (d / "sd.img").unlink(missing_ok=True)
    card = insert_sd(m, d / "sd.img", 1 << 30)
    f = {x.name: x.read_bytes() for x in (p.OUT / "MODS").iterdir()}
    a = bytearray(f["FT8.ICM"])
    if caso == "sin-lista": del f["LIST.TXT"]
    if caso == "lista-basura": f["LIST.TXT"] = b"\xff\x00\x01../../X\r\n" + b"A" * 700 + b"\r\nNOEXISTE.ICM\r\n"
    if caso == "byte": a[len(a) // 2] ^= 1
    if caso == "cortado": a = a[:len(a) // 2]
    if caso == "otra-clave":                    # CRC bien, firma hecha con otra clave
        b = bytearray(a); b[0x40:0x60] = bytes(32)
        a[0x40:0x60] = hmac.new(b"otra clave".ljust(32, b"\0"), bytes(b), hashlib.sha256).digest()
    if caso == "activo-malo": f["ACTIVE.TXT"] = b"FT8.ICM\r\n"; a[len(a) // 2] ^= 1
    f["FT8.ICM"] = bytes(a)
    for n, x in f.items():
        Fat32.open(card.image).write_file(f"IC-7300/MODS/{n}", x)
u32 = lambda a: int.from_bytes(m.uc.mem_read(a, 4), "little")
sim = json.loads((p.OUT / "report.json").read_text())["symbols"]
v = lambda n: u32(int(sim[n], 16))
run7300.power_on_at_standby(m)
m.run(4_000_000_000)
a = u32(p.MS); m.run(400_000_000); vivo = u32(p.MS) > a and m.uc.mem_read(0x2039030F, 1)[0] == 1
n, L = v("ic__log"), int(sim["ic__log"], 16)
reg = bytes(m.uc.mem_read(L + 8, 2048)).split(b"\0")[0].decode("ascii", "replace")
quiere = {"sin-tarjeta": 0, "sin-lista": 0, "lista-basura": 0}.get(caso, sum(1 for _ in (p.OUT / "MODS").glob("*.ICM")) - 1)      # todas menos la estropeada
print(caso, "arranca y sigue viva:", vivo, "apps listadas:", v("ic__sd_count"), "cargada:", v("ic__sd_loaded"))
print("  ", " | ".join(x for x in reg.replace("\r", "").split("\n") if "loader" in x))
ok = vivo and v("ic__sd_count") == quiere and v("ic__sd_loaded") == 0xFFFFFFFF and m.bus.gpu.total >= 9874
print("RESULTADO:", caso, "PASS" if ok else "FAIL")
