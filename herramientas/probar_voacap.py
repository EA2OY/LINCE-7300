# SPDX-License-Identifier: GPL-2.0-only
"""VOACAP en la radio emulada, con un ESP32 de mentira (fetchBandConditions.pl y wwv.txt).
    base/venv/bin/python herramientas/probar_voacap.py [carpeta] [en]"""
import struct, sys, urllib.parse
from pathlib import Path
from radio_app import Radio
from marco_prueba import teclea
from esp32_falso import Esp32
import probar_navtex as p

a = [x for x in sys.argv[1:] if x != "en"]
OUT, EN = (a[0] if a else "work/out"), "en" in sys.argv
mal = []
def debe(c, t):
    r.paso("bien:" if c else "MAL:", t)
    if not c: mal.append(t)

R7 = Path(__file__).resolve().parents[1]
r = Radio(
    "VOACAP.ICM", "voa_est", "voacap" + ("_en" if EN else ""), OUT,
    [
        ("IC-7300/MODS/BUS.TXT", b"3"),
        ("IC-7300/LINCE.SET", (b"lang=en" if EN else b"lang=es") + b"\r\nmycall=EA2TEST\r\nmygrid=IN80\r\n"),
        ("IC-7300/FT8/CTY.BIN", (R7 / "mods/ft8/CTY.BIN").read_bytes()),
    ],
)
r.pon_hora(9, 30, 0, 24, 12, 26)      # mi_utc=1 -> 08:30 UTC, 24-12-2026
e = Esp32(r, hora=1798101000.0)
e.paginas["wwv.txt"] = b"Solar flux 145 and estimated planetary A-index 12.\nThe estimated planetary K-index at 0600 UTC on 24 December was 2.33.\n"

voa_reqs = []
def resp_voa(url):
    voa_reqs.append(url)
    filas = ["0.00,0.00,0.00,0.15,0.04,0.00,0.00,0.00,0.00", "50W,FT8,TOA>3,SP,S=74"]
    for h in range(1, 24):
        if h == 8:
            filas.append("8 0.00,0.00,0.05,0.12,0.45,0.79,0.62,0.34,0.14")
        elif h == 14:
            filas.append("14 0.00,0.02,0.18,0.41,0.83,0.52,0.22,0.05,0.00")
        else:
            filas.append(f"{h} 0.00,0.00,0.02,0.15,0.28,0.10,0.02,0.00,0.00")
    filas.append("0 0.00,0.00,0.00,0.15,0.04,0.00,0.00,0.00,0.00")
    return ("\r\n".join(filas) + "\r\n").encode()

e.paginas["fetchBandConditions.pl"] = resp_voa

r.espera("voacap.listo", 8000)
r.espera("voacap.ent", 8000)

def espera_mapa():
    r.ms(200)
    while r.var("o_y", True) >= 0 or r.var("rehaz"):
        r.ms(50)
    r.ms(400)

espera_mapa()
for _ in range(40):
    if r.var("sol_sfi") == 145:
        break
    r.ms(200)
r.ms(400)
r.foto("mapa")
debe(r.var("n_ent") > 300, f"entidades DXCC cargadas: {r.var('n_ent')}")
debe(r.var("sol_sfi") == 145, f"SFI de NOAA: {r.var('sol_sfi')}")
debe(r.u32(r.R["ic__input_grab"]) == 0, "dial libre al abrir")

# 1. Cambiar estacion en ESTACION: grilla IN92, potencia 50W, antena Yagi, modo FT8
r.toca(150, 256, 90, 400)             # abre menu ESTACION
r.foto("estacion")
r.toca(150, 81, 90, 400)              # Grilla
teclea(r, "in92", borra=4)
r.ms(400)
espera_mapa()

r.toca(150, 256, 90, 400)             # ESTACION -> Potencia -> 50 W (idx 3)
r.toca(150, 115, 90, 400)
r.toca(170, 135, 90, 400)

r.toca(150, 256, 90, 400)             # ESTACION -> Antena -> Yagi (idx 2)
r.toca(150, 149, 90, 400)
r.toca(170, 119, 90, 400)

