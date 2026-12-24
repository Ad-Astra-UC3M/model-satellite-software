"""Ventana de la estación de tierra (PySide6 + pyqtgraph)."""

import sys
import time
from collections import deque
from pathlib import Path

import pyqtgraph as pg
from PySide6.QtCore import Qt, QThread, QTimer, Signal
from PySide6.QtSvgWidgets import QSvgWidget
from PySide6.QtWidgets import (
    QApplication, QFrame, QGridLayout, QHBoxLayout, QLabel, QVBoxLayout, QWidget,
)

import telemetry
from commands_panel import CommandsPanel
from diagnosis import Diagnosis
from model3d import SatelliteView
from track import TrackView

# Colores de la plantilla Ad Astra 2026
NAVY = "#2F3367"
INDIGO = "#4C52B3"
LAVENDER = "#E1E3FF"
GOLD = "#FFDB5A"
BACKGROUND = "#F5F6FF"

# Códigos oficiales de estado (0-5) con los nombres de las fases del firmware
PHASES = [
    "Pre-vuelo / Armado",
    "Ascenso",
    "Liberación y descenso",
    "Separación",
    "Paracaídas y brazos",
    "Aterrizaje",
]
# Un nombre por cada dígito del código de error, en orden
ALARMS = ["Descenso", "GPS", "Separación", "Paracaídas"]

# (atributo de Telemetry, título, unidad, decimales)
BOXES = [
    ("altitud_filtrada_m", "Altitud", "m", 1),
    ("vel_filtrada_ms", "Velocidad de descenso", "m/s", 1),
    ("bateria_v", "Batería", "V", 2),
    ("temperatura_c", "Temperatura", "°C", 1),
]
GRAPHS = [
    ("altitud_filtrada_m", "Altitud (m)"),
    ("vel_filtrada_ms", "Velocidad de descenso (m/s)"),
    ("presion_pa", "Presión (Pa)"),
    ("temperatura_c", "Temperatura (°C)"),
    ("bateria_v", "Batería (V)"),
    ("altitud_gps_m", "Altitud GPS (m)"),
]
SIGNAL_LOST_S = 3.0
# Si no llega telemetría en este tiempo, el comando se envía igualmente
MAX_WAIT_S = 2.0
FRAME_MS = 33   # unos 30 fotogramas por segundo

STYLE = f"""
QWidget {{ background: {BACKGROUND}; color: {NAVY}; font-family: 'Segoe UI'; font-size: 12px; }}
QFrame#card {{ background: white; border: 1px solid {LAVENDER}; border-radius: 10px; }}
QFrame#header {{ background: white; border: none; border-bottom: 3px solid {GOLD}; border-radius: 0; }}
QFrame#card QLabel, QFrame#header QLabel {{ background: transparent; border: none; }}
QLabel#title {{ color: {INDIGO}; font-weight: 600; }}
QLabel#big {{ font-size: 28px; font-weight: 600; }}
"""


def card(title: str | None = None, name: str = "card") -> tuple[QFrame, QVBoxLayout]:
    """Caja blanca con borde, con un título opcional."""
    frame = QFrame(objectName=name)
    layout = QVBoxLayout(frame)
    layout.setContentsMargins(10, 6, 10, 6)
    layout.setSpacing(3)
    if title:
        layout.addWidget(QLabel(title, objectName="title"))
    return frame, layout


def paint(label: QLabel, background: str, color: str = NAVY) -> None:
    label.setStyleSheet(f"background: {background}; color: {color}; border-radius: 6px; padding: 2px 8px;")


def play_alarm() -> None:
    if sys.platform == "win32":
        import winsound
        sound = Path(__file__).parent / "assets" / "alarm.wav"
        winsound.PlaySound(str(sound), winsound.SND_FILENAME | winsound.SND_ASYNC)
    else:
        QApplication.beep()


