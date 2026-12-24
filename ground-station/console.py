"""Estación de tierra: muestra la telemetría, la guarda en CSV y envía comandos.

Uso:    python console.py COM5 --equipo 0000
Luego:  escribir un comando y pulsar Intro, por ejemplo
            SEPARAR
            SET_TIME 23/12/2026 10:00:00
        "salir" o Ctrl+C para terminar.
"""

import argparse
import queue
import threading
import time
from pathlib import Path

import telemetry
from radio import Radio

# Si no llega telemetría en este tiempo, el comando se envía igualmente
MAX_WAIT_S = 2.0


def read_keyboard(commands: queue.Queue) -> None:
    """Se ejecuta en un hilo aparte para que input() no bloquee la recepción."""
    while True:
        try:
            text = input().strip()
        except EOFError:
            return
        if text:
            commands.put(text)


def build_command(team: str, text: str) -> str:
    """Convierte "servo 1 90" en "CMD,<equipo>,SERVO,1 90"."""
    name, _, arg = text.partition(" ")
    command = f"CMD,{team},{name.upper()}"
    arg = arg.strip().upper()
    return f"{command},{arg}" if arg else command


def show(packet: telemetry.Telemetry, rssi: int | None) -> None:
    print(
        f"#{packet.paquete} estado {packet.estado} error {packet.error} | "
        f"{packet.altitud_m:.1f} m, {packet.vel_descenso_ms:.2f} m/s | "
        f"{packet.temperatura_c:.1f} °C, {packet.bateria_v:.2f} V | "
        f"GPS {packet.latitud:.6f}, {packet.longitud:.6f} | RSSI {rssi} dBm"
    )


def main() -> None:
    parser = argparse.ArgumentParser(description="Estación de tierra SiGMA")
    parser.add_argument("puerto", help="puerto serie del Wio-E5, por ejemplo COM5")
    parser.add_argument("--equipo", default="0000", help="TEAM_NUMBER del firmware")
    args = parser.parse_args()

    radio = Radio(args.puerto)
    log = telemetry.CsvLog(Path(__file__).parent / "logs", args.equipo)
    print(f"Escuchando. Guardando en {log.path}")

    commands: queue.Queue = queue.Queue()
    threading.Thread(target=read_keyboard, args=(commands,), daemon=True).start()

    pending = None         # comando escrito que aún no se ha enviado
    pending_since = 0.0
    try:
        while True:
            line = radio.receive()
            if line is not None:
                try:
                    packet, ack = telemetry.parse(line)
                except ValueError as error:
                    print(f"Línea no válida ({error}): {line}")
                else:
                    # Puede haber otros equipos emitiendo en la misma frecuencia
                    if packet.equipo != args.equipo:
                        continue
                    log.write(line)
                    show(packet, radio.rssi)
                    if ack:
                        print(f">>> El satélite responde {ack}")

            if pending is None and not commands.empty():
                text = commands.get()
                if text.lower() == "salir":
                    break
                pending = build_command(args.equipo, text)
                pending_since = time.monotonic()

            # El satélite no puede recibir mientras transmite, así que se envía justo
            # después de recibir un paquete, cuando vuelve a estar escuchando.
            if pending and (line is not None or time.monotonic() - pending_since > MAX_WAIT_S):
                try:
                    radio.send(pending)
                    print(f"Enviado: {pending}")
                except ValueError as error:
                    print(f"No se ha enviado: {error}")
                pending = None
    except KeyboardInterrupt:
        pass
    finally:
        log.close()
        radio.close()


if __name__ == "__main__":
    main()
