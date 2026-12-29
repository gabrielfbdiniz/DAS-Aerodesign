# DAS V2.1 — Sistema de Aquisição de Dados de Voo (AeroDesign ITA)

Placa de aquisição de dados e telemetria embarcada desenvolvida para a equipe **AeroDesign ITA**. O projeto atende à classe Regular com margem de periféricos e memória para reutilização em aeronaves futuras e eventual retorno à classe Advanced.

## Status Atual (Revisão V2.1)

| Área | Estado | Observações |
| :--- | :--- | :--- |
| **Hardware (`hardware/`)** | Pronto para fabricação | KiCad 10, 6 folhas hierárquicas, PCB 4 camadas (`60 × 100 mm`, `JLC04161H-3313`, ENIG), 170 componentes, `ERC = 0` / `DRC = 0`. Ainda não fabricado nem energizado. |
| **Manufatura (`hardware/manufacturing/V2.1/`)** | Pacote gerado | Gerbers + Excellon ZIP para JLCPCB, BOM completa, BOM de importação Mouser (63 itens da placa + 3 itens opcionais de chicote) e POS. |
| **Bring-up (`docs/BRINGUP_AND_VALIDATION.md`)** | Pendente | Aguardando fabricação e montagem manual da primeira unidade. |
| **Firmware (`firmware/`)** | Esqueleto inicial (*scaffold*) | Board `das_v2_1` em Zephyr RTOS v4.1.0 + 8 módulos de shell USB-C para *bring-up*. Compila sem erros (`~165 KB` Flash / `~47 KB` RAM), mas ainda não foi gravado nem testado em bancada. |
| **Software (`software/`)** | Protótipo offline | Ferramenta local em Python para definir e testar o formato `.bin`, exportação `.csv` e visualização com dados sintéticos. Ainda não integrado ao firmware (`das_protocol.h` é apenas especificação de contrato, sem uso no firmware atual). |

## Vista 3D da PCB (V2.1)

| Face Superior (`F.Cu`) | Face Inferior (`B.Cu`) | Isométrica |
| :---: | :---: | :---: |
| ![DAS V2.1 Top](docs/images/das_v2_1_top.png) | ![DAS V2.1 Bottom](docs/images/das_v2_1_bottom.png) | ![DAS V2.1 Iso](docs/images/das_v2_1_iso.png) |

*Renders gerados a partir de `hardware/DAS_V2.kicad_pcb` via KiCad 10 CLI. Renders das revisões anteriores (`V1.0` e `V2.0`) estão em `docs/archive/`.*

## Visão Geral da Arquitetura

```mermaid
flowchart LR
    subgraph PWR["01 — Alimentação (2S–4S / USB-C)"]
        J101["J101 XT30\nLiPo 7,4–16,8 V"] --> PROT["Q101 AO3401A\nD102 9V1 + D103 SMBJ18A"]
        PROT --> BUCK["U101 TPS54302\n5,29 V → D101 SS34"]
        J201_P["J201 USB-C VBUS"] --> D104["D104 SS14"]
        BUCK --> R5V["+5V"]
        D104 --> R5V
        R5V --> LDO_D["U102 AP7361C-33E\n+3.3V Digital (1 A)"]
        R5V --> LDO_A["U103 AP2112K-3.3\n+3.3VA Sensores (600 mA)"]
        R5V --> F101["F101 PTC 750 mA\n+5V_EXT"]
        LDO_D --> F102["F102 PTC 250 mA\n+3V3_EXT"]
    end

    subgraph CORE["02 — MCU Core"]
        MCU["U201 STM32G474RET6\n170 MHz | 512K Flash | 128K RAM\nHSE 16 MHz (Y201)"]
        J201["J201 USB-C + U202 ESD"] <--> MCU
        J202["J202 SWD 5P"] <--> MCU
        UI["D201–D203 RGB\nBZ201 Buzzer | SW201/202"] <--> MCU
    end

    subgraph SENS["03 — Sensores (+3.3VA)"]
        IMU["SPI2: U301 ICM-42688-P\n+ U302 BMI088"] <--> MCU
        BM["I2C1: U303 MS5611 (0x77)\n+ U304 IST8310 (0x0C)"] <--> MCU
        EXT_S["J301 I2C2 | J302 I2C3\nJ303 SPI3 (+3V3_EXT)"] <--> MCU
    end

    subgraph GNSS["04 — GNSS RTK/PPK"]
        J401["J401 SMA 50 Ω\nBias-T + D401 ESD"] --> ZED["U401 u-blox ZED-F9P-02B\n(V_USB = GND)"]
        J402["J402 RTCM UART2"] <--> ZED
        ZED <-->|USART1 + PPS + NRST| MCU
    end

    subgraph COMM["05 — Storage, Dual CAN-FD & Comms"]
        SD["J501 MicroSD (SPI1 + DMA)"] <--> MCU
        CAN1["U501 TCAN332D → J502 CAN1 (VESC)"] <-->|FDCAN2| MCU
        CAN2["U502 TCAN332D → J503 CAN2 (Sensores)"] <-->|FDCAN3| MCU
        RC["J504 RC_IN (USART3 + U503 ESD)"] <--> MCU
        TEL["J505 TELEM_RF (USART2)\nJ506 UART_EXP (LPUART1)"] <--> MCU
    end
```

