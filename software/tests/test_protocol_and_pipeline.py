"""Testes automatizados do protocolo binario, simulador, FFT e exportacao CSV."""

from __future__ import annotations

from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from das_core.analytics import compute_flight_summary, compute_vibration_fft, tables_to_dataframes
from das_core.exporter import export_dataframes_to_dir, export_dataframes_to_zip_bytes
from das_core.protocol import MsgId, StreamParser, crc16_ccitt, decode_log_bytes, pack_command
from das_core.simulator import generate_synthetic_flight_bin


class TestDasSoftwarePipeline(unittest.TestCase):
    def test_crc16_known_vector(self) -> None:
        # Vetor padrao CRC-16/CCITT-FALSE para "123456789" = 0x29B1
        self.assertEqual(crc16_ccitt(b"123456789"), 0x29B1)

    def test_command_roundtrip_with_noise(self) -> None:
        cmd = pack_command(MsgId.CMD_CAL_ZERO, param=0x07, timestamp_ms=12345)
        # Injeta lixo antes e depois para testar ressincronizacao de radio RF
        noisy = b"\x00\xFF\xDA\x00" + cmd + b"\x12\x34"
        parser = StreamParser()
        pkts = parser.feed(noisy)
        self.assertEqual(len(pkts), 1)
        self.assertEqual(pkts[0].msg_id, MsgId.CMD_CAL_ZERO)
        self.assertEqual(pkts[0].data["param"], 0x07)
        self.assertEqual(parser.crc_errors, 0)

    def test_full_synthetic_flight_decode_fft_and_csv_export(self) -> None:
        raw = generate_synthetic_flight_bin(duration_s=20.0, imu_hz=200, seed=7)
        tables, stats = decode_log_bytes(raw)
        self.assertGreater(stats["frames_ok"], 8000)
        self.assertEqual(stats["crc_errors"], 0)

        dfs = tables_to_dataframes(tables)
        for key in (
            "health",
            "imu_icm42688",
            "imu_bmi088",
            "baro_mag",
            "gnss",
            "vesc_can1",
            "rc_sbus",
            "airdata_can2",
            "surfaces_can2",
            "attitude",
        ):
            self.assertIn(key, dfs, f"Tabela esperada ausente: {key}")

        summary = compute_flight_summary(dfs)
        self.assertGreater(summary["max_alt_qfe_m"], 5.0)
        self.assertGreater(summary["max_power_w"], 200.0)
        self.assertGreater(summary["takeoff_dist_m"], 10.0)

        # FFT na BMI088 deve detectar o pico simulado de 42 Hz!
        freqs, amp, fs = compute_vibration_fft(dfs["imu_bmi088"], axis="az_mps2", t_start=10.0, t_end=19.0)
        self.assertAlmostEqual(fs, 200.0, delta=5.0)
        peak_freq = float(freqs[amp.argmax()])
        self.assertAlmostEqual(peak_freq, 42.0, delta=1.5)

        with tempfile.TemporaryDirectory() as tmp:
            files = export_dataframes_to_dir(dfs, tmp)
            self.assertGreaterEqual(len(files), 10)
            self.assertTrue((Path(tmp) / "imu_bmi088.csv").exists())

        zip_bytes = export_dataframes_to_zip_bytes(dfs, prefix="test_flight")
        self.assertGreater(len(zip_bytes), 1000)


if __name__ == "__main__":
    unittest.main()
