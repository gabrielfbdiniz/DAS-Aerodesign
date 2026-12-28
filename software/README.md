# Software de Solo e Pós-Processamento — DAS V2.1 (AeroDesign ITA)

Suite em Python **100% offline** (não requer internet na pista) para:
1. **Pista & Telemetria ao Vivo:** acompanhar saúde da placa, desempenho de voo (para discutir com o piloto) e enviar comandos remotos (`Zerar Pista`, `Iniciar/Fechar Log`, `Marcar Evento`) **sem precisar abrir o compartimento de carga**;
2. **Pós-Processamento:** ler logs binários `.bin` do MicroSD (`J501`), visualizar gráficos por área do AeroDesign (incluindo FFT de vibração da `BMI088`) e exportar **`.csv` padronizados para Julia / Python / Matplotlib**;
3. **Bancada & Bring-up:** assistente gráfico de 1 clique para o console USB-C (`das> `) do firmware Zephyr.

> **NÃO precisa instalar KiCad nem Zephyr!** Basta ter Python 3.10+.  
> **Especificação do protocolo binário:** [docs/PROTOCOL_AND_LOG_FORMAT.md](../docs/PROTOCOL_AND_LOG_FORMAT.md).

---

## 1. Instalação Rápida (Uma Única Vez, com Internet)

A partir da raiz do repositório (`DAS V2/`):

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

*(Após instalar as dependências, o aplicativo roda **100% sem internet** na pista!)*

---

## 2. Como Usar

### A) Abrir a Interface Completa (Localhost Offline)
```powershell
.\software\.venv\Scripts\Activate.ps1
streamlit run software\app.py
```
O navegador abrirá automaticamente em `http://localhost:8501`.
- Mesmo **sem a placa física**, você já pode testar toda a interface usando o **Voo Sintético AeroDesign (70 s)** embutido nas Abas 1 e 2!

### B) Converter `.bin` → `.csv` pela Linha de Comando (Para Julia / Python)
```powershell
# Gerar um voo sintético e já exportar todos os .csv:
python software\cli_export.py --simulate software\flight_logs\demo.bin -o software\exports\demo

# Converter um arquivo real do MicroSD:
python software\cli_export.py E:\FLIGHT_001.bin -o software\exports\voo_01
```

---

## 3. Estrutura do Diretório

```text
software/
├── README.md                          # Este guia
├── requirements.txt                   # streamlit, plotly, numpy, pandas, pyserial
├── app.py                             # Interface local 100% offline (3 abas)
├── cli_export.py                      # Conversor rápido .bin -> .csv via terminal
├── das_core/
│   ├── protocol.py                    # Encoder/Decoder binário + CRC-16 (espelho de das_protocol.h)
│   ├── simulator.py                   # Gerador de voo sintético AeroDesign (70 s, 200 Hz IMU, 42 Hz FFT)
│   ├── analytics.py                   # KPIs (decolagem, Wh/mAh, nz) e FFT de vibração
│   ├── exporter.py                    # Exportação .csv / .zip padronizada em SI
│   └── telemetry_link.py              # Comunicação serial pyserial (XBee/SiK e USB-C Shell)
└── tests/
    └── test_protocol_and_pipeline.py  # Testes automatizados do protocolo, CRC, FFT e CSV
```
