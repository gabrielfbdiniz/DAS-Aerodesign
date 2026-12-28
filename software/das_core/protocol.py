"""
Codificador/decodificador binario do protocolo DAS V2.1.

Espelha byte a byte firmware/app/src/das_protocol.h e docs/PROTOCOL_AND_LOG_FORMAT.md.
Usado tanto para ler arquivos .bin do MicroSD (J501) quanto para telemetria ao vivo
(J505 XBee/SiK ou J201 USB-C).
"""

from __future__ import annotations

import math
import struct
from dataclasses import dataclass
from enum import IntEnum
from pathlib import Path
from typing import Any

DAS_PROTO_SYNC1 = 0xDA
DAS_PROTO_SYNC2 = 0x52
DAS_PROTO_VERSION = 0x01

HDR_FMT = "<BBBBHI"
HDR_SIZE = struct.calcsize(HDR_FMT)  # 10 bytes


class MsgId(IntEnum):
    HEALTH = 0x01
    IMU = 0x02
    BARO_MAG = 0x03
    GNSS = 0x04
    VESC_CAN1 = 0x05
    RC_SBUS = 0x06
    AIRDATA_CAN2 = 0x07
    SURFACES_CAN2 = 0x08
    ATTITUDE = 0x09
    EVENT = 0x0A

    CMD_PING = 0x80
    CMD_CAL_ZERO = 0x81
    CMD_LOG_START = 0x82
    CMD_LOG_STOP = 0x83
    CMD_MARK_EVENT = 0x84
    CMD_ACK = 0x8F


class SysState(IntEnum):
    IDLE = 0
    CALIBRATING = 1
    LOGGING = 2
    FAULT = 3


SENSOR_BITS: dict[int, str] = {
    0: "ICM-42688-P (U301)",
    1: "BMI088 (U302)",
    2: "MS5611 (U303)",
    3: "IST8310 (U304)",
    4: "ZED-F9P GNSS (U401)",
    5: "MicroSD (J501)",
    6: "CAN1 VESC (J502)",
    7: "CAN2 Sensores (J503)",
    8: "RC SBUS (J504)",
}

EVENT_NAMES: dict[int, str] = {
    1: "DECOLAGEM",
    2: "MANOBRA",
    3: "POUSO",
    4: "ANOMALIA",
    5: "CAL_ZERO",
}

CARR_SOLN_NAMES: dict[int, str] = {
    0: "Autonomo (Sem RTK)",
    1: "RTK Float",
    2: "RTK Fixed",
}

PAYLOAD_FORMATS: dict[int, str] = {
    MsgId.HEALTH: "<BHHHHhHBH",        # 16 B
    MsgId.IMU: "<BBhffffff",           # 28 B
    MsgId.BARO_MAG: "<ffffff",         # 24 B
    MsgId.GNSS: "<iiiiiiIIBBBB",       # 36 B
    MsgId.VESC_CAN1: "<iffffhh",       # 24 B
    MsgId.RC_SBUS: "<8HBBH",           # 20 B
    MsgId.AIRDATA_CAN2: "<6f",         # 24 B
    MsgId.SURFACES_CAN2: "<5f",        # 20 B
    MsgId.ATTITUDE: "<4f",             # 16 B
    MsgId.EVENT: "<HIH",               # 8 B
    MsgId.CMD_PING: "<I",              # 4 B
    MsgId.CMD_CAL_ZERO: "<I",          # 4 B
    MsgId.CMD_LOG_START: "<I",         # 4 B
    MsgId.CMD_LOG_STOP: "<I",          # 4 B
    MsgId.CMD_MARK_EVENT: "<I",        # 4 B
    MsgId.CMD_ACK: "<BBHI",            # 8 B
}


def crc16_ccitt(data: bytes | bytearray | memoryview) -> int:
    """CRC-16/CCITT-FALSE (poly=0x1021, init=0xFFFF) — identico ao firmware C."""
    crc = 0xFFFF
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    return crc


def pack_frame(msg_id: int, timestamp_ms: int, payload: bytes) -> bytes:
    """Empacota um quadro completo com sync, cabecalho, payload e CRC-16."""
    hdr = struct.pack(
        HDR_FMT,
        DAS_PROTO_SYNC1,
        DAS_PROTO_SYNC2,
        DAS_PROTO_VERSION,
        int(msg_id),
        len(payload),
        int(timestamp_ms) & 0xFFFFFFFF,
    )
    crc = crc16_ccitt(hdr[2:] + payload)
    return hdr + payload + struct.pack("<H", crc)


def pack_command(cmd_id: MsgId, param: int = 0, timestamp_ms: int = 0) -> bytes:
    """Empacota um comando remoto de 4 bytes (Solo -> Placa)."""
    return pack_frame(cmd_id, timestamp_ms, struct.pack("<I", param & 0xFFFFFFFF))


