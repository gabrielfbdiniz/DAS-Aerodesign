# DAS V2.1 — Sistema de Aquisição de Dados de Voo (AeroDesign ITA)

Placa de aviônica embarcada e aquisição de dados de voo desenvolvida para a equipe **AeroDesign ITA** (foco principal na classe Regular, projetada como plataforma reutilizável para futuras aeronaves e eventual retorno à classe Advanced).

---

## Status do Projeto (Revisão V2.1)

| Etapa | Status Real | Detalhes |
| :--- | :---: | :--- |
| **Esquemático (`KiCad 10`)** | 🟢 Concluído | 6 folhas hierárquicas, 170 componentes elétricos com MPNs atribuídos |
| **Layout PCB 4 Camadas** | 🟢 Concluído | `60 × 100 mm`, stackup `JLC04161H-3313` ENIG, paridade 100% com esquemático |
| **Fabricação & Montagem** | 🟡 Pendente | Pré-envio de Gerbers; montagem prevista manualmente (chapa aquecedora + ferro) |
| **Bring-up em Bancada** | ⬜ Pendente | Roteiro pronto em [docs/BRINGUP_AND_VALIDATION.md](docs/BRINGUP_AND_VALIDATION.md) |
| **Firmware Embarcado** | 🟢 Build Validado (`Zephyr 4.1`) | Compilando com `0` erros (`31,4%` Flash / `35,7%` RAM), 8 módulos de *bring-up* via Shell USB-C — testes em hardware pendentes ([firmware/README.md](firmware/README.md)) |
| **Software de Solo & Pós-Proc.** | 🟢 Base Funcional (Offline) | Protocolo binário v1 (`CRC-16`), simulador de voo, app local 100% offline (Pista/Pós-proc/Bancada) e exportação `.csv` para Julia/Python ([software/README.md](software/README.md)) |

---

## Visualização 3D (Revisão V2.1)

| Vista Superior (`F.Cu`) | Vista Inferior (`B.Cu`) | Vista Isométrica |
| :---: | :---: | :---: |
| ![DAS V2.1 Top](docs/images/das_v2_1_top.png) | ![DAS V2.1 Bottom](docs/images/das_v2_1_bottom.png) | ![DAS V2.1 Iso](docs/images/das_v2_1_iso.png) |

*(Renders gerados diretamente a partir de `hardware/DAS_V2.kicad_pcb` via KiCad 10 CLI. Renders históricos das gerações anteriores estão arquivados em `docs/archive/images_v1/` e `docs/archive/images_v2_0/`.)*

---

## Evolução do Projeto (`V1.0` → `V2.0` → `V2.1`)

