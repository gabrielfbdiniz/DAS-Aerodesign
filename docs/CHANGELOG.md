# Histórico de Versões e Controle de Revisões (Changelog) — DAS

Este documento mantém o **controle formal de versionamento** do Sistema de Aquisição de Dados de Voo (**DAS — AeroDesign ITA**), rastreando todas as gerações de hardware desde a **V1** (`Equipe-AeroDesign-ITA/DAS-KiCad`) até a revisão atual **V2.1**, bem como os marcos de manufatura, documentação e firmware.

> **Análise detalhada das falhas da V1:** consulte [V1_POSTMORTEM.md](V1_POSTMORTEM.md).  
> **Justificativas de arquitetura da V2.1:** consulte [DESIGN_DECISIONS.md](DESIGN_DECISIONS.md).  
> **Errata em bancada da V2.1:** consulte [BRINGUP_AND_VALIDATION.md](BRINGUP_AND_VALIDATION.md#errata-da-revisão-v21).

---

## Política de Versionamento do Projeto

Para evitar a perda de rastreabilidade ocorrida na V1 (onde o campo de revisão ficou como `rev?` e alterações elétricas não tinham tags formais), o projeto adota as seguintes regras:

| Formato | Escopo | Quando Incrementar | Onde Atualizar Obrigatoriamente |
| :--- | :--- | :--- | :--- |
| **`V<MAJOR>.0`** | Nova geração de arquitetura de hardware | Troca estrutural de MCU, arquitetura de alimentação, sensores principais ou formato da placa | *Title Block* KiCad, serigrafia (`F.SilkS`/`B.SilkS`), `README.md`, `DESIGN_DECISIONS.md`, `CHANGELOG.md` e tag Git (`hw-vX.0`) |
| **`V<MAJOR>.<MINOR>`** | Revisão de hardware que exige nova fabricação de PCB | Qualquer mudança elétrica, de pinagem, de cobre, de footprint ou contorno mecânico | *Title Block* das 6 folhas, serigrafia, `hardware/manufacturing/VX.Y/`, `INTERFACES_AND_PINOUT.md`, `CHANGELOG.md` e tag Git (`hw-vX.Y`) |
| **`fw-v<X>.<Y>.<Z>`** | Versão de firmware embarcado (`firmware/`) | Novos drivers, módulos, correções de *bring-up* ou *release* de voo | `firmware/README.md`, `CHANGELOG.md` e tag Git (`fw-vX.Y.Z`) |
| **Docs / Processo** | Apenas documentação, checklists ou scripts | Não altera revisão de hardware (`V2.1` permanece `V2.1`) | Commits com prefixo `docs:` e registro nos marcos abaixo quando relevante |

**Matriz de Compatibilidade Hardware ↔ Firmware:**

| Revisão de Hardware | Status Físico | Firmware Compatível | Pacote de Fabricação |
| :---: | :--- | :--- | :--- |
| **`V1.0`** | 🔴 Fabricada (2 unid.) — **Descontinuada** (falhou em bancada) | Nenhum firmware oficial de produção | `Equipe-AeroDesign-ITA/DAS-KiCad` (`d0882f0`) |
| **`V2.0`** | ⚪ Rascunho intermediário — **Não fabricada** | Nenhum | Arquivada (`docs/archive/images_v2_0/`) |
| **`V2.1`** | 🟡 **Atual** — Validada (`ERC=0`, `DRC=0`), fabricação pendente | Zephyr RTOS (`boards/ita/das_v2_1/`) | [`hardware/manufacturing/V2.1/`](../hardware/manufacturing/V2.1/README.md) |

---

## Linha do Tempo de Revisões

### `[V2.1]` — Revisão de Produção Inicial (Validada para Fabricação) — *Dez/2026*
**Repositório:** `gabrielfbdiniz/DAS-Aerodesign` · **CAD:** KiCad `10.0.1` · **Validação:** `ERC = 0`, `DRC = 0`

#### Hardware (`0051813`)
- **MCU:** Upgrade de `STM32G431CBT6` (`LQFP-48`) para **`STM32G474RET6`** (`LQFP-64`, `170 MHz`, `512 KB` Flash, `128 KB` SRAM, `3× FDCAN`, `63/64` pinos aproveitados), liberando `PB8` exclusivamente para `BOOT0` e adicionando cristal HSE `16 MHz 12 pF` (`Y201`) junto a `PF0`/`PF1`.
- **Alimentação & Proteção:** Novo estágio de entrada com `Q101` (`AO3401A`, símbolo validado `Device:Q_PMOS_GSD`) + Zener `D102` (`9,1 V`) + TVS `D103` (`SMBJ18A`), Buck síncrono **`U101 TPS54302`** (`5,29 V` pré-ORing), OR-ing bateria/USB-C (`D101 SS34` / `D104 SS14`), dois LDOs estáveis com MLCC (**`U102 AP7361C-33E`** `+3.3V` digital e **`U103 AP2112K-3.3`** `+3.3VA` sensores) e PTCs rearmáveis (`F101 750 mA` / `F102 250 mA`).
- **Sensores Inerciais & Ambientais:** Substituição de `BNO055` + `PCA9548APW` por **Dual IMU SPI dedicada (`SPI2`)** com **`U301 ICM-42688-P`** + **`U302 BMI088`**, mais **`U303 MS5611-01BA`** (`0x77`) e **`U304 IST8310`** (`0x0C`) em `I2C1` no trilho analógico `+3.3VA`.
- **GNSS RTK/PPK:** `U401 ZED-F9P-02B` com **`V_USB` aterrado no `GND`** (eliminando em definitivo o modo de falha da V1), comunicação dedicada via `USART1` + `GPS_PPS` (`PA0`) + `GPS_NRST` (`PB2`), LED `D402` (`RTK_STAT`) corrigido para lógica ativo-baixo, e linha RF `50 Ω` (`0,18 mm`) com antipad `In1.Cu`, Bias-T completo (`R401 10 Ω` + `L401 47 nH`), DC-block `C406` (`47 pF`) e ESD `D401` (`PESD5V0X1BA`).
- **Comunicações & UI:** **Dual CAN-FD (`2× TCAN332D`)** separando `CAN1` (VESC, pino 1 `NC`) e `CAN2` (rede de nós sensores com `+5V_EXT`) + terminação split `120 Ω` (`JP501–JP504`), entrada **`RC_IN` (`J504` + ESD `U503`)**, `TELEM_RF` (`J505`), `UART_EXP` (`J506`), expansões `I2C2`/`I2C3`/`SPI3`, buzzer **`BZ201`** e RGB **`SK6812MINI`** pós-ORing.
- **PCB 4L & DFM Manual:** `60,0 × 100,0 mm` (corpo `60 × 90 mm` + 4 abas M3 `50 × 90 mm`), stackup **`JLC04161H-3313` (`F.Cu / GND / GND / B.Cu`)** com acabamento **ENIG**, `489` vias (`336` `GND`), 9× JST-PH 2,0 mm SMD horizontais no `B.Cu`, XT30 horizontal e passivos `0603/0805/1206 HandSolder`.

#### Revisão Pré-Fabricação (Correções Obrigatórias P0 — Hardware, BOM e Gerbers)
- **Proteção `RC_IN` (`U503`, `C507`, `R509`, `R510`):** Confirmado no datasheet `STM32G474` (`DS12288`) que `PB10`/`PB11` são pinos **`TT_a` (`3,6 V` máx., não 5 V-tolerantes)**. Pino 5 (`VBUS`) de `U503` (`USBLC6-2SC6`) e desacoplamento `C507` realocados de `+5V_EXT` para **`+3.3V`** (`C506 10 µF` mantido em `+5V_EXT` junto ao pino 1 de `J504`), e `R509`/`R510` elevados de `100 Ω` para **`1 kΩ`**.
- **Nível lógico do LED RGB (`D205`):** Substituição de `1N5819W` (Schottky, queda insuficiente `~0,18 V` em baixa corrente na bateria) por **`1N4148W`** (silício, queda `~0,65 V` → `VDD ≈ 4,30 V`, garantindo $V_{IH} \approx 3{,}01\text{ V} < 3{,}3\text{ V}$).
- **Confiabilidade *hot-plug* LiPo 4S (`C102`):** Substituição do tântalo $\text{MnO}_2$ (`T491D476K035AT`) por **tântalo de polímero condutivo `KO-CAP`** **`KEMET T521D476M035ATE070`** (`47 µF / 35 V`, Case D `7343-31`, derating `28 V`, falha benigna em circuito aberto).
- **Revalidação Completa:** **`ERC = 0`**, **`DRC = 0`**, **`0` desconectados**, paridade esquemático↔PCB validada, Gerbers/POS/BOM/PDFs/renders regenerados.

#### Manufatura, Documentação e Firmware (`fd29b54` → `e3cfd00`)
- **Manufatura (`3eb049a`):** Pacote fechado em `hardware/manufacturing/V2.1/` (Gerbers ZIP JLCPCB, BOM completa e BOM de importação Mouser com MPNs, arquivo POS), validado com **`ERC = 0`** e **`DRC = 0`**.
- **Documentação (`fd29b54`, `725f128`, `e628ba2` + auditoria V1):** Criação de ADRs ([DESIGN_DECISIONS.md](DESIGN_DECISIONS.md)), fonte única de pinagem ([INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md)), roteiro de bancada ([BRINGUP_AND_VALIDATION.md](BRINGUP_AND_VALIDATION.md)), guia de manufatura/montagem ([MANUFACTURING_AND_ONBOARDING.md](MANUFACTURING_AND_ONBOARDING.md)), guia RTK/PPK ([GUIA_OPERACAO_RTK_PPK.md](GUIA_OPERACAO_RTK_PPK.md)), renders 3D/PDFs, post-mortem forense completo da V1 e este `CHANGELOG.md`.
- **Firmware (`d74149f`):** Base modular em **Zephyr RTOS v4.1.0** (`firmware/boards/ita/das_v2_1/` com `UCPD_DBDIS` em `board.c` + 8 módulos de *bring-up* sob demanda via Shell USB-C, incluindo ponte *u-center* `das gnss bridge` e DFU por software `das dfu`).

---

### `[V2.0]` — Rascunho Intermediário (Não Fabricada) — *Nov/2026*
**Repositório:** `gabrielfbdiniz/DAS-Aerodesign` (`fc6526b` → `95dac04`) · **Artefatos:** [`docs/archive/images_v2_0/`](archive/images_v2_0/)

#### O que evoluiu em relação à V1
- Reestruturação em **6 folhas hierárquicas** e organização como monorepo (`hardware/`, `firmware/`, `docs/`).
- Migração de `STM32F103` para família `STM32G4` (`STM32G431CBT6`), introdução de Buck chaveado (`TPS563200`), USB-C, barômetro `MS5611`, 1× barramento CAN (`SN65HVD230`) e passivos `0603`.

#### Por que foi substituída antes da fabricação
- `STM32G431CBT6` (`128 KB` Flash / `32 KB` SRAM, 1× FDCAN) apresentava gargalo de memória para EKF + RTOS e **conflito de pino entre `FDCAN1_RX` e `PB8-BOOT0`**;
- `V_USB` do `ZED-F9P` usava divisor resistivo `3,33 V` (risco de *back-powering*);
- `VBUS` da USB-C não alimentava o trilho `+5V` e não havia PTCs nas portas externas;
- Ainda dependia de `BNO055` única + multiplexador I2C `PCA9548APW`, sem `RC_IN`, sem buzzer, sem segundo barramento CAN e com 9 conectores JST-PH verticais no `F.Cu`.

---

### `[V1.0]` — Primeira Geração Física (Fabricada — Falhou em Bancada) — *Jan–Fev/2025*
**Repositório de origem:** [`Equipe-AeroDesign-ITA/DAS-KiCad`](https://github.com/Equipe-AeroDesign-ITA/DAS-KiCad) · **CAD:** KiCad `8.0.7` · **Artefatos visuais:** [`docs/archive/images_v1/`](archive/images_v1/)

#### Marcos de Desenvolvimento no Repositório `DAS-KiCad`
- **`2025-01-17` (`2f49c95`, `6403727` — `JoseJunior4144`):** Criação inicial da DAS V1 em folha única A3 com `STM32F103VET6`, `ZED-F9P-02B`, `BNO055`, `BMP581`, reguladores lineares `NCP551` e power mux `TPS2116DRL`.
- **`2025-02-14` (`0cb1c39`, `9b164d7` — `Gabriel Diniz`):** Revisão do circuito de potência e adição de conectores externos `UART`/`I2C`.
- **`2025-02-22` (`b070a9b` — `Gabriel Diniz`):** Substituição de `NCP551` por `LD1117S50TR` + `LD1117S33TR` e adoção do LED endereçável `WS2812B` (`D7` + `D6 1N4148W`).
- **`2025-02-27` (`d0882f0` — `Gabriel Diniz`):** Exportação dos Gerbers de 4 camadas (`86,05 × 51,05 mm`, stackup `F.Cu / GND / +3V3 / B.Cu`) e CPL (`DAS_V1.txt`).

#### Principais Achados e Desfecho (Detalhes em [V1_POSTMORTEM.md](V1_POSTMORTEM.md))
- 2 unidades foram montadas manualmente pela equipe; **nenhuma voou**.
- **Falhas críticas:** ausência de cristal HSE e pull-up `1,5 kΩ` em `USB_D+` no `STM32F103`; `V_USB` do `ZED-F9P` ligado direto em `+5,0 V` (máx. `3,6 V`, destruindo o PHY USB das 2 placas); pinagem completamente invertida em `Q1` (`FDN340P` com símbolo `Simulation_SPICE:PMOS`); superaquecimento/instabilidade dos `LD1117` com cerâmicos `0402`.
- **Defeitos adicionais descobertos na auditoria:** `D7 WS2812B` morto na bateria; `I2C1` com 3 pares de pull-ups em paralelo (`1,136 kΩ`) e `J10` sem pull-ups; LED `D3` (`RTK_STAT`) com polaridade invertida; `D1` em footprint `C_0402`; RF sem `10 Ω`/DC-block/ESD/antipad; `46` passivos `0402`; `450` mensagens no ERC e `184` no DRC.

---

## Itens Candidatos para Futura Revisão (`V2.2` — Backlog)

*(A serem avaliados somente após o *bring-up* físico e os ensaios em voo da **DAS V2.1**)*:
- Avaliar simplificação do contorno mecânico externo (`60 × 100 mm` com 4 orelhas M3 → retângulo limpo mantendo o entre-furos `50 × 90 mm`);
- Avaliar inclusão de divisor resistivo `VBAT_SENSE` no único pino livre (`PB9`, caso a equipe opte por bateria dedicada de aviônica sem VESC no `CAN1`);
- Incorporar eventuais correções registradas na tabela de Errata em [BRINGUP_AND_VALIDATION.md](BRINGUP_AND_VALIDATION.md#errata-da-revisão-v21).
