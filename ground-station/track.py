"""Trayectoria GPS vista desde arriba, en metros desde el punto de lanzamiento.

No usa mapas de internet: funciona sin conexión.
"""

import math

import pyqtgraph as pg
from PySide6.QtWidgets import QLabel, QVBoxLayout, QWidget

from telemetry import Telemetry

DIRECTIONS = ["norte", "noreste", "este", "sureste", "sur", "suroeste", "oeste", "noroeste"]


class TrackView(QWidget):
    def __init__(self):
        super().__init__()
        layout = QVBoxLayout(self)
        layout.setContentsMargins(0, 0, 0, 0)

        self.plot = pg.PlotWidget(background="w")
        self.plot.setAspectLocked(True)   # un metro mide lo mismo en los dos ejes
        self.plot.showGrid(x=True, y=True, alpha=0.2)
        self.plot.hideButtons()
        self.plot.setMenuEnabled(False)
        self.plot.setMinimumHeight(160)
        for axis, title in (("bottom", "Este (m)"), ("left", "Norte (m)")):
            self.plot.getAxis(axis).setPen("#E1E3FF")
            self.plot.getAxis(axis).setTextPen("#2F3367")
            self.plot.getAxis(axis).enableAutoSIPrefix(False)
            self.plot.setLabel(axis, title, color="#2F3367")
        self.path = self.plot.plot(pen=pg.mkPen("#4C52B3", width=2))
        self.start = self._marker("o", "#2F3367", 10)
        self.current = self._marker("o", "#8288E9", 12)
        self.landing = self._marker("star", "#FFDB5A", 20)
        layout.addWidget(self.plot, 1)

        self.text = QLabel("Sin posición GPS")
        layout.addWidget(self.text)

        self.origin = None
        self.east: list[float] = []
        self.north: list[float] = []
        self.landed = False

    def _marker(self, symbol: str, color: str, size: int) -> pg.ScatterPlotItem:
        item = pg.ScatterPlotItem(symbol=symbol, size=size, brush=color, pen=pg.mkPen("#2F3367"))
        self.plot.addItem(item)
        return item

    def add(self, packet: Telemetry) -> None:
        # Segundo dígito del código de error: no hay posición GPS
        if packet.error[1:2] == "1" or (packet.latitud == 0 and packet.longitud == 0):
            self.text.setText("Sin señal GPS (se conserva la última posición en el mapa)")
            return
        if self.origin is None:
            self.origin = (packet.latitud, packet.longitud)
            self.start.setData([0], [0])

        lat0, lon0 = self.origin
        east = (packet.longitud - lon0) * 111_320 * math.cos(math.radians(lat0))
        north = (packet.latitud - lat0) * 110_540
        self.east.append(east)
        self.north.append(north)
        self.path.setData(self.east, self.north)
        self.current.setData([east], [north])

        # El punto de aterrizaje queda fijo en la primera posición de la fase 5
        if packet.estado == 5 and not self.landed:
            self.landed = True
            self.landing.setData([east], [north])

        distance = math.hypot(east, north)
        heading = DIRECTIONS[round(math.degrees(math.atan2(east, north)) / 45) % 8]
        where = f"a {distance:.0f} m al {heading}" if distance >= 1 else "en el lanzamiento"
        prefix = "Aterrizado · " if self.landed else ""
        self.text.setText(f"{prefix}{packet.latitud:.6f}, {packet.longitud:.6f} · {where}")
