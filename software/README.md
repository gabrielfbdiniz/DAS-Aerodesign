# Software de Pós-Processamento e Estação de Solo — DAS V2.1

**Status:** Protótipo inicial offline em Python, desenvolvido para definir e testar o formato binário de log (`.bin`), a exportação `.csv` e os gráficos de pós-processamento usando dados sintéticos (`das_core/simulator.py`). **Ainda não está integrado ao firmware nem testado contra hardware real** (`firmware/app/src/das_protocol.h` é apenas especificação de contrato).

Especificação do formato binário e das colunas CSV: [docs/PROTOCOL_AND_LOG_FORMAT.md](../docs/PROTOCOL_AND_LOG_FORMAT.md).

---

## 1. Instalação

Requer Python 3.10+ (sem dependência de KiCad ou Zephyr). A partir da raiz do repositório:

**Windows (PowerShell):**
```powershell
py -3.12 -m venv software\.venv
.\software\.venv\Scripts\Activate.ps1
pip install -r software\requirements.txt
```

**Linux / macOS:**
```bash
python3 -m venv software/.venv
source software/.venv/bin/activate
pip install -r software/requirements.txt
```

Após instalar as dependências, todas as ferramentas funcionam sem acesso à internet.

---

## 2. Uso

### Testes unitários (protocolo, CRC-16, FFT e exportação CSV)
```powershell
.\software\.venv\Scripts\python.exe -m unittest discover -s software/tests -v
```

### Conversão `.bin` → `.csv` via CLI
```powershell
# Gerar um log sintético e exportar os .csv correspondentes
python software\cli_export.py --simulate software\flight_logs\demo.bin -o software\exports\demo

# Converter um arquivo .bin existente
python software\cli_export.py E:\FLIGHT_001.bin -o software\exports\voo_01
```

### Interface local (Streamlit)
```powershell
.\software\.venv\Scripts\Activate.ps1
streamlit run software\app.py
```
Abre em `http://localhost:8501` com três abas: visualização de telemetria/comandos, pós-processamento com exportação `.csv`/`.zip` (usando o log sintético embutido ou upload de `.bin`) e atalhos seriais para o shell USB-C (`das> `).

---

## 3. Estrutura do Diretório

```text
software/
├── README.md
├── requirements.txt                   # streamlit, plotly, numpy, pandas, pyserial
├── app.py                             # Interface Streamlit local
├── cli_export.py                      # Conversor .bin -> .csv via terminal
├── das_core/
│   ├── protocol.py                    # Encoder/decoder binário + CRC-16 (espelho de das_protocol.h)
│   ├── simulator.py                   # Gerador de log sintético (70 s, IMU 200 Hz, modo 42 Hz)
│   ├── analytics.py                   # Resumo de voo e FFT de vibração
│   ├── exporter.py                    # Exportação .csv / .zip em unidades SI
│   └── telemetry_link.py              # Acesso serial via pyserial (rádio / USB-C)
└── tests/
    └── test_protocol_and_pipeline.py  # Testes unitários do pipeline offline
```
