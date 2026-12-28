"""
Analises fisicas e metricas de ensaio em voo (AeroDesign ITA).

Computa resumo de desempenho (corrida de decolagem, altitude max, Vmax, fator de carga,
potencia/energia VESC) e analise espectral (FFT) das IMUs para aeroelasticidade.
"""

from __future__ import annotations

import math
from typing import Any
import numpy as np
import pandas as pd


def tables_to_dataframes(tables: dict[str, list[dict[str, Any]]]) -> dict[str, pd.DataFrame]:
    return {name: pd.DataFrame(rows) for name, rows in tables.items() if rows}


def compute_local_enu(gnss_df: pd.DataFrame) -> pd.DataFrame:
    """Converte lat/lon para coordenadas locais em metros (East, North) relativas ao ponto inicial."""
    if gnss_df.empty:
        return gnss_df
    df = gnss_df.copy()
    lat0 = df["lat_deg"].iloc[0]
    lon0 = df["lon_deg"].iloc[0]
    alt0 = df["alt_msl_m"].iloc[0]
    cos_lat = math.cos(math.radians(lat0))
    df["north_m"] = (df["lat_deg"] - lat0) * 111320.0
    df["east_m"] = (df["lon_deg"] - lon0) * 111320.0 * cos_lat
    df["up_m"] = df["alt_msl_m"] - alt0
    return df


def compute_flight_summary(dfs: dict[str, pd.DataFrame]) -> dict[str, Any]:
    """Calcula KPIs principais para discussao imediata com o piloto e equipe."""
    summary: dict[str, Any] = {}

    # Duracao total
    all_t = [df["time_s"].max() for df in dfs.values() if not df.empty and "time_s" in df]
    summary["duration_s"] = float(max(all_t)) if all_t else 0.0

    # Altitude & velocidade
    if "baro_mag" in dfs and not dfs["baro_mag"].empty:
        summary["max_alt_qfe_m"] = float(dfs["baro_mag"]["alt_qfe_m"].max())

    if "airdata_can2" in dfs and not dfs["airdata_can2"].empty:
        summary["max_tas_mps"] = float(dfs["airdata_can2"]["tas_mps"].max())

    if "gnss" in dfs and not dfs["gnss"].empty:
        g = compute_local_enu(dfs["gnss"])
        summary["max_v_ground_mps"] = float(g["v_ground_mps"].max())
        summary["min_hacc_m"] = float(g["hacc_m"].min())
        summary["max_num_sv"] = int(g["num_sv"].max())
        rtk_fixed_pct = 100.0 * (g["carr_soln"] == 2).mean()
        summary["rtk_fixed_pct"] = float(rtk_fixed_pct)

        # Estimativa de distancia de corrida de decolagem (v_ground > 1 m/s ate alt > 1.5 m)
        moving = g[g["v_ground_mps"] > 1.0]
        airborne = g[g["up_m"] > 1.5]
        if not moving.empty and not airborne.empty:
            t_start = moving["time_s"].iloc[0]
            t_liftoff = airborne["time_s"].iloc[0]
            if t_liftoff > t_start:
                run = g[(g["time_s"] >= t_start) & (g["time_s"] <= t_liftoff)]
                dn = np.diff(run["north_m"].to_numpy())
                de = np.diff(run["east_m"].to_numpy())
                summary["takeoff_dist_m"] = float(np.sum(np.hypot(dn, de)))
                summary["takeoff_time_s"] = float(t_liftoff - t_start)

    # Fator de carga (IMU / Surfaces)
    if "imu_bmi088" in dfs and not dfs["imu_bmi088"].empty:
        nz = -dfs["imu_bmi088"]["az_mps2"] / 9.80665
        summary["max_load_factor_g"] = float(nz.max())
        summary["min_load_factor_g"] = float(nz.min())
    elif "imu_icm42688" in dfs and not dfs["imu_icm42688"].empty:
        nz = -dfs["imu_icm42688"]["az_mps2"] / 9.80665
        summary["max_load_factor_g"] = float(nz.max())

    # Propulsao VESC (potencia pico + energia consumida Wh / mAh)
    if "vesc_can1" in dfs and not dfs["vesc_can1"].empty:
        v = dfs["vesc_can1"].sort_values("time_s")
        t = v["time_s"].to_numpy()
        p = v["power_w"].to_numpy()
        ib = v["i_batt_a"].to_numpy()
        summary["max_power_w"] = float(np.max(p))
        summary["max_i_batt_a"] = float(np.max(ib))
        summary["min_v_batt_v"] = float(v["v_batt_v"].min())
        if len(t) > 1:
            # Integracao trapezoidal
            dt = np.diff(t)
            energy_j = float(np.sum(0.5 * (p[:-1] + p[1:]) * dt))
            charge_as = float(np.sum(0.5 * (ib[:-1] + ib[1:]) * dt))
            summary["energy_wh"] = energy_j / 3600.0
            summary["consumed_mah"] = (charge_as / 3600.0) * 1000.0

    return summary


def compute_vibration_fft(
    imu_df: pd.DataFrame,
    axis: str = "az_mps2",
    t_start: float | None = None,
    t_end: float | None = None,
) -> tuple[np.ndarray, np.ndarray, float]:
    """
    Calcula o espectro de vibracao (FFT com janela de Hann) para aeroelasticidade.
    Retorna (freqs_hz, amp_mps2, sample_rate_hz).
    """
    if imu_df.empty or axis not in imu_df.columns:
        return np.array([]), np.array([]), 0.0

    df = imu_df
    if t_start is not None:
        df = df[df["time_s"] >= t_start]
    if t_end is not None:
        df = df[df["time_s"] <= t_end]
    if len(df) < 16:
        return np.array([]), np.array([]), 0.0

    t = df["time_s"].to_numpy()
    y = df[axis].to_numpy()
    dt = float(np.median(np.diff(t)))
    if dt <= 0.0:
        return np.array([]), np.array([]), 0.0

    fs = 1.0 / dt
    y_ac = y - np.mean(y)
    win = np.hanning(len(y_ac))
    spec = np.fft.rfft(y_ac * win)
    freqs = np.fft.rfftfreq(len(y_ac), d=dt)
    # Normalizacao de amplitude (correcao de ganho coerente da janela de Hann = 0.5)
    amp = (2.0 / (len(y_ac) * 0.5)) * np.abs(spec)
    return freqs, amp, fs
