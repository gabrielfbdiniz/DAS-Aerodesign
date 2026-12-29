# Decisões de Projeto (ADRs) — DAS V2.1

Registro das escolhas de arquitetura elétrica, térmica, de integridade de sinal e DFM adotadas na revisão **DAS V2.1**, com os cálculos que fundamentam cada decisão e os *trade-offs* assumidos.

Para pinagem completa, conectores e orçamento de corrente, ver [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md).

---

## ADR-01 — Microcontrolador `STM32G474RET6` (`LQFP-64`)

**Contexto:** A V1 usou `STM32F103VET6` (`LQFP-100`, Cortex-M3 sem FPU, `72 MHz`, `61` pinos sem uso). O rascunho V2.0 usou `STM32G431CBT6` (`LQFP-48`, `128 KB` Flash / `32 KB` SRAM, 1× FDCAN), que apresentava conflito de pino entre `FDCAN1_RX` e `PB8-BOOT0` e pouca margem de RAM para RTOS + EKF + buffers de gravação no MicroSD.

**Decisão:** Adotar o `STM32G474RET6` (`U201`, `LQFP-64`, pitch `0,5 mm`):
- Cortex-M4F @ `170 MHz`, FPU simples, aceleradores CORDIC e FMAC;
- `512 KB` Flash e `128 KB` SRAM (`96 KB` SRAM1+SRAM2 acessíveis por DMA + `32 KB` CCM SRAM para *stacks* e matrizes do EKF);
- `3× FDCAN` (usados `FDCAN2` e `FDCAN3`), `3× SPI`, `3× I2C`, USB Full-Speed com pull-up interno em `USB_DP` e UARTs suficientes sem multiplexador externo;
- `PB8` (pino 61) exclusivo para `BOOT0` (`SW201`);
- Cristal HSE externo `16 MHz 12 pF` (`Y201`, `X322516MLB4SI` / Mouser `ECS-160-12-33-AGN-TR`) com `C201`/`C202` `15 pF C0G` (para $C_{stray} \approx 4{,}5\text{ pF}$, $C_L = \frac{15 \cdot 15}{15 + 15} + 4{,}5 = 12\text{ pF}$), roteado sobre plano `GND` com comprimentos de `8,06 mm` (`OSC_IN`) e `5,63 mm` (`OSC_OUT`).

**Alternativas descartadas:**
- `STM32G431CBT6` (`LQFP-48`): pouca RAM/Flash, apenas 1× FDCAN e conflito `BOOT0/CAN`.
- `STM32H743` (`LQFP-100` / BGA): maior complexidade de alimentação (`VCAP`/SMPS), maior custo e montagem manual mais arriscada.
- `RP2040` / `ESP32-S3`: sem 2× CAN-FD nativo nem periféricos de temporização equivalentes.

**Trade-offs:** 63 dos 64 pinos estão ocupados (apenas `PB9` livre). O firmware precisa desabilitar os pull-downs *dead-battery* do UCPD em `PB4`/`PB6` (`UCPD_DBDIS = 1`) no início do boot e manter debug em modo SWD apenas (liberando `PA15`, `PB3` e `PB4` do JTAG).

---

## ADR-02 — Alimentação: Proteção 2S–4S, Buck `TPS54302`, OR-ing, Dual LDO e PTCs

**Contexto:** Na V1, o P-MOSFET de entrada teve pinagem invertida (`Simulation_SPICE:PMOS`) e os reguladores lineares `LD1117S50`/`LD1117S33` dissipavam `1,5–3,0 W` em LiPo 3S–4S (a `250 mA`), operando com MLCCs `0402` fora da região estável de ESR/capacitância (ver [V1_POSTMORTEM.md](V1_POSTMORTEM.md)). A V2.1 precisa aceitar LiPo 2S–4S (`7,4–16,8 V`), operar em bancada apenas via USB-C sem retorno de corrente para o PC e isolar curtos em chicotes externos.

**Decisão (`01_Power_Supply.kicad_sch`):**

