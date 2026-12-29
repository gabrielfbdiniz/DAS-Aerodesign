# Histórico de Revisões (Changelog) — DAS

Registro de evolução do hardware e software do **DAS (AeroDesign ITA)** desde a primeira geração (`Equipe-AeroDesign-ITA/DAS-KiCad`) até a revisão **V2.1**.

Documentos complementares: [V1_POSTMORTEM.md](V1_POSTMORTEM.md) (análise de falhas da V1), [DESIGN_DECISIONS.md](DESIGN_DECISIONS.md) (justificativas técnicas da V2.1) e [BRINGUP_AND_VALIDATION.md](BRINGUP_AND_VALIDATION.md#errata-da-revisão-v21) (errata de bancada).

---

## Convenção de Revisões

- **`V<MAJOR>.0`:** mudança estrutural de arquitetura (MCU, topologia de alimentação, sensores principais ou formato mecânico).
- **`V<MAJOR>.<MINOR>`:** qualquer alteração elétrica, de pinagem, de cobre ou mecânica que exija nova fabricação de PCB. Atualizar *Title Block* dos esquemáticos e da PCB, serigrafia, `hardware/manufacturing/VX.Y/`, `INTERFACES_AND_PINOUT.md` e tag Git (`hw-vX.Y`).
- **`fw-v<X>.<Y>.<Z>`:** versões do firmware embarcado (`firmware/`).
- Alterações restritas a documentação ou scripts não alteram a revisão de hardware.

### Compatibilidade Hardware ↔ Firmware

| Hardware | Estado Físico | Firmware | Pacote de Fabricação |
| :---: | :--- | :--- | :--- |
| **`V1.0`** | Fabricada (2 unid.) — descontinuada após falhas em bancada | Sem firmware ativo | `Equipe-AeroDesign-ITA/DAS-KiCad` (`d0882f0`) |
| **`V2.0`** | Não fabricada — arquivada | Nenhum | Arquivada (`docs/archive/images_v2_0/`) |
| **`V2.1`** | Atual — revisada (`ERC = 0`, `DRC = 0`), aguardando fabricação | Scaffold Zephyr (`boards/ita/das_v2_1/`), não testado em bancada | [hardware/manufacturing/V2.1/](../hardware/manufacturing/V2.1/README.md) |

---

## Revisões

### `[V2.1]` — Revisão de Produção Inicial (Dez/2026)

**Repositório:** `gabrielfbdiniz/DAS-Aerodesign` · **CAD:** KiCad `10.0.1` · **Verificação:** `ERC = 0`, `DRC = 0`, `0` desconectados

#### Arquitetura e Layout (`0051813`)
- **MCU:** migração de `STM32G431CBT6` (`LQFP-48`) para `STM32G474RET6` (`LQFP-64`, `170 MHz`, `512 KB` Flash, `128 KB` SRAM, `3× FDCAN`), liberando `PB8` exclusivamente para `BOOT0` e adicionando cristal HSE `16 MHz 12 pF` (`Y201`).
- **Alimentação:** entrada `J101` XT30 horizontal com `Q101` (`AO3401A`, símbolo `Transistor_FET:AO3401A`), Zener `D102` (`9,1 V`), TVS `D103` (`SMBJ18A`), Buck `U101` (`TPS54302`, `5,29 V`), OR-ing `D101`/`D104`, LDOs independentes (`U102 AP7361C-33E` `+3.3V` e `U103 AP2112K-3.3` `+3.3VA`) e PTCs `F101` (`750 mA`) e `F102` (`250 mA`).
- **Sensores:** Dual IMU em `SPI2` (`U301 ICM-42688-P` + `U302 BMI088`), `U303 MS5611-01BA` (`0x77`) e `U304 IST8310` (`0x0C`) em `I2C1`, todos em `+3.3VA`.
- **GNSS:** `U401 ZED-F9P-02B` com `V_USB` aterrado, `USART1` + `GPS_PPS` (`PA0`) + `GPS_NRST` (`PB2`), `D402` (`RTK_STAT`) em lógica ativo-baixo, microstrip RF `50 Ω` (`0,18 mm`) com antipad `In1.Cu`, Bias-T (`R401`/`L401`), DC-block (`C406`) e ESD (`D401`).
- **Comunicação e PCB:** Dual CAN-FD (`U501`/`U502 TCAN332D`, `J502` VESC e `J503` expansão) com terminação split selecionável (`JP501–JP504`), `RC_IN` (`J504`), `TELEM_RF` (`J505`), `UART_EXP` (`J506`), expansões `I2C2`/`I2C3`/`SPI3`, buzzer `BZ201`, RGB `D203` pós-ORing; 4 camadas `JLC04161H-3313` (`SIG/GND/GND/SIG+PWR`), ENIG, `60 × 100 mm`, `489` vias (`336` `GND`), 9× JST-PH horizontais no `B.Cu` e passivos `0603+` `HandSolder`.

#### Correções Pré-Fabricação (`64e3ff5`)
- **Proteção `RC_IN` (`PB10`/`PB11` `TT_a`, máx. `3,6 V`):** pino 5 (`VBUS`) de `U503` (`USBLC6-2SC6`) e `C507` movidos de `+5V_EXT` para `+3.3V` (`C506 10 µF` mantido em `+5V_EXT` junto a `J504` pino 1); `R509`/`R510` aumentados de `100 Ω` para `1 kΩ`.
- **Nível lógico do RGB (`D205`):** troca de `1N5819W` (queda insuficiente na bateria) por `1N4148W` (`Vf ≈ 0,65 V` → `VDD ≈ 4,30 V`, $V_{IH} \approx 3{,}01\text{ V} < 3{,}3\text{ V}$).
- **Confiabilidade *hot-plug* LiPo 4S (`C102`):** troca de tântalo $\text{MnO}_2$ (`T491D476K035AT`) por polímero condutivo `KO-CAP` (`KEMET T521D476M035ATE070`, `47 µF / 35 V`, Case D `7343-31`).
- **Reexportação:** pacote em `hardware/manufacturing/V2.1/` e PDFs/renders regenerados com `ERC = 0` e `DRC = 0`, incluindo *Title Block* (`V2.1`) preenchido tanto nos esquemáticos quanto em `DAS_V2.kicad_pcb`.

#### Firmware e Software (`d74149f`, `5db7a22`, `43cfead`, `e3cfd00`)
- **Firmware:** scaffold modular em Zephyr RTOS v4.1.0 (`boards/ita/das_v2_1/` com `UCPD_DBDIS` em `board.c` + 8 módulos de shell USB-C para *bring-up*), compilação validada (`0` erros). Ainda não testado em hardware.
- **Software:** protótipo offline em Python (`software/`) com especificação do protocolo binário, simulador sintético, FFT de vibração, exportação `.csv` e testes unitários. Ainda não integrado ao firmware.

---

### `[V2.0]` — Rascunho Intermediário (Nov/2026 — Não Fabricada)

**Commits:** `fc6526b` → `95dac04` · **Renders:** `docs/archive/images_v2_0/`

- Reorganização em 6 folhas hierárquicas, introdução de `STM32G431CBT6`, Buck `TPS563200`, USB-C, `MS5611`, 1× CAN (`SN65HVD230`) e passivos `0603`.
- Descartada antes da fabricação devido a: limite de RAM/Flash (`32 KB`/`128 KB`) e 1× FDCAN, conflito entre `FDCAN1_RX` e `PB8-BOOT0`, `V_USB` do `ZED-F9P` via divisor resistivo (risco de *back-powering*), ausência de OR-ing USB/PTCs, dependência de `BNO055` + `PCA9548APW` e conectores JST-PH verticais no `F.Cu`.

---

### `[V1.0]` — Primeira Geração Física (Jan–Fev/2025 — Descontinuada)

**Repositório:** `Equipe-AeroDesign-ITA/DAS-KiCad` (`2f49c95` → `d0882f0`, KiCad `8.0.7`) · **Renders:** `docs/archive/images_v1/`

- 2 placas montadas manualmente (`86,05 × 51,05 mm`, `STM32F103VET6`, `BNO055` + `BMP581`, `ZED-F9P`, `LD1117S50/33`, `TPS2116DRL`).
- Nenhuma chegou a voar. Detalhamento técnico completo das falhas e causas raiz em [V1_POSTMORTEM.md](V1_POSTMORTEM.md).

---

## Backlog Candidato para `V2.2`

Avaliar somente após montagem e *bring-up* da V2.1:
- Avaliar substituição das 4 orelhas M3 por contorno retangular limpo mantendo o padrão de furação `50 × 90 mm`.
- Avaliar inclusão de divisor `VBAT_SENSE` no pino livre `PB9` (pino 62), caso a equipe adote bateria dedicada de aviônica sem telemetria via VESC.
- Incorporar correções registradas na tabela de Errata em [BRINGUP_AND_VALIDATION.md](BRINGUP_AND_VALIDATION.md#errata-da-revisão-v21).