def unpack_payload(msg_id: int, timestamp_ms: int, payload: bytes) -> dict[str, Any]:
    """Decodifica o payload binario em dicionario com unidades fisicas SI."""
    t_s = timestamp_ms / 1000.0
    fmt = PAYLOAD_FORMATS.get(msg_id)
    if fmt is None or len(payload) != struct.calcsize(fmt):
        return {"time_s": t_s, "msg_id": msg_id, "raw_hex": payload.hex()}

    vals = struct.unpack(fmt, payload)

    if msg_id == MsgId.HEALTH:
        state, smask, fmask, fid, sd_mb, cpu_c10, loop_hz, flags, _ = vals
        return {
            "time_s": t_s,
            "state": state,
            "state_name": SysState(state).name if state in SysState._value2member_map_ else f"UNK({state})",
            "sensor_mask": smask,
            "fault_mask": fmask,
            "flight_id": fid,
            "sd_free_mb": sd_mb,
            "cpu_temp_c": cpu_c10 / 10.0,
            "loop_hz": loop_hz,
            "flags": flags,
        }

    if msg_id == MsgId.IMU:
        imu_id, _, temp_c100, ax, ay, az, gx, gy, gz = vals
        return {
            "time_s": t_s,
            "imu_id": imu_id,
            "ax_mps2": ax,
            "ay_mps2": ay,
            "az_mps2": az,
            "gx_rads": gx,
            "gy_rads": gy,
            "gz_rads": gz,
            "temp_c": temp_c100 / 100.0,
        }

    if msg_id == MsgId.BARO_MAG:
        press_pa, temp_c, alt_qfe_m, mx, my, mz = vals
        return {
            "time_s": t_s,
            "press_pa": press_pa,
            "temp_c": temp_c,
            "alt_qfe_m": alt_qfe_m,
            "mx_ut": mx,
            "my_ut": my,
            "mz_ut": mz,
        }

    if msg_id == MsgId.GNSS:
        lat_e7, lon_e7, alt_mm, vn_mms, ve_mms, vd_mms, hacc_mm, vacc_mm, fix_type, carr, num_sv, flags = vals
        vn = vn_mms / 1000.0
        ve = ve_mms / 1000.0
        vd = vd_mms / 1000.0
        return {
            "time_s": t_s,
            "lat_deg": lat_e7 / 1e7,
            "lon_deg": lon_e7 / 1e7,
            "alt_msl_m": alt_mm / 1000.0,
            "vn_mps": vn,
            "ve_mps": ve,
            "vd_mps": vd,
            "v_ground_mps": math.hypot(vn, ve),
            "hacc_m": hacc_mm / 1000.0,
            "vacc_m": vacc_mm / 1000.0,
            "fix_type": fix_type,
            "carr_soln": carr,
            "carr_soln_name": CARR_SOLN_NAMES.get(carr, f"UNK({carr})"),
            "num_sv": num_sv,
            "flags": flags,
        }

    if msg_id == MsgId.VESC_CAN1:
        erpm, i_mot, i_bat, v_bat, duty, tfet_c10, tmot_c10 = vals
        return {
            "time_s": t_s,
            "erpm": erpm,
            "i_motor_a": i_mot,
            "i_batt_a": i_bat,
            "v_batt_v": v_bat,
            "power_w": v_bat * i_bat,
            "duty": duty,
            "temp_fet_c": tfet_c10 / 10.0,
            "temp_mot_c": tmot_c10 / 10.0,
        }

    if msg_id == MsgId.RC_SBUS:
        *chs, flags, rssi, _ = vals
        return {
            "time_s": t_s,
            "ch1": chs[0],
            "ch2": chs[1],
            "ch3": chs[2],
            "ch4": chs[3],
            "ch5": chs[4],
            "ch6": chs[5],
            "ch7": chs[6],
            "ch8": chs[7],
            "failsafe": int((flags & 0x01) != 0),
            "frame_lost": int((flags & 0x02) != 0),
            "rssi": rssi,
        }

    if msg_id == MsgId.AIRDATA_CAN2:
        dp1, dp2, dp3, dp4, tas, aoa = vals
        return {
            "time_s": t_s,
            "dp1_pa": dp1,
            "dp2_pa": dp2,
            "dp3_pa": dp3,
            "dp4_pa": dp4,
            "tas_mps": tas,
            "aoa_deg": aoa,
        }

    if msg_id == MsgId.SURFACES_CAN2:
        elev, ail, rud, flap, nz = vals
        return {
            "time_s": t_s,
            "elev_deg": elev,
            "ail_deg": ail,
            "rud_deg": rud,
            "flap_deg": flap,
            "load_factor_g": nz,
        }

    if msg_id == MsgId.ATTITUDE:
        roll, pitch, yaw, alt_fused = vals
        return {
            "time_s": t_s,
            "roll_deg": roll,
            "pitch_deg": pitch,
            "yaw_deg": yaw,
            "alt_fused_m": alt_fused,
        }

    if msg_id == MsgId.EVENT:
        code, arg, _ = vals
        return {
            "time_s": t_s,
            "event_code": code,
            "event_name": EVENT_NAMES.get(code, f"EVT_{code}"),
            "arg": arg,
        }

    if msg_id == MsgId.CMD_ACK:
        ack_id, res, _, detail = vals
        return {
            "time_s": t_s,
            "ack_msg_id": ack_id,
            "result": res,
            "ok": res == 0,
            "detail": detail,
        }

    return {"time_s": t_s, "param": vals[0]}


