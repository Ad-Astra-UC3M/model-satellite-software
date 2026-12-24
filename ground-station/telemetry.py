# paquete, estado, error, hora de misión, presión, altitud, velocidad de descenso, temperatura, batería, lat, lon, altitud GPS, pitch, roll, yaw, equipo
"""Interpreta las líneas de telemetría que envía el satélite y las guarda en CSV.

El formato lo define telemetry_build() en el firmware (telemetry.c): si cambia
allí, hay que cambiarlo también aquí.
"""

from dataclasses import dataclass, fields
from datetime import datetime
from pathlib import Path
from typing import NamedTuple


class Kalman(NamedTuple):
    """Estimaciones de los dos filtros de Kalman (campo ",KF=" de la radio)."""

    altitud_m: float             # solo barómetro
    vel_descenso_ms: float
    altitud_acc_m: float         # barómetro + acelerómetro
    vel_descenso_acc_ms: float


@dataclass
class Telemetry:
    """Un paquete de telemetría. Los atributos van en el mismo orden que en la línea."""

    paquete: int
    estado: int
    error: str               # se guarda como texto para no perder los ceros ("0000")
    hora_mision: str         # "dd/mm/aaaa hh:mm:ss"
    presion_pa: float
    altitud_m: float
    vel_descenso_ms: float   # positivo = bajando
    temperatura_c: float
    bateria_v: float
    latitud: float
    longitud: float
    altitud_gps_m: float
    pitch: float
    roll: float
    yaw: float
    equipo: str

    # No es una columna oficial (sin anotación: fields() no la cuenta)
    kalman = None            # Kalman, o None si el paquete no lo trae

    # Lo que se grafica: Kalman con acelerómetro.
    # Sin Kalman (firmware antiguo) se usan los valores oficiales.
    @property
    def altitud_filtrada_m(self) -> float:
        return self.kalman.altitud_acc_m if self.kalman else self.altitud_m

    @property
    def vel_filtrada_ms(self) -> float:
        return self.kalman.vel_descenso_acc_ms if self.kalman else self.vel_descenso_ms


def parse(line: str) -> tuple[Telemetry, str | None]:
    """Convierte una línea recibida en (paquete, ack).

    ack es el texto "<COMANDO>:OK" o "<COMANDO>:ERR" si la línea lo trae, o None.
    Lanza ValueError si la línea no es un paquete de telemetría válido.
    """
    line = line.strip()
    ack = None
    if ",ACK=" in line:
        line, ack = line.split(",ACK=", 1)
    line, _, extra = line.partition(",KF=")

    values = line.split(",")
    spec = fields(Telemetry)
    if len(values) != len(spec):
        raise ValueError(f"se esperaban {len(spec)} campos y hay {len(values)}")

    # field.type es int, float o str: cada uno sirve también para convertir el texto
    packet = Telemetry(*(field.type(value) for field, value in zip(spec, values)))
    try:
        packet.kalman = Kalman(*(float(value) for value in extra.split(";")))
    except (ValueError, TypeError):
        pass                 # sin Kalman o cortado: los datos oficiales siguen valiendo
    return packet, ack


# Mismos títulos y unidades que escribe el satélite en su SD (logger.c)
CSV_TITLES = (
    "PACKET NUMBER,SATELLITE STATUS,ERROR CODE,MISSION TIME,PRESSURE,"
    "ALTITUDE,DESCENT RATE,TEMP,BATTERY VOLTAGE,GPS LATITUDE,"
    "GPS LONGITUDE,GPS ALTITUDE,PITCH,ROLL,YAW,TEAM NUMBER"
)
CSV_UNITS = "-,-,-,dd/mm/aaaa hh:mm:ss,Pa,m,m/s,C,V,deg,deg,m,deg,deg,deg,-"


class CsvLog:
    """CSV oficial (TMUY2026_<equipo>_TLM.csv), en una carpeta nueva por ejecución.

    Una carpeta por ejecución evita que al reiniciar se sobrescriban datos de un vuelo.
    """

    def __init__(self, folder: Path, team: str):
        run = folder / f"{datetime.now():%Y%m%d_%H%M%S_%f}"
        run.mkdir(parents=True, exist_ok=True)
        self.path = run / f"TMUY2026_{team}_TLM.csv"
        self._file = self.path.open("w", newline="", encoding="utf-8")
        self._file.write(f"{CSV_TITLES}\r\n{CSV_UNITS}\r\n")
        # Kalman en un archivo aparte, para no alterar las columnas oficiales
        self.kalman_path = run / f"TMUY2026_{team}_KALMAN.csv"
        self._kalman = self.kalman_path.open("w", newline="", encoding="utf-8")
        self._kalman.write("PACKET NUMBER,MISSION TIME,ALTITUDE,DESCENT RATE,"
                           "KF ALTITUDE,KF DESCENT RATE,KF ACC ALTITUDE,KF ACC DESCENT RATE\r\n")

    def write(self, line: str) -> None:
        """Guarda la línea tal cual llega (sin KF ni ACK), para no alterar los valores."""
        self._file.write(line.strip().split(",ACK=")[0].split(",KF=")[0] + "\r\n")
        self._file.flush()   # para no perder datos si el programa se cierra de golpe
        packet, _ = parse(line)
        if packet.kalman:
            row = (packet.paquete, packet.hora_mision, packet.altitud_m,
                   packet.vel_descenso_ms, *packet.kalman)
            self._kalman.write(",".join(map(str, row)) + "\r\n")
            self._kalman.flush()

    def close(self) -> None:
        self._file.close()
        self._kalman.close()