Principais blocos da V2.1:
- **Processamento:** `STM32G474RET6` (`LQFP-64`, `170 MHz`, `512 KB` Flash, `128 KB` SRAM, HSE `16 MHz` `Y201`).
- **Sensores internos (`+3.3VA`):** Dual IMU em `SPI2` (`ICM-42688-P` + `BMI088`), barômetro `MS5611-01BA` (`0x77`) e magnetômetro `IST8310` (`0x0C`) em `I2C1`.
- **GNSS:** `u-blox ZED-F9P-02B` (L1/L2 RTK/PPK), `V_USB` aterrado, linha RF `50 Ω` com Bias-T e entrada RTCM (`J402`).
- **Comunicação e armazenamento:** MicroSD (`SPI1`), Dual CAN-FD (`2× TCAN332D` para VESC e rede de nós sensores), `RC_IN` (`USART3`, lógica `3,3 V` estrita), `TELEM_RF` (`USART2`), `UART_EXP` (`LPUART1`) e expansões `I2C2`, `I2C3` e `SPI3`.
- **Alimentação:** entrada LiPo 2S–4S (`J101` XT30) com proteção de polaridade/transientes, Buck `TPS54302` (`5,29 V`), OR-ing com USB-C (`D101`/`D104`), LDOs separados (`+3.3V` digital e `+3.3VA` analógico) e PTCs nas saídas externas (`F101 750 mA` / `F102 250 mA`).

Detalhes completos de pinagem, conectores, barramentos e orçamento de corrente estão em [docs/INTERFACES_AND_PINOUT.md](docs/INTERFACES_AND_PINOUT.md). As justificativas e cálculos de projeto estão em [docs/DESIGN_DECISIONS.md](docs/DESIGN_DECISIONS.md).

## Histórico Resumido (`V1.0` → `V2.0` → `V2.1`)

| Revisão | Período | Estado | Resumo |
| :--- | :--- | :--- | :--- |
| **V1.0** | Jan–Fev/2025 | Descontinuada | 2 placas fabricadas (`Equipe-AeroDesign-ITA/DAS-KiCad`, `d0882f0`). Falharam em bancada (perda das USBs do STM32F103 e do ZED-F9P, P-MOSFET invertido, aquecimento nos `LD1117`, `46× 0402`). Ver [docs/V1_POSTMORTEM.md](docs/V1_POSTMORTEM.md). |
| **V2.0** | Nov/2026 | Arquivada | Rascunho não fabricado com `STM32G431`, `BNO055` + `PCA9548` e 1× CAN. Descartada por limite de memória, conflito `BOOT0/CAN` e ausência de PTC/OR-ing. |
| **V2.1** | Dez/2026 | Atual | Revisão atual em KiCad 10 (`STM32G474RET6`, Dual IMU SPI, Dual CAN-FD, `V_USB=GND`, `0603+`, `ERC=0`/`DRC=0`). Ver [docs/CHANGELOG.md](docs/CHANGELOG.md). |

## Estrutura do Repositório

