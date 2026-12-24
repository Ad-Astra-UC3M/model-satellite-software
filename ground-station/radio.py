"""Radio LoRa de tierra: un módulo Wio-E5 conectado por USB (puerto serie).

Se maneja con comandos AT, igual que en el firmware (wio_e5.c). La configuración
de radio tiene que ser la misma que la de board_config.h.
"""

import time

import serial  # paquete "pyserial"

BAUDRATE = 9600
FREQ_MHZ = 868
SF = 7
BW_KHZ = 125
TX_POWER_DBM = 14
TX_TIMEOUT_S = 3.0


class RadioError(Exception):
    """El módulo de radio no responde como debe."""


class Radio:
    def __init__(self, port: str):
        self._serial = serial.Serial(port, BAUDRATE, timeout=0.05)
        self._buffer = b""
        self.rssi = None   # potencia del último mensaje recibido, en dBm

        self._command("AT", "+AT: OK")
        self._command("AT+MODE=TEST", "+MODE: TEST")
        self._command(
            f"AT+TEST=RFCFG,{FREQ_MHZ},SF{SF},{BW_KHZ},12,15,{TX_POWER_DBM},ON,OFF,OFF",
            "+TEST: RFCFG",
        )
        self._listen()

    def receive(self, timeout: float = 0.2) -> str | None:
        """Espera un mensaje del satélite. Devuelve None si no llega a tiempo."""
        deadline = time.monotonic() + timeout
        while (line := self._read_line(deadline)) is not None:
            # "+TEST: LEN:12, RSSI:-50, SNR:9" llega antes de cada mensaje
            if "RSSI:" in line:
                self.rssi = int(line.split("RSSI:")[1].split(",")[0])
            # '+TEST: RX "48656C6C6F"': el mensaje viene en hexadecimal
            elif line.startswith('+TEST: RX "'):
                try:
                    return bytes.fromhex(line.split('"')[1]).decode("utf-8", errors="replace")
                except ValueError:
                    continue   # línea cortada o corrupta: se ignora
        return None

    def send(self, text: str) -> None:
        """Envía un mensaje y deja la radio escuchando otra vez."""
        if '"' in text:
            raise ValueError("el mensaje no puede llevar comillas dobles")
        self._command(f'AT+TEST=TXLRSTR,"{text}"', "TX DONE", TX_TIMEOUT_S)
        self._listen()

    def close(self) -> None:
        self._serial.close()

    def _listen(self) -> None:
        self._command("AT+TEST=RXLRPKT", "+TEST: RXLRPKT")

    def _command(self, command: str, expected: str, timeout: float = 1.0) -> None:
        """Envía un comando AT y espera una respuesta que contenga "expected"."""
        self._serial.write(f"{command}\r\n".encode())
        deadline = time.monotonic() + timeout
        while (line := self._read_line(deadline)) is not None:
            if expected in line:
                return
        raise RadioError(f"sin respuesta a {command!r}")

    def _read_line(self, deadline: float) -> str | None:
        """Devuelve la siguiente línea completa del módulo, o None al vencer el plazo."""
        while True:
            if b"\n" in self._buffer:
                line, self._buffer = self._buffer.split(b"\n", 1)
                if line.strip():
                    return line.decode("ascii", errors="replace").strip()
                continue
            if time.monotonic() >= deadline:
                return None
            self._buffer += self._serial.read(self._serial.in_waiting or 1)
