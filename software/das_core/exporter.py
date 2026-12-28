"""
Exportacao padronizada de arquivos .csv para Julia / Python / Matplotlib.

Gera um diretorio ou arquivo .zip contendo um .csv por subsistema com colunas
limpas em unidades SI (facil de carregar com CSV.read em Julia ou pandas.read_csv).
"""

from __future__ import annotations

import io
import zipfile
from pathlib import Path
import pandas as pd


def export_dataframes_to_dir(dfs: dict[str, pd.DataFrame], out_dir: str | Path) -> list[Path]:
    """Salva cada subsistema em <out_dir>/<subsistema>.csv."""
    target = Path(out_dir)
    target.mkdir(parents=True, exist_ok=True)
    written: list[Path] = []

    for name, df in dfs.items():
        if df.empty:
            continue
        p = target / f"{name}.csv"
        df.to_csv(p, index=False, float_format="%.6f")
        written.append(p)
    return written


def export_dataframes_to_zip_bytes(dfs: dict[str, pd.DataFrame], prefix: str = "das_flight") -> bytes:
    """Empacota todos os CSVs em um .zip em memoria (ideal para botao de download na UI)."""
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for name, df in dfs.items():
            if df.empty:
                continue
            csv_bytes = df.to_csv(index=False, float_format="%.6f").encode("utf-8")
            zf.writestr(f"{prefix}/{name}.csv", csv_bytes)
    return buf.getvalue()
