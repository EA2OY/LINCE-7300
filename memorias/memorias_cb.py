# SPDX-License-Identifier: GPL-3.0-only
"""Carga los 40 canales CB en las memorias de la IC-7300 por el cable USB (CI-V).

    python memorias_cb.py puertos
    python memorias_cb.py copiar    --puerto COM5
    python memorias_cb.py cargar    --puerto COM5 [--modo FM|AM|USB|LSB] [--desde 1]
    python memorias_cb.py restaurar --puerto COM5 --copia copia_....json

- 'cargar' guarda antes una copia de las 99 memorias y no pisa ninguna ocupada.
- Solo lee y escribe memorias: no transmite ni cambia ajustes, potencia o frecuencia.
"""
import argparse, json, sys, time
from datetime import datetime
from pathlib import Path

RADIO, PC = 0x94, 0xE0
MODOS = {"LSB": 0, "USB": 1, "AM": 2, "FM": 5}
# Canales CEPT en kHz. Ojo: 23, 24 y 25 no van en orden.
CANALES = [26965, 26975, 26985, 27005, 27015, 27025, 27035, 27055, 27065, 27075,
           27085, 27105, 27115, 27125, 27135, 27155, 27165, 27175, 27185, 27205,
           27215, 27225, 27255, 27235, 27245, 27265, 27275, 27285, 27295, 27305,
           27315, 27325, 27335, 27345, 27355, 27365, 27375, 27385, 27395, 27405]
NOTAS = {9: "EMERG", 19: "RUTA"}
LARGO = 39                                   # bytes de una memoria ocupada


class ErrorRadio(Exception):
    pass


def bcd(n, cifras):
    return bytes.fromhex(str(n).zfill(cifras))


def memoria_cb(canal, modo):
    """Los 39 bytes de una memoria: marca, frecuencia, modo y filtro, datos/tono, tonos (dos veces: RX y split), nombre."""
    vfo = bcd(CANALES[canal - 1] * 1000, 10)[::-1] + bytes([MODOS[modo], 2, 0]) + bytes.fromhex("000885000885")
    nombre = f"CB{canal:02d} {NOTAS.get(canal, modo)}".ljust(10)
    return b"\x00" + vfo + vfo + nombre.encode("ascii")


def describe(d):
    if d == b"\xff":
        return "vacia"
    hz = int(d[1:6][::-1].hex())
    modo = {v: k for k, v in MODOS.items()}.get(d[6], f"modo {d[6]:02x}")
    return f"{hz / 1e6:.5f} MHz {modo:4} {d[-10:].decode('ascii', 'replace').strip()}"


class Radio:
    """enviar(trama) -> respuesta completa FE FE E0 94 ... FD, o None."""
    def __init__(self, enviar):
        self.enviar = enviar

    def orden(self, datos):
        for _ in range(3):
            r = self.enviar(bytes([0xFE, 0xFE, RADIO, PC]) + datos + b"\xfd")
            if r:
                return r[4:-1]
        raise ErrorRadio("la radio no responde")

    def identifica(self):
        if self.orden(b"\x19\x00") != bytes([0x19, 0x00, RADIO]):
            raise ErrorRadio("lo que responde no es una IC-7300 con la direccion CI-V 94h")

    def leer(self, n):
        pide = b"\x1a\x00" + bcd(n, 4)
        r = self.orden(pide)
        d = r[4:]
        if r[:4] != pide or (d != b"\xff" and len(d) != LARGO):
            raise ErrorRadio(f"respuesta inesperada al leer la memoria {n}: {r.hex(' ')}")
        return d

    def escribir(self, n, datos):
        r = self.orden(b"\x1a\x00" + bcd(n, 4) + datos)
        if r != b"\xfb":
            raise ErrorRadio(f"la radio ha rechazado la memoria {n}")
        if self.leer(n) != datos:
            raise ErrorRadio(f"la memoria {n} no ha quedado como se envio")