1. **Proteção de entrada (`J101` XT30):**
   - P-MOSFET `Q101` (`AO3401A` / Mouser `DMP3098L-7`, símbolo `Transistor_FET:AO3401A` com pinagem explícita `1=G, 2=S, 3=D`) contra inversão de polaridade.
   - Polarização de gate por `R102` (`100 kΩ` de `VBAT_PROT` ao gate) e `R101` (`10 kΩ` do gate ao `GND`), com Zener `D102` (`BZX84C9V1`) entre `VBAT_PROT` e gate:
     - Em 2S (`7,4 V`): $V_{GS} \approx -7{,}4 \cdot \frac{100}{110} = -6{,}7\text{ V}$ (canal plenamente saturado);
     - Em 4S (`16,8 V`): `D102` grampeia $|V_{GS}| \le 9{,}1\text{ V}$ (margem segura frente ao limite $\pm 12\text{ V}$ do `AO3401A`; corrente em `R101` de $\frac{16{,}8 - 9{,}1}{10\text{ k}\Omega} \approx 0{,}77\text{ mA}$).
   - TVS unidirecional `D103` (`SMBJ18A`, $V_{RWM} = 18\text{ V}$) contra transientes indutivos no barramento de bateria.
   - **Derating de tensão nos capacitores de entrada:** `C102` em polímero condutivo `KO-CAP` (`KEMET T521D476M035ATE070`, `47 µF / 35 V`, Case D `7343-31`), `C103` `10 µF / 35 V` (`0805`) e `C104` `100 nF / 50 V` (`0603`). Em LiPo 4S (`16,8 V`), o estresse de tensão em `C102`/`C103` é $16{,}8 / 35 = 48\%$, bem abaixo do derating recomendado de `20%` (`28 V`) para `KO-CAP`. O uso de polímero condutivo (em vez de tântalo $\text{MnO}_2$) elimina o modo de falha por ignição/curto sob *inrush* de *hot-plug* da LiPo.

2. **Regulador Buck `U101` (`TPS54302`, `4,5–28 V`, `3 A`, `400 kHz`):**
   - Tensão de saída ajustada por `R103 = 78,7 kΩ 1%` e `R104 = 10,0 kΩ 1%` ($V_{ref} = 0{,}596\text{ V}$):
     $$V_{out} = 0{,}596 \cdot \left(1 + \frac{78{,}7}{10{,}0}\right) = 5{,}287\text{ V} \approx 5{,}29\text{ V}$$
     *(faixa considerando tolerâncias de $V_{ref}$ e resistores `1%`: `5,15–5,42 V`)*, com `C108` (`100 pF C0G`) de *feedforward*, `L101` (`10 µH` blindado `6045`) e `C105`/`C106` (`2× 22 µF / 16 V` `1206`).

3. **OR-ing passivo Bateria / USB-C:**
   - `D101` (`SS34` / Mouser `B340A-13-F`, Schottky `3 A` em `SMA`) na saída do Buck e `D104` (`SS14`, `1 A` em `SMA`) em `VBUS`.
   - Com bateria conectada, a queda típica em `D101` ($V_f \approx 0{,}30\text{–}0{,}35\text{ V}$ entre `0,3 A` e `1 A`) resulta em **`+5V ≈ 4,95–5,00 V`**, polarizando reversamente `D104` (`VBUS` pós-diodo `≈ 4,60 V`) e impedindo retorno de corrente ao computador. Alimentada apenas por USB-C, a placa opera em `+5V ≈ 4,55–4,70 V`.
   - O LED RGB `D203` (`SK6812MINI`) é alimentado a partir de `+5V` através de `D205` (`1N4148W`, $V_f \approx 0{,}65\text{ V}$): na bateria, $V_{DD} \approx 4{,}30\text{ V}$ e $V_{IH} = 0{,}7 \cdot V_{DD} \approx 3{,}01\text{ V} < 3{,}3\text{ V}$ (garantindo nível alto válido a partir de `PB0`, o que não ocorria com diodo Schottky de baixa queda).

