"""
Simulador de voo sintetico AeroDesign ITA (gera .bin real no protocolo DAS V2.1).

Permite validar o pos-processamento, os graficos por area, a exportacao CSV (Julia/Python)
e a Estacao de Solo 100% offline antes mesmo da placa fisica ficar pronta!

Perfil simulado (70 s):
  0 - 8 s   : Taxi / parado na cabeceira (QFE = 0 m, motor parado)
  8 - 14 s  : Corrida de decolagem (aceleracao ~5.5 m/s^2, motor 52 A, 4S LiPo)
  14 - 26 s : Subida inicial ate ~32 m
  26 - 52 s : Circuito oval com curva coordenada (~2.1 g) + modo de vibracao 42 Hz na asa (BMI088)
  52 - 64 s : Aproximacao e flare
  64 - 70 s : Toque e desaceleracao na pista
"""

from __future__ import annotations

import math
import struct
from pathlib import Path
import numpy as np

from .protocol import (
    MsgId,
    SysState,
    PAYLOAD_FORMATS,
    pack_frame,
)


def generate_synthetic_flight_bin(
    duration_s: float = 70.0,
    imu_hz: int = 200,
    seed: int = 42,
) -> bytes:
    """Gera um log binario .bin completo fiel ao protocolo DAS V2.1."""
    rng = np.random.default_rng(seed)
    chunks: list[bytes] = []

    # Ponto de referencia: pista DCTA / SJC (Sao Jose dos Campos)
    lat0 = -23.2289
    lon0 = -45.8628
    alt0_msl = 640.0
    p0_pa = 94250.0  # ~640 m em SJC
    rho = 1.15       # kg/m^3

    all_sensors_ok = 0x01FF  # bits 0..8 todos OK
    n_steps = int(duration_s * imu_hz)

    # Integracao simples de posicao East/North
    pos_n = 0.0
    pos_e = 0.0
    heading_rad = 0.0
    dt = 1.0 / imu_hz

    for step in range(n_steps):
        t = step * dt
        ts_ms = int(round(t * 1000.0))

        # --- Perfil cinematico ---
        if t < 8.0:
            tas = 0.0
            alt = 0.0
            climb = 0.0
            pitch = 2.0
            roll = 0.0
            throttle = 0.05
            elev_cmd = 0.0
            ail_cmd = 0.0
            nz = 1.0
        elif t < 14.0:
            # Corrida de decolagem (~6 s, ~50 m)
            u = (t - 8.0) / 6.0
            tas = 16.5 * u
            alt = 0.0 if t < 13.2 else 2.2 * (t - 13.2)
            climb = 0.0 if t < 13.2 else 2.8
            pitch = 2.0 + (10.0 if t >= 13.0 else 1.5 * u)
            roll = 0.0
            throttle = 0.95
            elev_cmd = 12.0 if t >= 13.0 else 0.0
            ail_cmd = 0.0
            nz = 1.0 + (0.45 if t >= 13.0 else 0.0)
        elif t < 26.0:
            # Subida ate ~32 m
            u = (t - 14.0) / 12.0
            tas = 16.5 + 2.5 * u
            alt = 1.8 + 30.2 * math.sin(u * math.pi / 2.0)
            climb = 30.2 * (math.pi / 24.0) * math.cos(u * math.pi / 2.0)
            pitch = 11.0 * (1.0 - 0.6 * u)
            roll = 0.0
            throttle = 0.85
            elev_cmd = 4.0 * (1.0 - u)
            ail_cmd = 0.0
            nz = 1.05
        elif t < 52.0:
            # Circuito com 2 curvas fortes (~2.1g em 34-40s)
            tas = 19.5 + 1.2 * math.sin(0.3 * (t - 26.0))
            alt = 32.0 + 2.0 * math.sin(0.25 * (t - 26.0))
            climb = 0.5 * math.cos(0.25 * (t - 26.0))
            in_turn = 34.0 <= t <= 42.0
            roll = 58.0 * math.sin((t - 34.0) / 8.0 * math.pi) if in_turn else 15.0 * math.sin(0.35 * (t - 26.0))
            pitch = 3.5 + (4.5 if in_turn else 0.0)
            throttle = 0.72 if in_turn else 0.62
            ail_cmd = roll * 0.25
            elev_cmd = 6.5 if in_turn else 1.5
            nz = 1.0 / max(math.cos(math.radians(roll)), 0.45)
        elif t < 64.0:
            # Aproximacao e pouso
            u = (t - 52.0) / 12.0
            tas = 19.0 - 7.5 * u
            alt = max(0.0, 32.0 * (1.0 - u) ** 1.2)
            climb = -2.8 * (1.0 - 0.3 * u)
            pitch = -3.0 + (9.0 if t > 61.5 else 0.0)
            roll = 0.0
            throttle = 0.25 if t < 60.0 else 0.05
            elev_cmd = 10.0 if t > 61.5 else -2.0
            ail_cmd = 0.0
            nz = 1.25 if t > 61.5 else 0.95
        else:
            # Desaceleracao no solo
            u = (t - 64.0) / 6.0
            tas = max(0.0, 11.5 * (1.0 - u))
            alt = 0.0
            climb = 0.0
            pitch = 2.0
            roll = 0.0
            throttle = 0.0
            elev_cmd = 0.0
            ail_cmd = 0.0
            nz = 1.0

        # Taxa de guinada coordenada aproximada
        yaw_rate = (9.80665 * math.tan(math.radians(roll)) / max(tas, 8.0)) if tas > 8.0 else 0.0
        heading_rad += yaw_rate * dt
        vn = tas * math.cos(heading_rad)
        ve = tas * math.sin(heading_rad)
        vd = -climb
        pos_n += vn * dt
        pos_e += ve * dt

        # Vibracao aeroelastica/motor (42 Hz motor + harmonica 84 Hz na asa)
        vib_amp = (0.15 + 3.8 * throttle) if tas > 5.0 else 0.05
        vib_42hz = vib_amp * math.sin(2.0 * math.pi * 42.0 * t) + 0.35 * vib_amp * math.sin(2.0 * math.pi * 84.0 * t)

        # --- Eventos importantes ---
        if step == int(8.0 * imu_hz):
            chunks.append(pack_frame(MsgId.EVENT, ts_ms, struct.pack(PAYLOAD_FORMATS[MsgId.EVENT], 1, 0, 0)))
        elif step == int(34.0 * imu_hz):
            chunks.append(pack_frame(MsgId.EVENT, ts_ms, struct.pack(PAYLOAD_FORMATS[MsgId.EVENT], 2, 21, 0)))
        elif step == int(64.0 * imu_hz):
            chunks.append(pack_frame(MsgId.EVENT, ts_ms, struct.pack(PAYLOAD_FORMATS[MsgId.EVENT], 3, 0, 0)))

        # --- IMU1 (ICM-42688-P) e IMU2 (BMI088) a imu_hz ---
        ax_base = (2.8 if 8.0 <= t < 14.0 else (-1.8 if t >= 64.0 and tas > 0.2 else 0.0))
        az_base = -9.80665 * nz

        # IMU1 (baixo ruido)
        chunks.append(
            pack_frame(
                MsgId.IMU,
                ts_ms,
                struct.pack(
                    PAYLOAD_FORMATS[MsgId.IMU],
                    0,
                    0,
                    3450,
                    ax_base + float(rng.normal(0, 0.08)),
                    float(rng.normal(0, 0.08)) + 0.25 * vib_42hz,
                    az_base + float(rng.normal(0, 0.10)) + 0.6 * vib_42hz,
                    math.radians(0.0) + float(rng.normal(0, 0.005)),
                    math.radians(0.0) + float(rng.normal(0, 0.005)),
                    yaw_rate + float(rng.normal(0, 0.005)),
                ),
            )
        )
        # IMU2 (BMI088 — captura vibracao plena sem saturar)
        chunks.append(
            pack_frame(
                MsgId.IMU,
                ts_ms,
                struct.pack(
                    PAYLOAD_FORMATS[MsgId.IMU],
                    1,
                    0,
                    3510,
                    ax_base + float(rng.normal(0, 0.12)),
                    float(rng.normal(0, 0.12)) + 0.5 * vib_42hz,
                    az_base + float(rng.normal(0, 0.15)) + 1.0 * vib_42hz,
                    float(rng.normal(0, 0.008)),
                    float(rng.normal(0, 0.008)),
                    yaw_rate + float(rng.normal(0, 0.008)),
                ),
            )
        )

        # --- Pacotes 50 Hz (a cada imu_hz/50 passos) ---
        if step % max(1, imu_hz // 50) == 0:
            # Baro + Mag
            press_pa = p0_pa * (1.0 - alt / 44330.0) ** 5.255 + float(rng.normal(0, 1.5))
            mx = 24.0 * math.cos(heading_rad) + float(rng.normal(0, 0.2))
            my = -24.0 * math.sin(heading_rad) + float(rng.normal(0, 0.2))
            mz = -14.5 + float(rng.normal(0, 0.2))
            chunks.append(
                pack_frame(
                    MsgId.BARO_MAG,
                    ts_ms,
                    struct.pack(PAYLOAD_FORMATS[MsgId.BARO_MAG], press_pa, 27.5, alt + float(rng.normal(0, 0.12)), mx, my, mz),
                )
            )

            # VESC CAN1 (4S LiPo 16.4 V -> 15.4 V sob carga)
            i_batt = 1.2 + 52.0 * (throttle ** 1.6) + float(rng.normal(0, 0.4))
            i_mot = i_batt * (1.0 + 0.35 * (1.0 - throttle))
            v_batt = 16.4 - 0.015 * i_batt - 0.008 * t
            erpm = int(42000 * throttle)
            chunks.append(
                pack_frame(
                    MsgId.VESC_CAN1,
                    ts_ms,
                    struct.pack(
                        PAYLOAD_FORMATS[MsgId.VESC_CAN1],
                        erpm,
                        i_mot,
                        i_batt,
                        v_batt,
                        throttle,
                        int((32.0 + 0.25 * t) * 10),
                        int((38.0 + 0.35 * t) * 10),
                    ),
                )
            )

            # RC SBUS (172..1811 centrado em 992)
            ch_ail = int(992 + ail_cmd * 35)
            ch_ele = int(992 + elev_cmd * 38)
            ch_thr = int(172 + throttle * (1811 - 172))
            ch_rud = int(992 + math.degrees(yaw_rate) * 6)
            chunks.append(
                pack_frame(
                    MsgId.RC_SBUS,
                    ts_ms,
                    struct.pack(
                        PAYLOAD_FORMATS[MsgId.RC_SBUS],
                        max(172, min(1811, ch_ail)),
                        max(172, min(1811, ch_ele)),
                        max(172, min(1811, ch_thr)),
                        max(172, min(1811, ch_rud)),
                        1800,  # CH5: Log ON
                        992,
                        992,
                        992,
                        0,
                        98,
                        0,
                    ),
                )
            )

            # CAN2 Airdata (4 Pitots ao longo da asa)
            q_dyn = 0.5 * rho * tas * tas
            dp = [max(0.0, q_dyn * (1.0 + k * 0.02) + float(rng.normal(0, 0.8))) for k in (-1, 0, 1, 0.5)]
            aoa = 3.2 + 0.45 * elev_cmd + float(rng.normal(0, 0.15))
            chunks.append(
                pack_frame(
                    MsgId.AIRDATA_CAN2,
                    ts_ms,
                    struct.pack(PAYLOAD_FORMATS[MsgId.AIRDATA_CAN2], dp[0], dp[1], dp[2], dp[3], tas, aoa),
                )
            )

            # CAN2 Deflexao de superficies (com leve atraso/elasticidade vs comando)
            chunks.append(
                pack_frame(
                    MsgId.SURFACES_CAN2,
                    ts_ms,
                    struct.pack(
                        PAYLOAD_FORMATS[MsgId.SURFACES_CAN2],
                        elev_cmd * 0.92 + float(rng.normal(0, 0.15)),
                        ail_cmd * 0.90 + float(rng.normal(0, 0.15)),
                        math.degrees(yaw_rate) * 0.3,
                        0.0,
                        nz,
                    ),
                )
            )

            # Attitude EKF
            chunks.append(
                pack_frame(
                    MsgId.ATTITUDE,
                    ts_ms,
                    struct.pack(
                        PAYLOAD_FORMATS[MsgId.ATTITUDE],
                        roll,
                        pitch,
                        (math.degrees(heading_rad) + 360.0) % 360.0,
                        alt,
                    ),
                )
            )

        # --- GNSS 10 Hz ---
        if step % max(1, imu_hz // 10) == 0:
            lat = lat0 + (pos_n / 111320.0)
            lon = lon0 + (pos_e / (111320.0 * math.cos(math.radians(lat0))))
            carr = 2 if t > 4.0 else 1  # RTK Float -> RTK Fixed
            hacc_mm = 14 if carr == 2 else 320
            vacc_mm = 22 if carr == 2 else 480
            chunks.append(
                pack_frame(
                    MsgId.GNSS,
                    ts_ms,
                    struct.pack(
                        PAYLOAD_FORMATS[MsgId.GNSS],
                        int(lat * 1e7),
                        int(lon * 1e7),
                        int((alt0_msl + alt) * 1000.0),
                        int(vn * 1000.0),
                        int(ve * 1000.0),
                        int(vd * 1000.0),
                        hacc_mm,
                        vacc_mm,
                        3,
                        carr,
                        24,
                        0,
                    ),
                )
            )

        # --- Health 2 Hz ---
        if step % max(1, imu_hz // 2) == 0:
            chunks.append(
                pack_frame(
                    MsgId.HEALTH,
                    ts_ms,
                    struct.pack(
                        PAYLOAD_FORMATS[MsgId.HEALTH],
                        int(SysState.LOGGING),
                        all_sensors_ok,
                        0,
                        1,
                        14820,
                        365,
                        imu_hz,
                        0,
                        0,
                    ),
                )
            )

    return b"".join(chunks)


def save_synthetic_flight(output_path: str | Path, duration_s: float = 70.0) -> Path:
    p = Path(output_path)
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(generate_synthetic_flight_bin(duration_s=duration_s))
    return p
