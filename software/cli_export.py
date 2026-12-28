#!/usr/bin/env python3
"""
CLI rapida para converter um log .bin do DAS V2.1 em CSVs padronizados (Julia/Python)
ou gerar um log de voo sintetico para testes.

Exemplos:
  python software/cli_export.py --simulate software/flight_logs/demo_flight.bin
  python software/cli_export.py software/flight_logs/demo_flight.bin -o software/exports/demo
"""

from __future__ import annotations

import argparse
from pathlib import Path
import sys

# Permite executar diretamente a partir da raiz do repositorio
sys.path.insert(0, str(Path(__file__).resolve().parent))

from das_core.analytics import compute_flight_summary, tables_to_dataframes
from das_core.exporter import export_dataframes_to_dir
from das_core.protocol import decode_log_file
from das_core.simulator import save_synthetic_flight


def main() -> int:
    ap = argparse.ArgumentParser(description="DAS V2.1 — Conversor .bin -> .csv (Julia / Python)")
    ap.add_argument("input_bin", nargs="?", help="Caminho para o arquivo .bin do MicroSD")
    ap.add_argument("-o", "--out", default="software/exports/flight_csv", help="Diretorio de saida dos CSVs")
    ap.add_argument("--simulate", metavar="BIN_PATH", help="Gera um voo sintetico AeroDesign em BIN_PATH")
    ap.add_argument("--duration", type=float, default=70.0, help="Duracao do voo sintetico em segundos")
    args = ap.parse_args()

    if args.simulate:
        p = save_synthetic_flight(args.simulate, duration_s=args.duration)
        print(f"Voo sintetico gerado: {p} ({p.stat().st_size:,} bytes)")
        if not args.input_bin:
            args.input_bin = str(p)

    if not args.input_bin:
        ap.error("Informe o caminho do arquivo .bin ou use --simulate <arquivo.bin>")

    tables, stats = decode_log_file(args.input_bin)
    dfs = tables_to_dataframes(tables)
    summary = compute_flight_summary(dfs)
    files = export_dataframes_to_dir(dfs, args.out)

    print(f"Decodificado: {stats['frames_ok']:,} pacotes OK | {stats['crc_errors']} erros CRC")
    print(f"Resumo: duracao={summary.get('duration_s', 0):.1f}s | "
          f"alt_max={summary.get('max_alt_qfe_m', 0):.1f}m | "
          f"TAS_max={summary.get('max_tas_mps', 0):.1f}m/s | "
          f"nz_max={summary.get('max_load_factor_g', 0):.2f}g | "
          f"P_max={summary.get('max_power_w', 0):.0f}W | "
          f"E={summary.get('energy_wh', 0):.2f}Wh")
    print(f"CSVs exportados ({len(files)}) em {Path(args.out).resolve()}:")
    for f in files:
        print(f"  - {f.name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