4. **Dois LDOs `3,3 V` estáveis com MLCC e orçamento térmico:**
   - **`U102` (`AP7361C-33E`, `SOT-223`, `1 A`) → `+3.3V` (Digital):** alimenta MCU, `ZED-F9P`, MicroSD, transceptores CAN e lógica. Em `5,0 V → 3,3 V`:
     - Carga típica (`220 mA`): $P = (5{,}0 - 3{,}3) \cdot 0{,}22 = 0{,}37\text{ W}$;
     - Pico estimado com MicroSD + externo (`500 mA`): $P = 1{,}7 \cdot 0{,}50 = 0{,}85\text{ W}$ (dissipado pela aba `Tab` soldada ao cobre de `GND`).
   - **`U103` (`AP2112K-3.3`, `SOT-23-5`, `600 mA`) → `+3.3VA` (Sensores / Analógico):** alimenta exclusivamente `U301–U304` e `VDDA`/`VREF+` (via `FB201 600 Ω`). Com carga típica de `10 mA` (pico `20 mA`), dissipa apenas **`17–34 mW`**, operando termicamente frio e isolado dos picos de corrente do MicroSD.

5. **Proteção de portas externas e omissão de `VBAT_SENSE`:**
   - Fusíveis PTC rearmáveis `F101` (`750 mA` → `+5V_EXT`) e `F102` (`250 mA` → `+3V3_EXT`) isolam curtos em chicotes externos sem resetar o MCU.
   - `VBAT_SENSE` não foi adicionado porque, quando ligada à bateria de propulsão, tensão e corrente do pack já chegam do VESC via `CAN1` (`J502`). Se a equipe usar bateria dedicada de aviônica no futuro, `PB9` está livre para um divisor em revisão posterior.

**Alternativas descartadas:** controlador de diodo ideal (`LM66200`/`LTC4412`, encapsulamento fino e custo maior para ganho marginal já compensado pelo Buck em `5,29 V`); trilho único `3,3 V` (acoplaria transientes do MicroSD nas IMUs e no barômetro).

---

## ADR-03 — Dual IMU SPI (`ICM-42688-P` + `BMI088`) e Sensores em `+3.3VA`

**Contexto:** A V2.0 previa `BNO055` única via I2C (`100 Hz` em fusão interna fechada) e multiplexador `PCA9548APW`. Para estimação de atitude própria (EKF) e coleta de vibração estrutural/aeroelástica, são necessários dados inerciais brutos em alta taxa (`≥ 1 kHz`) e tolerância a vibração de motor/hélice sem saturação do acelerômetro.

**Decisão:**
- **`SPI2` dedicado às duas IMUs em `+3.3VA`:** `U301` (`ICM-42688-P`, baixo ruído para navegação/EKF) e `U302` (`BMI088`, alta rejeição a vibração, CS e interrupções independentes para acelerômetro e giroscópio, `R307`/`R308 22 Ω` em `SDO1`/`SDO2`).
- **`I2C1` dedicado a barômetro e magnetômetro em `+3.3VA`:** `U303` (`MS5611-01BA`, `0x77`) e `U304` (`IST8310`, `0x0C`), posicionados na borda direita da placa, afastados do Buck (`U101`/`L101`) e do buzzer (`BZ201`).
- **Remoção do `PCA9548APW`:** substituído por `I2C2` (`J301`), `I2C3` (`J302`) e `SPI3` (`J303`) nativos do MCU.

**Trade-offs:** os encapsulamentos LGA de `0,5 mm` (`U301`, `U302`, `U304`) exigem soldagem cuidadosa em *hot plate* (preferencialmente com estêncil `F.Cu`), mas a placa pode operar em bancada mesmo se `U302` ou `U304` não estiverem montados.

---

## ADR-04 — GNSS RTK/PPK `ZED-F9P` com `V_USB` Aterrado e Microstrip `50 Ω`