class Receiver(QThread):
    """Lee la radio en un hilo aparte para que la ventana no se congele."""

    received = Signal(str, object)   # línea y RSSI
    failed = Signal(str)
    sent = Signal(str, str)          # comando y error ("" si ha salido bien)

    def __init__(self, open_radio):
        super().__init__()
        self._open_radio = open_radio
        self._pending: deque[tuple[str, float]] = deque()

    def queue(self, command: str, urgent: bool) -> None:
        """Se llama desde la ventana. Los urgentes pasan delante de los demás."""
        item = (command, time.monotonic())
        if urgent:
            self._pending.appendleft(item)
        else:
            self._pending.append(item)

    def _send_next(self, radio, just_received: bool) -> None:
        # El satélite no puede recibir mientras transmite: se envía justo después
        # de un paquete suyo, cuando vuelve a estar escuchando.
        if not self._pending or not (just_received or time.monotonic() - self._pending[0][1] > MAX_WAIT_S):
            return
        command, _ = self._pending.popleft()
        try:
            radio.send(command)
            self.sent.emit(command, "")
        except Exception as error:   # un envío fallido no debe parar la recepción
            self.sent.emit(command, str(error))

    def run(self) -> None:
        try:
            radio = self._open_radio()
            try:
                while not self.isInterruptionRequested():
                    line = radio.receive()
                    if line is not None:
                        self.received.emit(line, radio.rssi)
                    self._send_next(radio, line is not None)
            finally:
                radio.close()
        except Exception as error:   # se muestra en la cabecera en vez de morir en silencio
            self.failed.emit(str(error))


