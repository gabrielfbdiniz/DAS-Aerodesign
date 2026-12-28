"""
Camada de comunicacao serial (pyserial) para Estacao de Solo (XBee/SiK) e Bancada (USB-C).

Funciona 100% offline: lista portas COM locais do sistema, envia comandos binarios
ou comandos de texto do Zephyr Shell ('das ...') e recebe quadros de telemetria.
"""

from __future__ import annotations

import time
from typing import Any

try:
    import serial
    import serial.tools.list_ports
    HAS_PYSERIAL = True
except ImportError:
    HAS_PYSERIAL = False


def list_serial_ports() -> list[dict[str, str]]:
    """Lista todas as portas seriais (USB-C DAS V2.1 ou radio XBee/SiK) conectadas no PC."""
    if not HAS_PYSERIAL:
        return []
    ports = []
    for p in serial.tools.list_ports.comports():
        ports.append(
            {
                "device": p.device,
                "description": p.description or "Porta Serial",
                "hwid": p.hwid or "",
            }
        )
    return ports


def send_shell_command(port: str, command: str, baudrate: int = 115200, read_s: float = 0.6) -> str:
    """
    Envia um comando de texto ao Zephyr Shell ('das info', 'das imu read', etc.)
    via USB-C (J201) com DTR ativo e retorna a resposta capturada.
    """
    if not HAS_PYSERIAL:
        raise RuntimeError("Biblioteca 'pyserial' nao instalada. Rode: pip install -r software/requirements.txt")

    with serial.Serial(port=port, baudrate=baudrate, timeout=0.1) as ser:
        ser.dtr = True  # Obrigatorio para o Zephyr USB-CDC responder!
        ser.rts = True
        time.sleep(0.05)
        ser.reset_input_buffer()
        ser.write((command.strip() + "\r\n").encode("utf-8"))
        ser.flush()

        chunks: list[bytes] = []
        deadline = time.monotonic() + read_s
        while time.monotonic() < deadline:
            data = ser.read(512)
            if data:
                chunks.append(data)
            else:
                time.sleep(0.02)
        return b"".join(chunks).decode("utf-8", errors="replace")


def send_binary_command(port: str, frame: bytes, baudrate: int = 57600) -> bytes:
    """Envia um quadro binario do protocolo DAS (ex.: CMD_CAL_ZERO, CMD_LOG_START) pelo radio/USB."""
    if not HAS_PYSERIAL:
        raise RuntimeError("Biblioteca 'pyserial' nao instalada.")

    with serial.Serial(port=port, baudrate=baudrate, timeout=0.3) as ser:
        ser.dtr = True
        ser.write(frame)
        ser.flush()
        time.sleep(0.15)
        return ser.read(256)
