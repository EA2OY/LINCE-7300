# SPDX-License-Identifier: GPL-2.0-only
"""Radio IC-7300 emulada con el firmware original de Icom, para probar ordenes CI-V sin radio.
La primera vez arranca y guarda work/diag/icom.snap."""
import os, sys
from pathlib import Path
RAIZ = Path(__file__).resolve().parents[1]
EMU = RAIZ / "base/ic705-emulator"
sys.path.insert(0, str(EMU))
from emu_unicorn import run7300
from emu_unicorn.gui import shown as frame
SNAP = RAIZ / "work/diag/icom.snap"


class RadioEmulada:
    def __init__(self, canal=0):
        self.m = m = run7300.machine(run7300.flash_from(RAIZ / "firmware/7300_143.dat"))
        if SNAP.exists():
            m.load_snapshot(SNAP)
        else:
            SNAP.parent.mkdir(parents=True, exist_ok=True)
            m.bus.riic[2].targets.memory[0x50] = bytearray((EMU / "work/ic7300/eeprom_after_init.bin").read_bytes())
            run7300.power_on_at_standby(m)
            m.run(2_400_000_000)
            m.save_snapshot(SNAP)
        self.canal = canal

    def orden(self, trama: bytes, vueltas=60) -> bytes | None:
        """Envia una trama FE FE ... FD y devuelve la primera respuesta de la radio, o None."""
        c = self.m.bus.civ[self.canal]
        n = len(c.frames)
        c.send(trama)
        for _ in range(vueltas):
            self.m.run(5_000_000)
            if len(c.frames) > n:
                return c.frames[n]
        return None

    def foto(self, ruta):
        self.m.run(200_000_000)
        frame(self.m).save(ruta)
