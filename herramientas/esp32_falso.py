# SPDX-License-Identifier: GPL-2.0-only
"""Un ESP32 con LINCE Web de mentira para la radio emulada: contesta a las ordenes 0x50..0x67 como dice su contrato. Nada sale a Internet:
las paginas y los telnet los da la prueba. e = Esp32(radio); e.paginas["trozo de la url"] = b"..."; e.telnet["host"] = [b"...", ...]"""
import struct, time
import lincebus_pc as bus
import probar_navtex as p


class Tramas(list):
    def __init__(self, esp, l): super().__init__(l); self.esp = esp
    def append(self, f): super().append(f); self.esp.oye(f)


class Esp32:
    def __init__(self, r, puerto=1, internet=True, hora=None):
        self.r, self.puerto, self.internet = r, puerto, internet
        self.c = r.m.bus.civ[puerto]
        self.c.frames = Tramas(self, self.c.frames)
        self.paginas, self.telnet, self.mandado, self.pedido, self.ordenes, self.dicho = {}, {}, [], [], [], []
        self.url, self.cuerpo, self.estado, self.esperas, self.soc = "", b"", 200, 0, {}
        self.hora, self.t0 = hora, r.u32(p.MS)                # hora: segundos UTC (con decimales) en t0
        self.guardadas, self.redes = ["CASA"], [(-48, 6, 1, "CASA"), (-71, 11, 1, "VECINO 5"), (-80, 1, 0, "Playa libre")]
        self.modo, self.sens, self.dist, self.hid, self.mascara, self.pierde, self.k = 3, 2, 0, 1, 7, 0, 0
        ms = r.ms                                             # como el de verdad, manda un PING cada poco: asi sabe la radio que esta
        self.ult = -9999

        def con_ping(n):
            fin = r.u32(p.MS) + n
            while r.u32(p.MS) < fin:
                t = r.u32(p.MS)
                if t - self.ult > 700: self.ult = t; self.k = self.k % 250 + 1; self.c.send(bus.trama(1, self.k))
                ms(max(1, min(200, fin - t)))
        r.ms = con_ping

    def ahora(self): return self.hora + (self.r.u32(p.MS) - self.t0) / 1000

    def oye(self, f):
        if f[2] != 0xE8 or f[4] != 0x7F: return
        b = bus.abre(f)
        if bus.crc8(b) or not 0x50 <= b[0] <= 0x6F: return
        self.k2 = getattr(self, "k2", 0) + 1
        if self.pierde and self.k2 % self.pierde == 0: return           # como cuando choca con lo que el ESP32 estaba preguntando
        a = self.contesta(b[0], bytes(b[3:-1]))
        if a is not None: self.c.send(bus.trama(b[0], b[1], a))

    def contesta(self, o, d):
        self.ordenes.append((o, d)); self.dicho.append((self.r.u32(p.MS) - self.t0, hex(o), d.hex()))
        if o == 0x50:
            t = int(self.ahora()) if self.hora else 0
            return struct.pack("<BBb4sBQh", 0, 1 | 2 * self.internet | 4 * bool(self.hora), -55, bytes([192, 168, 1, 50]), bool(self.hora), t, 0)
        if o == 0x51:
            if not self.internet: return b"\1"
            if d[3] & 127 == 0: self.url = ""
            self.url += d[4:].decode()
            if d[3] & 128:
                self.pedido.append((d[1], self.url)); self.esperas = 2
                v = next((v for k, v in self.paginas.items() if k in self.url), None)
                self.estado, self.cuerpo = (404, b"no") if v is None else (200, v(self.url) if callable(v) else v)
            return bytes([128 if d[3] & 128 else 0, d[0]])
        if o == 0x52:
            if self.esperas: self.esperas -= 1; return b"\x80"
            n, k = struct.unpack("<IB", d[1:6]); t = self.cuerpo[n:n + min(k, 56)]
            return struct.pack("<BHI", 0 if t else 4, self.estado, len(self.cuerpo)) + t
        if o == 0x53:
            h = d[3:].decode()
            if h not in self.telnet: return bytes([2, d[0]])
            self.soc[d[0]] = [h, b"".join(self.telnet[h][:1]), list(self.telnet[h][1:])]
            return bytes([0, d[0]])
        if o == 0x54:
            self.mandado.append((self.soc[d[0]][0], d[1:]))
            if self.soc[d[0]][2]: self.soc[d[0]][1] += self.soc[d[0]][2].pop(0)
            return bytes([0, len(d) - 1])
        if o == 0x55:
            s = self.soc.get(d[0])
            if not s: return b"\4\0\0"
            t, s[1] = s[1][:d[1]], s[1][d[1]:]
            return struct.pack("<BH", 0, min(len(s[1]), 4000)) + t
        if o == 0x56: self.soc.pop(d[0], None); return b"\0"
        if o == 0x60:
            return struct.pack("<BBBbB4s4s4sBB", 0, self.modo, 1 | 2 | 8 * self.internet | 16 | 32 * self.hid, -55, len(self.guardadas), bytes([192, 168, 1, 50]), bytes(4), bytes([192, 168, 4, 1]), self.sens, self.dist)
        if o == 0x61: return bytes([0, len(self.redes)])
        if o == 0x62: return b"\4" if d[0] >= len(self.redes) else struct.pack("<BbBB", 0, *self.redes[d[0]][:3]) + self.redes[d[0]][3].encode()
        if o == 0x63: return bytes([4, len(self.guardadas)]) if d[0] >= len(self.guardadas) else bytes([0, len(self.guardadas)]) + self.guardadas[d[0]].encode()
        if o == 0x64: self.guardadas.append(d[1:1 + d[0]].decode()); self.clave = d[1 + d[0]:].decode(); return b"\0"
        if o == 0x65: del self.guardadas[d[0]]; return b"\0"
        if o == 0x66:
            if d[0] == 0: self.modo = d[1]
            if d[0] == 2: self.hid = d[1]
            if d[0] == 3: self.sens = d[1]
            if d[0] == 4: self.dist = d[1]
            if d[0] == 7: self.mascara = d[1]
            return b"\0"
        if o == 0x67: return bytes([0, self.mascara, 1, 0])
        return b"\3"