A revisão **DAS V2.1** é resultado direto da auditoria forense da primeira geração física ([`Equipe-AeroDesign-ITA/DAS-KiCad`](https://github.com/Equipe-AeroDesign-ITA/DAS-KiCad), Fev/2025), cujas 2 placas montadas falharam em bancada antes de voar:

| `DAS V1.0` *(Fev/2025 — Fabricada)* | `DAS V2.0` *(Nov/2026 — Rascunho)* | `DAS V2.1` *(Dez/2026 — Atual)* |
| :---: | :---: | :---: |
| ![DAS V1.0 Top](docs/archive/images_v1/das_v1_top.png) | ![DAS V2.0 Top](docs/archive/images_v2_0/das_v2_top.png) | ![DAS V2.1 Top](docs/images/das_v2_1_top.png) |

*(A foto real da placa V1 montada será exibida junto aos renders em `docs/archive/images_v1/das_v1_montada.jpg` — ver [docs/V1_POSTMORTEM.md](docs/V1_POSTMORTEM.md#11-visualização-da-pcb-v1-renders-3d--foto-real-montada).)*

| Geração | Período / Repo | Principais Características | Desfecho e Lições Incorporadas |
| :---: | :--- | :--- | :--- |
| **`V1.0`** | Jan–Fev/2025<br>`DAS-KiCad` (`d0882f0`) | 4L (`86,05 × 51,05 mm`), `STM32F103VET6`, `BNO055` + `BMP581`, `ZED-F9P`, `LD1117S50/33`, `46× 0402` | 🔴 **Falhou em bancada:** sem HSE/pull-up USB, `ZED-F9P V_USB` em `+5 V`, `Q1 FDN340P` com pinagem invertida, `LD1117` superaquecendo, ERC `450` / DRC `184` → [Post-Mortem completo](docs/V1_POSTMORTEM.md) |
| **`V2.0`** | Nov/2026<br>`DAS-Aerodesign` (`95dac04`) | 4L (`50 × 90 mm`), `STM32G431`, `TPS563200`, `BNO055` + `MS5611` + `PCA9548`, 1× CAN, JST-PH verticais | ⚪ **Arquivada antes da fabricação:** gargalo de memória/1× CAN, conflito `BOOT0/CAN`, divisor em `V_USB`, sem PTC/OR-ing USB |
| **`V2.1`** | Dez/2026<br>`DAS-Aerodesign` *(Atual)* | 4L `GND/GND` ENIG (`60 × 100 mm`), **`STM32G474RET6`**, **Buck `TPS54302` + OR-ing + Dual LDO + PTCs**, **Dual IMU SPI**, **`ZED-F9P` `V_USB=GND`**, **Dual CAN-FD**, **`RC_IN`**, **`0603+`** | 🟡 **Pronta para fabricação (`ERC = 0`, `DRC = 0`):** pacote de pedido fechado + base Zephyr RTOS pronta para *bring-up* → [Histórico completo](docs/CHANGELOG.md) |

---

## Arquitetura do Sistema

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
        J201["J201 USB-C\n+ U202 ESD"] <--> MCU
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
        CAN2["U502 TCAN332D → J503 CAN2 (Nós Sensores)"] <-->|FDCAN3| MCU
        RC["J504 RC_IN (USART3 + U503 ESD)"] <--> MCU
        TEL["J505 TELEM_RF (USART2)\nJ506 UART_EXP (LPUART1)"] <--> MCU
    end
```

---

## Especificações Técnicas (Verificadas no KiCad 10)

| Subsistema | Componentes Principais | Especificação Real (V2.1) |
| :--- | :--- | :--- |
| **PCB & Mecânica** | 4 Camadas `JLCPCB JLC04161H-3313` | `60,0 × 100,0 mm` (corpo `60 × 90 mm` + 4 orelhas M3, entre-furos `50 × 90 mm`), stackup `F.Cu / GND / GND / B.Cu`, prepreg `3313` (`0,0994 mm`), acabamento **ENIG**, 170 componentes elétricos, 489 vias (`336` de `GND`) |
| **Microcontrolador** | `U201` **STM32G474RET6** (LQFP-64) | ARM Cortex-M4F @ `170 MHz`, `512 KB` Flash, `128 KB` SRAM (`96 KB` DMA + `32 KB` CCM), FPU + CORDIC + FMAC, cristal HSE `16 MHz 12 pF` (`Y201`, `X322516MLB4SI`) |
| **Dual IMU (`SPI2`)** | `U301` **ICM-42688-P** + `U302` **BMI088** | Redundância inercial 6-DOF em `SPI2` dedicado (`+3.3VA`); `BMI088` voltada a alta vibração / aeroelasticidade |
| **Barômetro & Mag (`I2C1`)** | `U303` **MS5611-01BA** (`0x77`) + `U304` **IST8310** (`0x0C`) | Alimentados em `+3.3VA`, posicionados na borda direita longe da fonte e do buzzer |
| **GNSS RTK / PPK** | `U401` **u-blox ZED-F9P-02B** | Multibanda L1/L2, `USART1` (`PA9/PA10`), `GPS_PPS` (`PA0`), `GPS_NRST` (`PB2`), `V_USB` aterrado; linha RF `50 Ω` (`0,18 mm`, antipad `In1.Cu`), Bias-T (`R401 10 Ω` + `L401 47 nH`), DC-block `C406` (`47 pF`), ESD `D401` (`PESD5V0X1BA`), SMA `J401`, porta RTCM `J402` |
| **Dual CAN-FD** | `U501`/`U502` **TCAN332D** + `D501`/`D502` **NUP2105L** | `CAN1` (`FDCAN2` → `J502`, VESC, pino 1 `NC`) e `CAN2` (`FDCAN3` → `J503`, rede distribuída de Pitots/deflexão/estrutural, `+5V_EXT`); terminação split `120 Ω` via `JP501–JP504` |
| **Armazenamento** | `J501` **Hirose DM3AT-SF-PEJM5** (`B.Cu`) | MicroSD em `SPI1` (`PA4–PA7`) + DMA + Card Detect (`PC5`) |
| **Rádio RC & Telemetria** | `J504` (`RC_IN`), `J505` (`TELEM_RF`), `J506` (`UART_EXP`) | `USART3` (`SBUS` invertido via `RXINV` / `CRSF` / `CPPM`, ESD `U503` em `+3.3V` + série `1 kΩ`, lógica `3,3 V` estrita em `PB10/PB11`), `USART2` (XBee/SiK/LoRa) e `LPUART1` (série `100 Ω`, `5 V`-tolerantes) |
| **Expansão Externa** | `J301` (`I2C2`), `J302` (`I2C3`), `J303` (`SPI3`) | Conectores JST-PH 2.0 mm SMD horizontais no `B.Cu`, alimentados por `+3V3_EXT` (`F102 250 mA`) |
| **Alimentação & Proteção** | `U101` **TPS54302**, `U102` **AP7361C-33E**, `U103` **AP2112K-3.3** | LiPo 2S–4S (`7,4–16,8 V`) via `J101` XT30 horizontal, P-MOSFET `Q101` (`AO3401A`) + Zener `D102` (`9,1 V`) + TVS `D103` (`SMBJ18A`), Buck `5,29 V` pré-ORing (`D101 SS34` / `D104 SS14` USB-C), PTCs `F101 750 mA` / `F102 250 mA` |
| **Interface & UI** | `J201` **USB-C**, `J202` **SWD**, `BZ201`, `D203` | USB-C 16P (`GCT USB4105` + `U202 USBLC6-2SC6`), buzzer `SMT-0825` em `+3.3V` (`Q201`), RGB `SK6812MINI` (via `D205 1N4148W`), LEDs `D201/D202/D402/D403`, botões `SW201/SW202` |

> **Pinagem completa de todos os conectores, tabela de 64 pinos do MCU e orçamento de corrente:** consulte a fonte única em **[docs/INTERFACES_AND_PINOUT.md](docs/INTERFACES_AND_PINOUT.md)**.

---

## Estrutura do Repositório

```text
DAS V2/
├── README.md                              # Visão geral, status e índice do projeto
├── hardware/                              # Fonte única de verdade CAD (KiCad 10)
│   ├── DAS_V2.kicad_pro / .kicad_dru      # Projeto e regras customizadas (SMA edge clearance)
│   ├── DAS_V2.kicad_sch                   # Folha raiz hierárquica
│   ├── 01_Power_Supply.kicad_sch          # Entrada XT30, Buck TPS54302, OR-ing, Dual LDO, PTCs
│   ├── 02_MCU_Core.kicad_sch              # STM32G474RET6, HSE 16 MHz, USB-C, SWD, UI
│   ├── 03_Sensors.kicad_sch               # Dual IMU SPI2, MS5611, IST8310, I2C2/3, SPI3
│   ├── 04_GNSS_RTK.kicad_sch              # u-blox ZED-F9P, RF 50 Ω + Bias-T, RTCM
│   ├── 05_Storage_Telemetry.kicad_sch     # MicroSD, Dual CAN-FD, RC_IN, TELEM_RF, UART_EXP
│   ├── DAS_V2.kicad_pcb                   # PCB 4 camadas (60 × 100 mm)
│   ├── DAS_V2.pretty/                     # Footprints customizados (LogoAero)
│   └── manufacturing/V2.1/                # Pacote de pedido: Gerbers ZIP (JLCPCB), BOM e POS
├── docs/                                  # Documentação de engenharia
│   ├── CHANGELOG.md                       # Controle formal de versionamento e linha do tempo (V1 → V2.1)
│   ├── INTERFACES_AND_PINOUT.md           # Referência única: MCU pin-mux, conectores, I2C/SPI, corrente
│   ├── DESIGN_DECISIONS.md                # ADRs (decisões de arquitetura e trade-offs)
│   ├── V1_POSTMORTEM.md                   # Auditoria forense do repositório V1 e evolução V1 → V2.1
│   ├── BRINGUP_AND_VALIDATION.md          # Roteiro de bancada (multímetro + testes modulares) e Errata
│   ├── MANUFACTURING_AND_ONBOARDING.md    # Stackup JLCPCB, soldagem manual (hot plate) e guia KiCad 10
│   ├── GUIA_OPERACAO_RTK_PPK.md           # Operação GNSS RTK / PPK e ponte u-center
│   ├── PROTOCOL_AND_LOG_FORMAT.md         # Contrato único binário (MicroSD .bin + telemetria RF + CSV)
│   ├── pdf/                               # PDFs exportados do KiCad 10 (esquemático e camadas PCB)
│   ├── images/                            # Renders 3D e fotos da revisão atual (V2.1)
│   └── archive/                           # Histórico visual: images_v1/ (renders + foto V1) e images_v2_0/
├── firmware/                              # Firmware modular em Zephyr RTOS
│   ├── README.md                          # Arquitetura, gravação DFU USB-C e manual de comandos Shell
│   ├── SETUP.md                           # Guia completo de instalação (Windows/Linux/WSL2 + troubleshooting)
│   ├── tools/                             # Scripts PowerShell de setup e build rápido no Windows
│   ├── west.yml                           # Manifesto Zephyr v4.1.0 (cmsis, hal_stm32, fatfs)
│   ├── boards/ita/das_v2_1/               # Custom board (DTS, pinctrl, board.c com UCPD_DBDIS)
│   └── app/src/                           # das_protocol.h + 8 módulos C independentes (dfu, ui, imu, baro/mag, gnss, sd, can, rc)
└── software/                              # Estação de Solo & Pós-Processamento (Python, 100% offline)
    ├── README.md                          # Instalação e uso na pista / pós-voo
    ├── app.py                             # Interface web local (Pista/Telemetria, Pós-Proc CSV, Bancada USB-C)
    ├── cli_export.py                      # Conversor rápido .bin -> .csv via terminal (Julia/Python)
    └── das_core/                          # Protocolo binário, simulador, FFT, exportação CSV e pyserial
```

---

## Índice da Documentação

| Documento | Público Principal | Conteúdo |
| :--- | :--- | :--- |
| **[docs/CHANGELOG.md](docs/CHANGELOG.md)** | Gestão / Continuidade | Controle formal de versionamento, matriz Hardware ↔ Firmware e linha do tempo completa (`V1.0` → `V2.0` → `V2.1`) |
| **[docs/INTERFACES_AND_PINOUT.md](docs/INTERFACES_AND_PINOUT.md)** | Firmware, Chicotes, Hardware | Fonte única de verdade: 64 pinos do MCU, pinagem completa de todos os conectores, endereços I2C/SPI, jumpers CAN e orçamento de corrente |
| **[docs/DESIGN_DECISIONS.md](docs/DESIGN_DECISIONS.md)** | Revisão Técnica, Novos Membros | Registro de decisões (ADRs): MCU, alimentação/OR-ing/PTC, Dual IMU, GNSS/RF, Dual CAN/RC, JST-PH no `B.Cu` e stackup 4L |
| **[docs/V1_POSTMORTEM.md](docs/V1_POSTMORTEM.md)** | Continuidade da Equipe | Auditoria forense do repositório `DAS-KiCad` (sem HSE/pull-up USB, `V_USB` em `5 V`, `Q1` com pinagem invertida, `LD1117`, `46× 0402`, ERC/DRC) e lições aplicadas na V2.1 |
| **[docs/BRINGUP_AND_VALIDATION.md](docs/BRINGUP_AND_VALIDATION.md)** | Bancada / Laboratório | Procedimento seguro passo a passo (Nível 1: multímetro + USB-C + ST-Link; Nível 2: Lab ITA), matriz de testes modulares e tabela de Errata |
| **[docs/MANUFACTURING_AND_ONBOARDING.md](docs/MANUFACTURING_AND_ONBOARDING.md)** | Fabricação, Montagem, Calouros | Parâmetros JLCPCB, guia de montagem manual (*hot plate* + ferro), integração mecânica na aeronave e checklist pré-Gerber no KiCad 10 |
| **[hardware/manufacturing/V2.1/README.md](hardware/manufacturing/V2.1/README.md)** | Pedido / Compras | Pacote pronto de fabricação: ZIP Gerber JLCPCB, BOM pronta para Mouser (`64` itens + chicotes) e POS |
| **[docs/GUIA_OPERACAO_RTK_PPK.md](docs/GUIA_OPERACAO_RTK_PPK.md)** | Operação de Voo / Solo | Arquitetura diferencial RTK/PPK, ponte *u-center* via `J201` e processamento `RTKLIB` |
| **[docs/pdf/DAS_V2.1_Schematic.pdf](docs/pdf/DAS_V2.1_Schematic.pdf)** | Revisão Rápida (sem KiCad) | Esquemático completo (6 folhas hierárquicas com links clicáveis) |
| **[docs/pdf/DAS_V2.1_PCB_Layers.pdf](docs/pdf/DAS_V2.1_PCB_Layers.pdf)** | Revisão de Layout / Bancada | Camadas da PCB (`F.Cu`, `In1.Cu`, `In2.Cu`, `B.Cu`, `SilkS` e `Fab`) em PDF multipágina |
| **[docs/PROTOCOL_AND_LOG_FORMAT.md](docs/PROTOCOL_AND_LOG_FORMAT.md)** | Firmware & Software | Contrato único byte a byte: pacotes binários do MicroSD (`.bin`), telemetria RF, comandos remotos e padrão `.csv` |
| **[firmware/README.md](firmware/README.md)** | Firmware | Arquitetura em 2 camadas, gravação via USB-C DFU, manual de comandos do Shell e glossário Zephyr |
| **[firmware/SETUP.md](firmware/SETUP.md)** | Novos Membros (Firmware) | Instalação passo a passo do Zephyr no Windows/Linux/WSL2, scripts automáticos e tabela de erros comuns |
| **[software/README.md](software/README.md)** | Pista, Aero, Estruturas | Estação de Solo 100% offline, calibração remota sem abrir o avião, FFT de vibração e exportação `.csv` para Julia/Python |
