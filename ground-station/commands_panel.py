"""Panel de botones para enviar comandos al satélite."""

import time
from datetime import datetime

from PySide6.QtCore import QTimer, Signal
from PySide6.QtWidgets import QFrame, QGridLayout, QLabel, QMenu, QPushButton, QVBoxLayout

CONFIRM_MS = 3000
DOUBLE_CLICK_S = 0.4

BUTTONS = """
QPushButton { background: white; color: #2F3367; border: 1px solid #4C52B3; border-radius: 7px; padding: 4px 6px; }
QPushButton:hover { background: #F5F6FF; }
QPushButton:pressed { background: #E1E3FF; }
"""
ARMED = "background: #A32D2D; color: white; border-color: #A32D2D;"


class ConfirmButton(QPushButton):
    """Hay que pulsarlo dos veces: la primera solo pide confirmación durante 3 s."""

    confirmed = Signal()

    def __init__(self, text: str):
        super().__init__(text)
        self._text = text
        self._armed_at = None
        self._timer = QTimer(self, singleShot=True, timeout=self._reset)
        self.clicked.connect(self._click)

    def _click(self) -> None:
        if self._armed_at is None:
            self._armed_at = time.monotonic()
            self.setText("¿Confirmar?")
            self.setStyleSheet(ARMED)
            self._timer.start(CONFIRM_MS)
        # Un doble clic sin querer no cuenta como confirmación
        elif time.monotonic() - self._armed_at > DOUBLE_CLICK_S:
            self._reset()
            self.confirmed.emit()

    def _reset(self) -> None:
        self._timer.stop()
        self._armed_at = None
        self.setText(self._text)
        self.setStyleSheet("")


class CommandsPanel(QFrame):
    """Emite command(texto, urgente), con el texto "NOMBRE" o "NOMBRE,argumento"."""

    command = Signal(str, bool)

    def __init__(self):
        super().__init__(objectName="card")
        self.setStyleSheet(BUTTONS)
        layout = QVBoxLayout(self)
        layout.setContentsMargins(10, 6, 10, 6)
        layout.setSpacing(4)

        layout.addWidget(QLabel("Preparación", objectName="title"))
        grid = QGridLayout()
        grid.setSpacing(4)
        grid.addWidget(self._button("Calibrar", lambda: "CAL"), 0, 0)
        grid.addWidget(self._button("Poner hora", self._set_time), 0, 1)
        reset = ConfirmButton("Reiniciar")
        reset.confirmed.connect(lambda: self.command.emit("RESET_MISION", False))
        grid.addWidget(reset, 1, 0)
        grid.addWidget(self._button("Armar", lambda: "ARM"), 1, 1)
        layout.addLayout(grid)

        layout.addWidget(QLabel("Emergencia", objectName="title"))
        for text, command in (("Separar", "SEPARAR"), ("Paracaídas", "PARACAIDAS")):
            button = ConfirmButton(text)
            button.confirmed.connect(lambda command=command: self.command.emit(command, True))
            layout.addWidget(button)

        tests = QPushButton("Pruebas en banco")
        menu = QMenu(tests)
        for servo, name in enumerate(("separación", "paracaídas", "brazos"), start=1):
            for angle in (0, 90):
                self._action(menu, f"Servo {servo} ({name}) a {angle}°", f"SERVO,{servo} {angle}")
        self._action(menu, "Zumbador encendido", "BUZZER,ON")
        self._action(menu, "Zumbador apagado", "BUZZER,OFF")
        self._action(menu, "Finalizar prueba", "FIN")
        tests.setMenu(menu)
        layout.addWidget(tests)

        self.state = QLabel("Sin comandos enviados")
        self.state.setWordWrap(True)
        layout.addWidget(self.state)

    def _button(self, text: str, build) -> QPushButton:
        button = QPushButton(text)
        button.clicked.connect(lambda: self.command.emit(build(), False))
        return button

    def _action(self, menu: QMenu, text: str, command: str) -> None:
        menu.addAction(text).triggered.connect(lambda: self.command.emit(command, False))

    @staticmethod
    def _set_time() -> str:
        return f"SET_TIME,{datetime.now():%d/%m/%Y %H:%M:%S}"