r.toca(150, 256, 90, 400)             # ESTACION -> Modo -> FT8 (idx 2)
r.toca(150, 183, 90, 400)
r.toca(170, 101, 90, 1200)

cfg_raw = r.fs().read_file("IC-7300/VOACAP.SET")
ver, grid, pot, ant, modo, largo, zoom = struct.unpack("<I8s5B", cfg_raw[:17])
grid_s = grid.split(b"\0")[0].decode()
debe(ver == 1 and grid_s == "IN92" and pot == 3 and ant == 2 and modo == 2,
     f"VOACAP.SET guardado: grid={grid_s} pot={pot} ant={ant} modo={modo}")

# 2. Tocar Japon directamente en el mapa (36.40N, 138.38E -> x=425, y=55)
voa_reqs.clear()
r.toca(425, 55, 90, 500)
r.espera("voacap.ok", 12000)
r.ms(600)
r.foto("japon")

def lee_ob():
    b = r.mem("ob", 52)
    return struct.unpack("<iff", b[:12]) + (b[12:40].split(b"\0")[0].decode("latin1"), b[40:48].split(b"\0")[0].decode())

o = lee_ob()
debe(o[0] == 1 and "Japan" in o[3], f"toque en Japon: {o}")
debe(len(voa_reqs) == 1, f"1 peticion VOACAP: {len(voa_reqs)}")
if voa_reqs:
    qs = urllib.parse.parse_qs(urllib.parse.urlparse(voa_reqs[0]).query)
    debe(qs.get("POW") == ["50"] and qs.get("MODE") == ["13"] and qs.get("ANTDEDXCONTROL") == ["1"] and qs.get("ANTDEINDEX") == ["1048"],
         f"parametros GET VOACAP: {qs}")
    debe(qs.get("TXLAT") == ["42.50"] and qs.get("TXLNG") == ["-1.00"] and qs.get("RXLAT") == ["36.40"] and qs.get("RXLNG") == ["138.38"],
         f"coordenadas TX/RX: {qs}")

rel = r.mem("voa_rel", 24 * 9)
debe(r.var("voa_est") == 2 and r.var("voa_ssn") == 74 and rel[8 * 9 + 5] == 79 and rel[14 * 9 + 4] == 83,
     f"parseo 24h x 9: est={r.var('voa_est')} ssn={r.var('voa_ssn')} 08Z/17m={rel[8*9+5]} 14Z/20m={rel[14*9+4]}")

# 3. Abrir vista 24 HORAS y tocar columna 14 UTC
r.toca(257, 256, 90, 500)
debe(r.var("vista_24h") == 1, "vista 24 HORAS abierta")
r.toca(36 + 14 * 17 + 8, 130, 90, 500)
debe(r.var("voa_sel_h") == 14, f"hora seleccionada 14 UTC: {r.var('voa_sel_h')}")
r.foto("24h")

# 4. Volver al mapa con boton MAPA y probar BUSCAR ("ZL")
r.toca(257, 256, 90, 500)
debe(r.var("vista_24h") == 0, "vuelta al mapa")
r.toca(48, 256, 90, 500)
teclea(r, "ZL")
r.ms(5000)
o2 = lee_ob()
debe(o2[0] == 1 and "New Zealand" in o2[3] and len(voa_reqs) == 2, f"BUSCAR ZL: {o2}, reqs={len(voa_reqs)}")
r.foto("buscar_zl")

# 5. Comprobar ic__input_grab == 0 y cerrar con EXIT (1o quita marca, 2o cierra app)
debe(r.u32(r.R["ic__input_grab"]) == 0, "ic__input_grab == 0")
r.tecla(14, 4)
r.ms(500)
debe(lee_ob()[0] == 0 and r.var("m_on") == 1, "primer EXIT quita la marca")
r.tecla(14, 4)
r.ms(800)
debe(r.var("m_on") == 0, "segundo EXIT cierra la app")

print("RESULTADO: VOACAP", "EN" if EN else "ES", "PASS" if not mal else f"FAIL {mal}")
sys.exit(bool(mal))
