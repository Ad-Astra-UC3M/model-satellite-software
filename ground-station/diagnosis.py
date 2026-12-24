"""Deduce un posible fallo del paracaídas en el descenso de la carga útil (fase 4).

Valores del PROTOTIPO: solo frena el paracaídas, a unos 2 m/s. No se avisa del
fallo de brazos: con el paracaídas frenando, la velocidad no permite saberlo.
"""

from telemetry import Telemetry

CHUTE_RATE_MAX = 5.0   # m/s; más rápido que esto, el paracaídas no está frenando
SAMPLES = 4            # paquetes seguidos (≈ segundos) antes de avisar

CHUTE_WARNING = "Posible fallo del paracaídas"


class Diagnosis:
    def __init__(self):
        self._fast = 0

    def update(self, packet: Telemetry) -> str | None:
        """Devuelve el aviso que toca mostrar, o None."""
        chute_ordered = packet.error[3:4] == "1"
        too_fast = packet.estado == 4 and chute_ordered and packet.vel_descenso_ms > CHUTE_RATE_MAX
        self._fast = self._fast + 1 if too_fast else 0
        return CHUTE_WARNING if self._fast >= SAMPLES else None
