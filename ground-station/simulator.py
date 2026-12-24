"""Satélite simulado, para probar la estación sin hardware.

Tiene los mismos métodos que Radio (receive, send, close) y genera líneas con el
formato de telemetry.c. El vuelo está acortado (1 minuto) y mete dos fallos
a propósito para ver las alarmas: se pierde el GPS y el paracaídas frena mal un rato.
La carga útil baja a unos 2 m/s, como el prototipo.
"""

import math
import random
import time
from datetime import datetime

SEPARATION_ALT_M = 90.0
APOGEE_M = 180.0


class SimulatedRadio:
    def __init__(self, team: str, period: float = 1.0):
        self.team = team
        self.period = period
        self.rssi = None
        self._next = time.monotonic()
        self._packet = 0
        self._status = 0
        self._altitude = 0.0
        self._separated = False
        self._chute = False
        self._ack = None

    def receive(self, timeout: float = 0.2) -> str | None:
        wait = self._next - time.monotonic()
        if wait > timeout:
            time.sleep(timeout)
            return None
        time.sleep(max(wait, 0))
        self._next = time.monotonic() + self.period
        return self._step()

    def send(self, text: str) -> None:
        name = text.split(",")[2] if text.count(",") >= 2 else ""
        ok = True
        if name == "SEPARAR":
            self._separated = True
        elif name == "PARACAIDAS":
            self._chute = True
        else:
            ok = name in ("CAL", "SET_TIME", "ARM", "RESET_MISION", "SERVO", "BUZZER", "FIN")
        self._ack = f"{name}:{'OK' if ok else 'ERR'}"

    def close(self) -> None:
        pass

    def _step(self) -> str:
        """Avanza un segundo de vuelo y devuelve el paquete."""
        self._packet += 1
        n = self._packet
        previous = self._altitude

        if self._status == 0 and n > 3:
            self._status = 1
        elif self._status == 1:
            self._altitude += 15
            if self._altitude >= APOGEE_M:
                self._status = 2
        elif self._status == 2:
            self._altitude -= 10
            if self._altitude <= SEPARATION_ALT_M:
                self._status = 3
                self._separated = self._chute = True
        elif self._status == 3:
            self._altitude -= 2
            self._status = 4
        elif self._status == 4:
            rate = 6.0 if 20 < self._altitude < 50 else 2.0   # fallo del paracaídas
            self._altitude -= rate + random.uniform(-0.2, 0.2)
            if self._altitude <= 0:
                self._altitude, self._status = 0.0, 5

        altitude = self._altitude
        descent = previous - altitude
        gps_lost = self._status == 4 and 60 < altitude < 72   # fallo de GPS
        error = "".join(str(int(bit)) for bit in (
            self._status == 4 and not 1 <= descent <= 3,
            gps_lost,
            self._status == 2 and altitude < SEPARATION_ALT_M and not self._separated,
            self._chute,
        ))
        drift = max(n - 3, 0) * 0.000035
        line = ",".join([
            str(n), str(self._status), error,
            datetime.now().strftime("%d/%m/%Y %H:%M:%S"),
            f"{101325 * math.exp(-altitude / 8434):.1f}",
            f"{altitude:.1f}", f"{descent:.2f}",
            f"{22 - altitude * 0.0065 + random.uniform(-0.1, 0.1):.1f}",
            f"{8.2 - n * 0.003:.2f}",
            f"{40.332 + drift * 0.6 + 0.0002 * math.sin(drift * 4000):.6f}", f"{-3.765 + drift:.6f}",
            f"{650 + altitude:.1f}",
            f"{8 * math.sin(n / 4):.1f}", f"{12 * math.sin(n / 5):.1f}", f"{(n * 6) % 360:.1f}",
            self.team,
        ])
        if self._ack:
            line += f",ACK={self._ack}"
            self._ack = None
        self.rssi = random.randint(-85, -60)
        return line