def copiar(radio, carpeta):
    mem = {n: radio.leer(n) for n in range(1, 100)}
    ruta = Path(carpeta) / f"copia_{datetime.now():%Y%m%d_%H%M%S}.json"
    with open(ruta, "x", encoding="utf-8") as f:
        json.dump({"radio": "IC-7300", "memorias": {str(n): d.hex() for n, d in mem.items()}}, f, indent=1)
    print(f"Copia de las 99 memorias: {ruta} ({sum(d != b'\xff' for d in mem.values())} ocupadas)")
    return mem, ruta


def cargar(radio, modo, desde, carpeta="."):
    if not 1 <= desde <= 60:
        raise ErrorRadio("--desde tiene que estar entre 1 y 60")
    mem, ruta = copiar(radio, carpeta)
    ocupadas = [n for n in range(desde, desde + 40) if mem[n] != b"\xff"]
    if ocupadas:
        libre = next((i for i in range(1, 61) if all(mem[n] == b"\xff" for n in range(i, i + 40))), None)
        ayuda = f"Prueba con --desde {libre}" if libre else "No hay 40 memorias libres seguidas"
        raise ErrorRadio(f"no he escrito nada: ya estan ocupadas {ocupadas}. {ayuda}")
    for c in range(1, 41):
        try:
            radio.escribir(desde + c - 1, memoria_cb(c, modo))
        except (ErrorRadio, OSError) as e:
            raise ErrorRadio(f"{e}. La carga se ha quedado a medias: revisa el cable y usa restaurar --copia {ruta.name}") from e
        print(f"  M{desde + c - 1:02d}  {describe(memoria_cb(c, modo))}")
    print(f"Listo: 40 canales escritos y comprobados. Para deshacer: restaurar --copia {ruta.name}")


def restaurar(radio, ruta):
    """Deja como en la copia las memorias que cambio 'cargar'. Las demas no las toca."""
    copia = {int(n): bytes.fromhex(d) for n, d in json.loads(Path(ruta).read_text(encoding="utf-8"))["memorias"].items()}
    nuestras = {memoria_cb(c, m) for c in range(1, 41) for m in MODOS}
    hechas = 0
    for n, d in sorted(copia.items()):
        ahora = radio.leer(n)
        if ahora != d and ahora in nuestras:
            radio.escribir(n, d)
            hechas += 1
        elif ahora != d:
            print(f"  M{n:02d} la has cambiado tu despues: no la toco ({describe(ahora)})")
    print(f"Listo: {hechas} memorias devueltas a como estaban.")


def por_usb(puerto, velocidad):
    import serial
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = puerto, velocidad, 0.05
    s.dtr = s.rts = False                    # en la 7300 estas lineas pueden estar asignadas a transmitir
    s.open()

    def enviar(trama):
        s.reset_input_buffer()
        s.write(trama)
        fin, b = time.time() + 1, b""
        while time.time() < fin:
            b += s.read(64)
            while b"\xfd" in b:
                t, b = b.split(b"\xfd", 1)
                i = t.rfind(b"\xfe\xfe")
                if i >= 0 and t[i + 2:i + 4] == bytes([PC, RADIO]):      # salta el eco y lo que no es para el PC
                    return t[i:] + b"\xfd"
        return None
    return enviar


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("accion", choices=["puertos", "copiar", "cargar", "restaurar"])
    a.add_argument("--puerto")
    a.add_argument("--velocidad", type=int, default=19200)
    a.add_argument("--modo", choices=list(MODOS), default="FM")
    a.add_argument("--desde", type=int, default=1)
    a.add_argument("--copia")
    a = a.parse_args()
    if a.accion == "puertos":
        from serial.tools import list_ports
        for p in list_ports.comports():
            print(p.device, "-", p.description)
        return 0
    if not a.puerto or (a.accion == "restaurar" and not a.copia):
        sys.exit("Falta --puerto" if not a.puerto else "Falta --copia")
    try:
        radio = Radio(por_usb(a.puerto, a.velocidad))
        radio.identifica()
        aqui = Path(__file__).resolve().parent
        if a.accion == "copiar":
            copiar(radio, aqui)
        elif a.accion == "cargar":
            cargar(radio, a.modo, a.desde, aqui)
        else:
            restaurar(radio, a.copia if Path(a.copia).exists() else aqui / a.copia)
    except (ErrorRadio, OSError) as e:       # SerialException es un OSError
        sys.exit(f"ERROR: {e}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