**Contexto:** A alimentação direta de `V_USB` em `+5 V` destruiu o PHY USB do `ZED-F9P` nas duas unidades da V1, e a ausência de controle de impedância/proteção degradava o front-end RF.

**Decisão:**
- **USB interna do `ZED-F9P` desabilitada:** pino 38 (`V_USB`) aterrado em `GND`; `USB_DM`/`USB_DP` desconectados (conforme manual de integração u-blox). Comunicação exclusiva em `3,3 V` via `USART1` (`PA9`/`PA10` com `R402`/`R403 22 Ω`), `GPS_PPS` (`PA0`) e `GPS_NRST` (`PB2`). Acesso ao *u-center* feito via ponte serial USB-CDC ↔ `USART1` no STM32.
- **Linha RF `50 Ω` controlada:** conector SMA de borda `J401` (`Amphenol 132289`) alinhado ao pino 2 (`RF_IN`) de `U401`, com comprimento total de **`10,5 mm`**. No stackup `JLC04161H-3313` (cobre `F.Cu` $t = 35\ \mu\text{m}$, prepreg `3313` $h = 0{,}0994\text{ mm}$, $\varepsilon_r = 4{,}05$), uma microstrip de largura **`w = 0,18 mm`** resulta em $\varepsilon_{eff} \approx 3{,}12$ e **$Z_0 \approx 49\text{–}50\ \Omega$**.
- **Continuidade e proteção RF:** recorte de antipad em `In1.Cu` (`SMA_J401_In1_Antipad`) sob o pad central de `J401`, Bias-T (`R401 10 Ω` + `C405 100 nF` + `L401 47 nH` `LQW18AN47NG00D`), DC-block `C406` (`47 pF C0G`) e ESD de baixa capacitância `D401` (`PESD5V0X1BA`).

