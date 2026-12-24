"""Estación de tierra con interfaz gráfica.

Uso (desde la carpeta ground-station):
    uv run --with PySide6-Essentials --with pyqtgraph --with pyserial --with PyOpenGL python main.py --sim
    uv run --with PySide6-Essentials --with pyqtgraph --with pyserial --with PyOpenGL python main.py COM5

console.py es la versión de solo texto, por si la ventana fallara.
"""

import argparse
import sys
from pathlib import Path

from PySide6.QtGui import QSurfaceFormat
from PySide6.QtWidgets import QApplication

from window import Window


def main() -> None:
    parser = argparse.ArgumentParser(description="Estación de tierra SiGMA")
    parser.add_argument("puerto", nargs="?", help="puerto serie del Wio-E5, por ejemplo COM5")
    parser.add_argument("--sim", action="store_true", help="usar datos simulados, sin radio")
    parser.add_argument("--velocidad", type=float, default=1.0,
                        help="solo con --sim: 2 va el doble de rápido (1 = un paquete por segundo)")
    parser.add_argument("--equipo", default="0000", help="TEAM_NUMBER del firmware")
    args = parser.parse_args()
    if bool(args.puerto) == args.sim:
        parser.error("indica un puerto (por ejemplo COM5) o --sim, solo una de las dos cosas")
    if args.velocidad <= 0:
        parser.error("--velocidad tiene que ser mayor que 0")

    logs = Path(__file__).parent / "logs"
    if args.sim:
        from simulator import SimulatedRadio
        open_radio, source, logs = lambda: SimulatedRadio(args.equipo, period=1 / args.velocidad), "SIMULACIÓN", logs / "simulacion"
    else:
        from radio import Radio
        open_radio, source = lambda: Radio(args.puerto), args.puerto

    # Con la sincronización vertical activada, el componente 3D frena toda la ventana
    # (de 30 a 4 fotogramas por segundo). Hay que quitarla antes de crear la aplicación.
    surface = QSurfaceFormat()
    surface.setSwapInterval(0)
    QSurfaceFormat.setDefaultFormat(surface)

    app = QApplication(sys.argv)
    window = Window(open_radio, args.equipo, logs, source)
    window.showMaximized()
    window.receiver.start()
    sys.exit(app.exec())


if __name__ == "__main__":
    main()