```text
DAS V2/
├── README.md                              # Visão geral e índice do repositório
├── AGENTS.md                              # Restrições de hardware e comandos para agentes de IA
├── hardware/                              # Arquivos CAD (KiCad 10)
│   ├── DAS_V2.kicad_pro / .kicad_dru      # Projeto e regra customizada (J401 edge clearance)
│   ├── DAS_V2.kicad_sch                   # Folha raiz hierárquica
│   ├── 01_Power_Supply.kicad_sch          # Entrada XT30, Buck TPS54302, OR-ing, Dual LDO, PTCs
│   ├── 02_MCU_Core.kicad_sch              # STM32G474RET6, HSE 16 MHz, USB-C, SWD, UI
│   ├── 03_Sensors.kicad_sch               # Dual IMU SPI2, MS5611, IST8310, I2C2/3, SPI3
│   ├── 04_GNSS_RTK.kicad_sch              # ZED-F9P, RF 50 Ω + Bias-T, RTCM
│   ├── 05_Storage_Telemetry.kicad_sch     # MicroSD, Dual CAN-FD, RC_IN, TELEM_RF, UART_EXP
│   ├── DAS_V2.kicad_pcb                   # Layout 4 camadas (60 × 100 mm)
│   ├── DAS_V2.pretty/                     # Footprint customizado (LogoAero)
│   └── manufacturing/V2.1/                # Gerbers ZIP (JLCPCB), BOMs e POS
├── docs/                                  # Documentação de engenharia e PDFs/renders
├── firmware/                              # Scaffold Zephyr RTOS v4.1.0 (board das_v2_1 + 8 módulos)
└── software/                              # Protótipo offline em Python (.bin, .csv, simulador, UI)
```

## Índice da Documentação

| Documento | Escopo |
| :--- | :--- |
| [docs/INTERFACES_AND_PINOUT.md](docs/INTERFACES_AND_PINOUT.md) | Referência de pinagem: 64 pinos do MCU, pinout de todos os conectores, endereços I2C/SPI, jumpers CAN, cuidados de boot e orçamento de corrente |
| [docs/DESIGN_DECISIONS.md](docs/DESIGN_DECISIONS.md) | Decisões de arquitetura (ADRs) com cálculos elétricos, térmicos, de RF e DFM |
| [docs/V1_POSTMORTEM.md](docs/V1_POSTMORTEM.md) | Relatório de falhas da V1 (`DAS-KiCad`) e regras incorporadas na V2.1 |
| [docs/CHANGELOG.md](docs/CHANGELOG.md) | Histórico de revisões, convenção de versionamento e backlog da V2.2 |
| [docs/MANUFACTURING_AND_ONBOARDING.md](docs/MANUFACTURING_AND_ONBOARDING.md) | Parâmetros JLCPCB, sequência de montagem manual (*hot plate* + ferro), integração mecânica e checklist pré-Gerber |
| [hardware/manufacturing/V2.1/README.md](hardware/manufacturing/V2.1/README.md) | Instruções de pedido na JLCPCB e importação da BOM na Mouser |
| [docs/BRINGUP_AND_VALIDATION.md](docs/BRINGUP_AND_VALIDATION.md) | Procedimento de bancada passo a passo (sem energia, energização segura, testes por subsistema e Errata) |
| [docs/GUIA_OPERACAO_RTK_PPK.md](docs/GUIA_OPERACAO_RTK_PPK.md) | Arquitetura operacional GNSS RTK/PPK, ponte *u-center* e fluxo `RTKLIB` |
| [docs/PROTOCOL_AND_LOG_FORMAT.md](docs/PROTOCOL_AND_LOG_FORMAT.md) | Especificação do formato binário de log/telemetria e padrão de exportação `.csv` |
| [docs/pdf/DAS_V2.1_Schematic.pdf](docs/pdf/DAS_V2.1_Schematic.pdf) | Esquemático completo exportado em PDF |
| [docs/pdf/DAS_V2.1_PCB_Layers.pdf](docs/pdf/DAS_V2.1_PCB_Layers.pdf) | Camadas de cobre, serigrafia e montagem exportadas em PDF |
| [firmware/README.md](firmware/README.md) | Estrutura do scaffold Zephyr, gravação DFU USB-C e comandos do shell |
| [firmware/SETUP.md](firmware/SETUP.md) | Instalação do ambiente Zephyr no Windows, Linux e WSL2 |
| [software/README.md](software/README.md) | Instalação e uso do protótipo Python de pós-processamento e estação de solo |