**Trade-offs:** configurar o `ZED-F9P` pelo *u-center* requer firmware de ponte serial no STM32, mas elimina definitivamente o risco de sobretensão/*back-powering* e reduz o cabeamento da placa a um único USB-C.

---

## ADR-05 — Dual CAN-FD (`TCAN332D`) e Entrada `RC_IN` (`J504`)

**Contexto:** A arquitetura prevista exige leitura de telemetria do VESC e conexão de nós distribuídos ao longo da asa/fuselagem (sondas Pitot, sensores de deflexão de superfícies e esforço estrutural), além da captura dos comandos do receptor RC.

**Decisão:**
- **`CAN1` (`FDCAN2`, `U501 TCAN332D` → `J502`):** dedicado ao VESC, com pino 1 desconectado (`NC`) para nunca colidir o `5 V` do VESC com o `+5V` do DAS.
- **`CAN2` (`FDCAN3`, `U502 TCAN332D` → `J503`):** dedicado à rede de nós sensores externos, fornecendo `+5V_EXT` (`F101 750 mA`) no pino 1.
- Ambos possuem TVS bidirecional (`D501`/`D502 NUP2105L`) e terminação *split* `120 Ω` (`2 × 60,4 Ω 1%` — `RC0603FR-0760R4L`, rotulados `60R` no esquemático — + `4,7 nF / 50 V`) habilitável por *solder jumpers* (`JP501–JP504`, abertos por padrão).
- **`RC_IN` (`J504`, `USART3` `PB10`/`PB11`):** suporta protocolos seriais/multiplexados (`SBUS` invertido via `RXINV` em hardware do STM32G4, `CRSF`/`ELRS` e `CPPM` via `TIM2_CH4`). Como `PB10`/`PB11` são pinos **`TT_a` (`3,6 V` máx., não 5 V-tolerantes)** segundo o datasheet `DS12288`, o ESD `U503` (`USBLC6-2SC6`) e `C507` são referenciados a **`+3.3V`** e as linhas recebem resistores série `R509`/`R510` de **`1 kΩ`**.
- **`TELEM_RF` (`J505`, `USART2`) e `UART_EXP` (`J506`, `LPUART1`):** pinos `FT_a` (`5 V`-tolerantes) com resistores série `100 Ω` e `+5V_EXT`.

**Trade-offs:** `J504` não aceita canais PWM individuais em paralelo nem sinais lógicos `5 V` diretos — exige receptor com saída serial `3,3 V` (`SBUS`, `CRSF` ou `CPPM`) ou conversor externo.

---

## ADR-06 — Conectores JST-PH SMD Horizontais no `B.Cu` e Passivos `0603+`

**Contexto:** Na V1, `46` passivos `0402` dificultaram severamente a montagem manual. Conectores finos como JST-GH (`1,25 mm`) falham com frequência quando crimpados manualmente em laboratório universitário, e conectores verticais no `F.Cu` (V2.0) elevam o perfil vertical dentro da fuselagem.

**Decisão:**
- 9 conectores externos em **JST-PH `2,0 mm` SMD horizontais** (`S4B-PH-SM4-TB` / `S6B-PH-SM4-TB`) na face inferior (`B.Cu`), apontando para fora nas bordas da PCB, com `GND` sempre no último pino e alimentação/`NC` no pino 1.
- Entrada de bateria `J101` em `XT30PW-M` horizontal, `J201` USB-C e `J401` SMA em perfil baixo nas bordas.
- Passivos discretos padronizados em `0603`/`0805`/`1206` com footprints `HandSolder` (exceção: `C406` `47 pF` na microstrip RF usa `0603` nominal para minimizar capacitância parasita).

**Trade-offs:** conectores SMD no `B.Cu` exigem soldagem mecânica sólida nas abas `MP` (ligadas ao `GND`) e montagem em duas etapas (*hot plate* apenas em `F.Cu`, ferro de solda em `B.Cu`).

---

## ADR-07 — Stackup 4 Camadas `SIG / GND / GND / SIG+PWR` (`JLC04161H-3313`, ENIG)

**Contexto:** A V1 utilizava `In2.Cu` como plano `+3V3`, forçando sinais de `B.Cu` a retornar por um trilho de alimentação, e não especificava acabamento superficial (`Finish: None`). Na V2.1 há cinco trilhos distintos (`+5V`, `+3.3V`, `+3.3VA`, `+5V_EXT`, `+3V3_EXT`), além de RF `1,2/1,5 GHz`, Buck `400 kHz`, USB FS e Dual CAN-FD em `60 × 100 mm`.

**Decisão:** Adotar o stackup 4 camadas **JLCPCB `JLC04161H-3313`** (`1,6 mm`, cobre `1 oz` / `35 µm` em todas as camadas) com acabamento **ENIG**:
- **`F.Cu`:** CIs principais, RF `50 Ω` (`0,18 mm`), USB FS (`0,20 mm`), HSE e polígonos locais de potência;
- **Prepreg `3313` (`0,0994 mm`, $\varepsilon_r = 4{,}05$)**;
- **`In1.Cu`:** plano `GND` sólido (único recorte: `SMA_J401_In1_Antipad`);
- **Core FR4 (`1,265 mm`, $\varepsilon_r = 4{,}6$)**;
- **`In2.Cu`:** segundo plano `GND` sólido, garantindo retorno direto também para `B.Cu` (CAN1, CAN2, MicroSD, UARTs) e blindagem entre faces;
- **`B.Cu`:** conectores JST-PH, MicroSD, transceptores CAN e distribuição de alimentação;
- `489` vias (`0,6 mm` / `0,3 mm`), das quais `336` costuram `In1.Cu` e `In2.Cu` no `GND`.

**Trade-offs:** maior custo frente a HASL 2 camadas e alimentação distribuída por trilhas/polígonos nas camadas externas (compensada por desacoplamento local junto a cada CI e conector). Em contrapartida, o acabamento ENIG oferece planaridade adequada para os LGAs de `0,5 mm` e para o `ZED-F9P`, e o prepreg fino permite `50 Ω` em `0,18 mm`.