class Window(QWidget):
    def __init__(self, open_radio, team: str, log_folder: Path, source: str):
        super().__init__()
        self.setWindowTitle("SiGMA · Estación de tierra")
        self.setStyleSheet(STYLE)
        self.resize(1280, 750)

        self.team = team
        self.source = source
        self.log = telemetry.CsvLog(log_folder, team)
        self.diagnosis = Diagnosis()
        self.warning = None
        self.times: list[float] = []
        self.series: dict[str, list[float]] = {name: [] for name, _ in GRAPHS}
        self.stream: deque[str] = deque(maxlen=3)
        self.start = None
        self.last_packet = None
        self.active_alarms = [False] * len(ALARMS)
        self.count = self.invalid = 0

        root = QVBoxLayout(self)
        root.setContentsMargins(8, 8, 8, 8)
        root.addWidget(self._header())
        body = QHBoxLayout()
        body.addLayout(self._sidebar())
        body.addLayout(self._main_area(), 1)
        root.addLayout(body, 1)

        self.receiver = Receiver(open_radio)
        self.receiver.received.connect(self.on_line)
        self.receiver.failed.connect(self.on_failure)
        self.receiver.sent.connect(self.on_sent)
        self.commands.command.connect(self.send_command)
        self.failed = False

        self.timer = QTimer(self, timeout=self.check_signal)
        self.timer.start(500)
        self.animation = QTimer(self, timeout=self._frame)
        self.animation.setTimerType(Qt.PreciseTimer)
        self.animation_start = 0.0
        self.animation_length = 1.0

    # ---------- Construcción ----------

    def _header(self) -> QFrame:
        frame = QFrame(objectName="header")
        layout = QHBoxLayout(frame)
        logo = QSvgWidget(str(Path(__file__).parent / "assets" / "logo.svg"))
        logo.setFixedSize(104, 36)
        logo.setStyleSheet("background: transparent;")
        title = QLabel("SiGMA · Estación de tierra")
        title.setStyleSheet("font-size: 18px; font-weight: 600;")
        self.status = QLabel(f"Esperando telemetría · {self.source}")
        layout.addWidget(logo)
        layout.addSpacing(12)
        layout.addWidget(title)
        layout.addStretch()
        layout.addWidget(self.status)
        return frame

    def _sidebar(self) -> QVBoxLayout:
        column = QVBoxLayout()

        frame, layout = card("Fase de misión")
        self.phase_labels = [QLabel(f"{code} · {name}") for code, name in enumerate(PHASES)]
        for label in self.phase_labels:
            paint(label, "transparent")
            layout.addWidget(label)
        column.addWidget(frame)

        frame, layout = card("Alarmas")
        self.code_label = QLabel("Código de error: ----")
        layout.addWidget(self.code_label)
        self.alarm_labels = [QLabel(f"{name}: sin datos") for name in ALARMS]
        for label in self.alarm_labels:
            paint(label, LAVENDER)
            layout.addWidget(label)
        self.warning_label = QLabel()
        self.warning_label.setWordWrap(True)
        self.warning_label.hide()
        layout.addWidget(self.warning_label)
        column.addWidget(frame)

        self.commands = CommandsPanel()
        column.addWidget(self.commands)

        self.record_label = QLabel("CSV: 0 paquetes")
        self.record_label.setWordWrap(True)
        self.record_label.setFixedWidth(210)

        column.addStretch()
        for i in range(column.count() - 1):
            column.itemAt(i).widget().setFixedWidth(210)
        column.addWidget(self.record_label)
        return column

    def _main_area(self) -> QVBoxLayout:
        column = QVBoxLayout()

        row = QHBoxLayout()
        self.values = {}
        for name, title, unit, _ in BOXES:
            frame, layout = card(title)
            value = QLabel(f"-- {unit}", objectName="big")
            layout.addWidget(value)
            self.values[name] = value
            row.addWidget(frame)
        column.addLayout(row)

        row = QHBoxLayout()
        frame, layout = card("Orientación")
        self.satellite = SatelliteView()
        self.satellite.setMinimumHeight(200)
        layout.addWidget(self.satellite, 1)
        self.attitude = QLabel("pitch --   roll --   yaw --")
        layout.addWidget(self.attitude)
        row.addWidget(frame)
        frame, layout = card("Trayectoria GPS")
        self.track = TrackView()
        layout.addWidget(self.track)
        row.addWidget(frame)
        column.addLayout(row, 1)

        grid = QGridLayout()
        self.curves = {}
        for index, (name, title) in enumerate(GRAPHS):
            frame, layout = card(title)
            plot = pg.PlotWidget(background="w")
            plot.showGrid(x=True, y=True, alpha=0.15)
            plot.setMouseEnabled(x=False, y=False)
            plot.hideButtons()
            plot.setMenuEnabled(False)
            for axis in ("left", "bottom"):
                plot.getAxis(axis).setPen(LAVENDER)
                plot.getAxis(axis).setTextPen(NAVY)
                plot.getAxis(axis).enableAutoSIPrefix(False)
            plot.setMinimumHeight(70)
            self.curves[name] = plot.plot(pen=pg.mkPen(INDIGO, width=2))
            layout.addWidget(plot)
            grid.addWidget(frame, index // 3, index % 3)
        column.addLayout(grid, 1)

        frame, layout = card("Flujo de telemetría")
        self.stream_label = QLabel("\n\n")
        self.stream_label.setStyleSheet("font-family: Consolas; font-size: 11px;")
        # Una línea larga no debe ensanchar la ventana
        self.stream_label.setMinimumWidth(1)
        layout.addWidget(self.stream_label)
        column.addWidget(frame)
        return column

    # ---------- Datos ----------

    def on_line(self, line: str, rssi: int | None) -> None:
        try:
            packet, ack = telemetry.parse(line)
        except ValueError:
            self.invalid += 1
            self._show_record()
            return
        if packet.equipo != self.team:   # otro equipo en la misma frecuencia
            return

        now = time.monotonic()
        # La animación dura lo que se tarda en llegar un paquete (como mucho 1 s)
        self.animation_length = min(max(now - (self.last_packet or now), 0.1), 1.0)
        self.start = self.start or now
        self.last_packet = now
        self.log.write(line)
        self.count += 1
        self._show_record()

        self.status.setText(f"{self.source} · RSSI {rssi} dBm · paquete {packet.paquete} · {packet.hora_mision}"
                            + (f" · respuesta {ack}" if ack else ""))
        paint(self.status, "transparent")

        self.attitude.setText(f"pitch {packet.pitch:.1f}°   roll {packet.roll:.1f}°   yaw {packet.yaw:.1f}°"
                              + ("   ·   brazos abiertos (según la fase)" if packet.estado >= 4 else ""))
        # No hay sensor en los brazos: se dibujan abiertos a partir de la fase 4
        self.satellite.set_state(packet.pitch, packet.roll, packet.yaw, packet.estado >= 4)
        self.track.add(packet)
        if ack:
            self.commands.state.setText(f"Respuesta del satélite: {ack}")
        self._show_warning(self.diagnosis.update(packet))

        self.times.append(now - self.start)
        for name in self.series:
            self.series[name].append(getattr(packet, name))
        self.animation_start = now
        self._frame()
        self.animation.start(FRAME_MS)

        for code, label in enumerate(self.phase_labels):
            paint(label, GOLD if code == packet.estado else "transparent")

        self._show_alarms(packet.error)
        self.stream.appendleft(line)
        self.stream_label.setText("\n".join(self.stream))

    def _frame(self) -> None:
        """Dibuja un paso intermedio entre el dato anterior y el último.

        Solo afecta a lo que se ve (con menos de 1 s de retraso): el CSV, las
        alarmas y la fase usan el dato real en cuanto llega.
        """
        done = min((time.monotonic() - self.animation_start) / self.animation_length, 1.0)

        def between(values: list[float]) -> float:
            previous = values[-2] if len(values) > 1 else values[-1]
            return previous + (values[-1] - previous) * done

        now_shown = between(self.times)
        for name, curve in self.curves.items():
            values = self.series[name]
            curve.setData(self.times[:-1] + [now_shown], values[:-1] + [between(values)])
        for name, _, unit, decimals in BOXES:
            self.values[name].setText(f"{between(self.series[name]):.{decimals}f} {unit}")
        if done >= 1.0:
            self.animation.stop()

    def _show_alarms(self, code: str) -> None:
        self.code_label.setText(f"Código de error: {code}")
        new_alarm = False
        for i, (name, label) in enumerate(zip(ALARMS, self.alarm_labels)):
            active = code[i:i + 1] == "1"
            # En el prototipo abrir el paracaídas es lo normal: se informa, sin alarma
            if name == "Paracaídas" and active:
                label.setText(f"{name}: desplegado")
                paint(label, GOLD)
                continue
            new_alarm = new_alarm or (active and not self.active_alarms[i])
            self.active_alarms[i] = active
            label.setText(f"{name}: {'ALARMA' if active else 'correcto'}")
            if active:
                paint(label, "#FCE7E7", "#A32D2D")
            else:
                paint(label, "#E3F4E6", "#1C6B33")
        if new_alarm:
            play_alarm()

    def _show_warning(self, warning: str | None) -> None:
        self.warning_label.setVisible(warning is not None)
        if warning:
            self.warning_label.setText(warning)
            paint(self.warning_label, GOLD)
            if warning != self.warning:
                play_alarm()
        self.warning = warning

    # ---------- Comandos ----------

    def send_command(self, command: str, urgent: bool) -> None:
        if self.failed:
            self.commands.state.setText("No se puede enviar: la radio ha fallado")
            return
        self.commands.state.setText(f"En cola: {command.split(',')[0]}")
        self.receiver.queue(f"CMD,{self.team},{command}", urgent)

    def on_sent(self, command: str, error: str) -> None:
        name = command.split(",")[2]
        self.commands.state.setText(f"No se ha enviado {name}: {error}" if error
                                    else f"Enviado {name}, esperando respuesta")

    def _show_record(self) -> None:
        text = f"CSV: {self.count} paquetes"
        if self.invalid:
            text += f" · {self.invalid} líneas no válidas"
        self.record_label.setText(text)

    def check_signal(self) -> None:
        if self.failed or self.last_packet is None:
            return
        silence = time.monotonic() - self.last_packet
        if silence > SIGNAL_LOST_S:
            self.status.setText(f"SIN SEÑAL desde hace {silence:.0f} s")
            paint(self.status, "#FCE7E7", "#A32D2D")

    def on_failure(self, message: str) -> None:
        self.failed = True
        self.status.setText(f"Error de radio: {message}")
        paint(self.status, "#FCE7E7", "#A32D2D")

    def closeEvent(self, event) -> None:
        self.receiver.requestInterruption()
        self.receiver.wait(5000)
        self.log.close()
        event.accept()