@dataclass
class DecodedPacket:
    msg_id: int
    timestamp_ms: int
    data: dict[str, Any]


class StreamParser:
    """Parser incremental resistente a perda de bytes/ruido de radio RF."""

    def __init__(self) -> None:
        self._buf = bytearray()
        self.frames_ok = 0
        self.crc_errors = 0

    def feed(self, chunk: bytes | bytearray) -> list[DecodedPacket]:
        self._buf.extend(chunk)
        out: list[DecodedPacket] = []

        while len(self._buf) >= HDR_SIZE + 2:
            # Procura sync [0xDA, 0x52]
            idx = self._buf.find(bytes((DAS_PROTO_SYNC1, DAS_PROTO_SYNC2)))
            if idx < 0:
                # Mantem ultimo byte caso seja 0xDA aguardando 0x52
                if self._buf and self._buf[-1] == DAS_PROTO_SYNC1:
                    del self._buf[:-1]
                else:
                    self._buf.clear()
                break
            if idx > 0:
                del self._buf[:idx]

            if len(self._buf) < HDR_SIZE + 2:
                break

            _, _, ver, msg_id, plen, ts_ms = struct.unpack_from(HDR_FMT, self._buf, 0)
            if ver != DAS_PROTO_VERSION or plen > 240:
                del self._buf[0]
                continue

            total_len = HDR_SIZE + plen + 2
            if len(self._buf) < total_len:
                break

            frame = bytes(self._buf[:total_len])
            crc_rx = struct.unpack_from("<H", frame, HDR_SIZE + plen)[0]
            crc_calc = crc16_ccitt(frame[2 : HDR_SIZE + plen])

            if crc_rx != crc_calc:
                self.crc_errors += 1
                del self._buf[0]
                continue

            del self._buf[:total_len]
            self.frames_ok += 1
            payload = frame[HDR_SIZE : HDR_SIZE + plen]
            out.append(DecodedPacket(msg_id=msg_id, timestamp_ms=ts_ms, data=unpack_payload(msg_id, ts_ms, payload)))

        return out


def decode_log_bytes(raw: bytes) -> tuple[dict[str, list[dict[str, Any]]], dict[str, int]]:
    """Decodifica um arquivo .bin completo em tabelas separadas por subsistema."""
    parser = StreamParser()
    packets = parser.feed(raw)

    tables: dict[str, list[dict[str, Any]]] = {
        "health": [],
        "imu_icm42688": [],
        "imu_bmi088": [],
        "baro_mag": [],
        "gnss": [],
        "vesc_can1": [],
        "rc_sbus": [],
        "airdata_can2": [],
        "surfaces_can2": [],
        "attitude": [],
        "events": [],
    }

    for pkt in packets:
        mid = pkt.msg_id
        d = pkt.data
        if mid == MsgId.HEALTH:
            tables["health"].append(d)
        elif mid == MsgId.IMU:
            key = "imu_icm42688" if d.get("imu_id", 0) == 0 else "imu_bmi088"
            row = {k: v for k, v in d.items() if k != "imu_id"}
            tables[key].append(row)
        elif mid == MsgId.BARO_MAG:
            tables["baro_mag"].append(d)
        elif mid == MsgId.GNSS:
            tables["gnss"].append(d)
        elif mid == MsgId.VESC_CAN1:
            tables["vesc_can1"].append(d)
        elif mid == MsgId.RC_SBUS:
            tables["rc_sbus"].append(d)
        elif mid == MsgId.AIRDATA_CAN2:
            tables["airdata_can2"].append(d)
        elif mid == MsgId.SURFACES_CAN2:
            tables["surfaces_can2"].append(d)
        elif mid == MsgId.ATTITUDE:
            tables["attitude"].append(d)
        elif mid == MsgId.EVENT:
            tables["events"].append(d)

    stats = {
        "frames_ok": parser.frames_ok,
        "crc_errors": parser.crc_errors,
        "bytes_total": len(raw),
    }
    return tables, stats


def decode_log_file(path: str | Path) -> tuple[dict[str, list[dict[str, Any]]], dict[str, int]]:
    """Le e decodifica um arquivo .bin gravado pelo DAS V2.1."""
    return decode_log_bytes(Path(path).read_bytes())
