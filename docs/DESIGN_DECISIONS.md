# Registro de Decisões de Arquitetura (ADRs) — DAS V2.1

Este documento registra as decisões de engenharia que definiram a revisão **DAS V2.1** (AeroDesign — ITA), incluindo o contexto que motivou cada escolha, as alternativas descartadas e os *trade-offs* assumidos.

> **Fonte única de pinagem e barramentos:** Para tabelas completas de pin-muxing do MCU, pinout de conectores e endereços I2C/SPI, consulte [INTERFACES_AND_PINOUT.md](INTERFACES_AND_PINOUT.md).

---

## Índice de ADRs

| ID | Título | Status |
| :---: | :--- | :---: |
| [ADR-01](#adr-01-microcontrolador-stm32g474ret6-lqfp-64) | Microcontrolador `STM32G474RET6` (LQFP-64) | Adotada (V2.1) |
| [ADR-02](#adr-02-alimentação-buck-tps54302-or-ing-dual-ldo-e-ptcs-sem-vbat_sense) | Alimentação: Buck `TPS54302`, OR-ing, Dual LDO e PTCs (sem `VBAT_SENSE`) | Adotada (V2.1) |
| [ADR-03](#adr-03-dual-imu-spi-icm-42688-p-e-bmi088-e-sensores-onboard-em-33va) | Dual IMU SPI (`ICM-42688-P` + `BMI088`) + `MS5611` + `IST8310` em `+3.3VA` | Adotada (V2.1) |
| [ADR-04](#adr-04-gnss-rtkppk-zed-f9p-com-v_usb-aterrado-e-linha-rf-50-ω) | GNSS RTK/PPK `ZED-F9P-02B` com `V_USB` aterrado e linha RF `50 Ω` | Adotada (V2.1) |
| [ADR-05](#adr-05-dual-can-fd-tcan332d-e-entrada-rc_in-j504-para-arquitetura-distribuída) | Dual CAN-FD (`2× TCAN332D`) e entrada `RC_IN` (`J504`) | Adotada (V2.1) |
| [ADR-06](#adr-06-conectores-jst-ph-20-mm-smd-horizontais-no-bcu-e-passivos-0603) | Conectores JST-PH 2.0 mm SMD horizontais no `B.Cu` e passivos `0603+` | Adotada (V2.1) |
| [ADR-07](#adr-07-pcb-4-camadas-sig-gnd-gnd-sigpwr-jlc04161h-3313-enig) | Stackup de 4 camadas `SIG / GND / GND / SIG+PWR` (`JLC04161H-3313` ENIG) | Adotada (V2.1) |

---

## ADR-01: Microcontrolador `STM32G474RET6` (LQFP-64)

### Contexto
- A V1 usou `STM32F103VET6` (LQFP-100, Cortex-M3 sem FPU, 72 MHz), excessivamente grande e sem aceleração de ponto flutuante.
- O rascunho inicial da V2.0 usou `STM32G431CBT6` (LQFP-48, 128 KB Flash / 32 KB SRAM, apenas 1× FDCAN). Além do conflito crítico de pino entre `FDCAN1_RX` e `PB8-BOOT0`, o histórico da equipe com plataformas tipo Pixhawk mostrou que memória limitada rapidamente se torna gargalo quando se combinam EKF próprio, *logging* de alta taxa (incluindo pacotes `RAWX` de PPK), múltiplos barramentos seriais/CAN e eventual uso de RTOS (como Zephyr ou FreeRTOS).

### Decisão
Adotar o **`STM32G474RET6`** (`U201`, encapsulamento **LQFP-64**, pitch `0,5 mm`):
- ARM Cortex-M4F @ `170 MHz` com FPU de precisão simples + aceleradores **CORDIC** (trigonometria) e **FMAC** (filtros digitais);
- **512 KB Flash** e **128 KB SRAM** (`96 KB` SRAM1+SRAM2 acessível por DMA + `32 KB` CCM SRAM dedicada);
- **3 instâncias FDCAN** (usadas `FDCAN2` e `FDCAN3`), **3× SPI**, **3× I2C**, **USB Full-Speed** independente e UARTs suficientes sem multiplexador externo;
- Pino `PB8` (pino 61) dedicado exclusivamente a `BOOT0` (`SW201`), eliminando o conflito com CAN;
- Cristal HSE externo dedicado **`16 MHz 12 pF`** (`Y201` + `C201/C202 15 pF`).

### Alternativas Descartadas
- **`STM32G431CBT6` (LQFP-48):** insuficiente em Flash/RAM para EKF + Zephyr + double-buffering SD; apenas 1× FDCAN; conflito `BOOT0`/`CAN_RX`.
- **`STM32H743` / `STM32F7` (LQFP-100 / BGA):** maior complexidade de alimentação (SMPS/VCAP/múltiplos domínios), maior custo e footprint mais difícil para soldagem manual na equipe.
- **`RP2040` / `ESP32-S3`:** ausência de 2× CAN-FD nativo com confiabilidade industrial e periféricos determinísticos equivalentes para aquisição sincronizada.

### Consequências e Trade-offs
- **Prós:** LQFP-64 (`0,5 mm`) ainda é viável para soldagem manual com ferro ponta fina + fluxo; 63 dos 64 pinos aproveitados com folga de periféricos; suporta tanto STM32Cube HAL *bare-metal* quanto Zephyr RTOS.
- **Contras / Cuidados de Firmware:** Apenas 1 pino GPIO ficou livre (`PB9`, pino 62). Os pinos `PB4` (`CAN2_TX`) e `PB6` (`CAN1_TX`) possuem pull-downs *dead-battery* do periférico UCPD ativos no reset, exigindo `HAL_PWREx_DisableUCPDDeadBattery()` no boot. Os pinos `PA15`, `PB3` e `PB4` exigem debug configurado em modo **SWD apenas** (desabilitando JTAG).

---

## ADR-02: Alimentação: Buck `TPS54302`, OR-ing, Dual LDO e PTCs (sem `VBAT_SENSE`)

### Contexto
- Na V1 (`DAS-KiCad`), o estágio de entrada teve a pinagem do P-MOSFET `Q1` (`FDN340P`) invertida por uso do símbolo genérico `Simulation_SPICE:PMOS`, os reguladores lineares `LD1117S50`/`LD1117S33` superaqueciam e operavam com capacitores `0402` MLCC fora da faixa de estabilidade (`C15 = 1 µF`), o mux `TPS2116DRL` (`SOT-583-8`) era crítico para soldagem manual e `D7` (`WS2812B`) ficava sem alimentação na bateria (ver [V1_POSTMORTEM.md](V1_POSTMORTEM.md)).
- A placa precisa operar em bancada via USB-C sem bateria e em voo via bateria LiPo 2S–4S (`7,4 V – 16,8 V`), com tolerância a falhas/curtos em chicotes externos sem derrubar o MCU em voo.

### Decisão
Arquitetura de alimentação em estágios (`01_Power_Supply.kicad_sch`):
1. **Proteção de entrada (`J101` XT30):** P-MOSFET `Q101` (`AO3401A` / `DMP3098L-7`) contra inversão de polaridade, Zener `D102` (`BZX84C9V1`) limitando $|V_{GS}| \le 9{,}1\text{ V}$ (seguro para LiPo 4S com margem frente ao limite $\pm 12\text{ V}$ do gate), TVS `D103` (`SMBJ18A`) contra transientes e capacitor de entrada **`C102` em polímero condutivo `KO-CAP` (`KEMET T521D476M035ATE070`, `47 µF / 35 V`, derating `28 V`, sem $\text{MnO}_2$)** para suportar *hot-plug* de LiPo 4S sem risco de ignição/curto térmico.
2. **Estágio Buck (`U101 TPS54302`, 4,5–28 V / 3 A):** ajustado por `R103 = 78,7 kΩ` e `R104 = 10 kΩ` ($V_{ref} = 0{,}596\text{ V}$) para **`+5V_BUCK ≈ 5,29 V`** pré-diodo.
3. **OR-ing passivo Bateria / USB-C:** `D101` (`SS34`, 3 A) na saída do Buck e `D104` (`SS14`, 1 A) em `VBUS`. Com bateria conectada, `+5V ≈ 4,95–5,00 V`, bloqueando `D104` (`VBUS` pós-diodo `≈ 4,6 V`) sem retorno de corrente para o notebook. Apenas com USB-C, a placa liga normalmente em bancada.
4. **Dois trilhos `3,3 V` independentes:**
   - **`+3.3V` (Digital):** `U102` (`AP7361C-33E`, SOT-223, 1 A) alimenta MCU, MicroSD, `ZED-F9P`, transceptores CAN e lógica;
   - **`+3.3VA` (Analógico / Sensores):** `U103` (`AP2112K-3.3`, SOT-23-5, 600 mA, baixo ruído, estável com MLCC) alimenta exclusivamente `ICM-42688-P`, `BMI088`, `MS5611`, `IST8310` e `VDDA`/`VREF+` (via ferrite `FB201 600 Ω`).
5. **Isolamento de portas externas com fusíveis PTC rearmáveis:** `F101` (`750 mA`) cria `+5V_EXT` e `F102` (`250 mA`) cria `+3V3_EXT`.
6. **Omissão deliberada de `VBAT_SENSE`:** Não foi adicionado divisor resistivo no ADC para medir `VBAT_PROT`.

### Alternativas Descartadas
- **Controlador OR-ing com MOSFET ideal (ex.: `LM66200` / `LTC4412`):** maior custo e encapsulamento mais fino; a perda de `~0,3 V` em `D101` foi compensada ajustando o Buck para `5,29 V`.
- **Trilho `3,3 V` único compartilhado:** picos de corrente do cartão MicroSD (até `100–200 mA`) e do `ZED-F9P` injetariam ruído de comutação nas IMUs e no barômetro.
- **Divisor `VBAT_SENSE` no ADC:** em configurações de aeronave diferentes, `J101` pode receber uma bateria dedicada da aviônica ou a bateria de propulsão — e, no caso da bateria de propulsão, o VESC já informa tensão e corrente do pack via `CAN1` (`J502`).

### Consequências e Trade-offs
- **Prós:** Baixa dissipação térmica no Buck; bancada segura via USB-C sem risco de back-feeding; curto em um sensor externo (ex.: Pitot ou rádio) desarma `F101`/`F102` sem resetar o MCU nem perder o log no MicroSD.
- **Contras:** Em operação alimentada apenas por USB-C, `+5V` cai para `~4,55–4,65 V` (suficiente para os LDOs `3,3 V` e para a lógica, mas periféricos 5 V exigentes ligados em `+5V_EXT` podem ficar abaixo de `4,5 V`). Sem `VBAT_SENSE`, se a equipe usar bateria dedicada de aviônica e quiser monitorar sua carga, precisará fazê-lo externamente ou adicionar o divisor numa revisão futura.

---

## ADR-03: Dual IMU SPI (`ICM-42688-P` e `BMI088`) e Sensores Onboard em `+3.3VA`

### Contexto
- A versão V2.0 previa apenas uma `BNO055` via I2C (fusão proprietária interna em caixa-preta) e um multiplexador `PCA9548APW`.
- Para a equipe AeroDesign, há dois requisitos técnicos simultâneos:
  1. Rodar um **EKF próprio** (alinhado à arquitetura Pixhawk) com acesso a dados inerciais brutos de alta taxa (`1–4 kHz`) e baixo ruído;
  2. Suportar ambientes de **forte vibração** (motor/hélice/estrutura) para eventualmente extrair dados relevantes para **aeroelasticidade** sem saturar o acelerômetro.

### Decisão
- **Barramento `SPI2` dedicado exclusivamente às duas IMUs:**
  - **IMU1 (`U301` — `TDK ICM-42688-P`):** IMU principal de altíssima precisão e baixo ruído de giroscópio para estimação de atitude/EKF;
  - **IMU2 (`U302` — `Bosch BMI088`):** IMU redundante projetada especificamente para rejeição de vibração mecânica de alta frequência (com CS e interrupções independentes para acelerômetro e giroscópio, e resistores série `R307/R308 22 Ω` em `SDO1/SDO2`).
- **Barômetro e Magnetômetro onboard em `I2C1`:** `U303` (`MS5611-01BA`, `0x77`) e `U304` (`IST8310`, `0x0C`) alimentados em `+3.3VA` e posicionados na borda direita da placa, afastados da fonte chaveada (`U101`/`L101`) e do buzzer (`BZ201`).
- **Remoção do multiplexador `PCA9548APW`:** substituído por dois barramentos I2C independentes (`I2C2` em `J301` e `I2C3` em `J302`) + expansão `SPI3` (`J303`), reduzindo pontos de falha no barramento.

### Alternativas Descartadas
- **Bosch `BNO055` única:** taxa de atualização limitada (`100 Hz` em modo fusão), sem controle sobre a covariância/algoritmo do filtro interno e suscetível a deriva em manobras de alto fator de carga (curvas coordenadas de avião).
- **IMU única (`ICM-42688-P` apenas):** sem redundância em voo e sem sensor dedicado a vibração extrema/aeroelasticidade.

### Consequências e Trade-offs
- **Prós:** Redundância real de sensores inerciais; amostragem de alta taxa por DMA via `SPI2`; possibilidade de montar a placa em modo mínimo (sem `U302` se necessário em protótipo inicial) sem impactar `U301`.
- **Contras:** Os encapsulamentos LGA (`3×2,5 mm`, `4,5×3 mm`, `3×3 mm`, pitch `0,5 mm`) exigem montagem cuidadosa na chapa aquecedora (*hot plate*) com pasta de solda bem dosada — ver [MANUFACTURING_AND_ONBOARDING.md](MANUFACTURING_AND_ONBOARDING.md).

---

## ADR-04: GNSS RTK/PPK `ZED-F9P` com `V_USB` Aterrado e Linha RF `50 Ω`

### Contexto
- Na V1, ligar `V_USB` (pino 38) do `ZED-F9P` diretamente a `+5V` destruiu o PHY USB de dois módulos (ver [V1_POSTMORTEM.md](V1_POSTMORTEM.md)). Além disso, a trilha RF sem controle de impedância comprometia a relação sinal-ruído ($C/N_0$) nas bandas L1/L2.

### Decisão
- **Comunicação exclusiva via `USART1` do STM32 (`PA9`/`PA10`):** o USB interno do `ZED-F9P` não é utilizado; conforme o manual de integração da u-blox, o pino 38 (`V_USB`) é **aterrado diretamente no `GND`** e `USB_DM`/`USB_DP` permanecem `NC`. Quando for necessário acessar o *u-center*, o STM32 atua como ponte USB-CDC ↔ UART1.
- **Controle e sincronismo completo:** `GPS_PPS` (`TIMEPULSE`) ligado a `PA0` (`TIM2_CH1`) + LED `D403`; `GPS_NRST` ligado a `PB2`; `RTK_STAT` ligado ao LED ativo-baixo `D402` (`+3.3V → D402 → R410 → pino 20`); `UART2` exposta em `J402` (`RTCM_UART2`) com resistores série `R408/R409 100 Ω`.
- **Linha RF `50 Ω` controlada:** conector SMA edge-mount `J401` (`Amphenol 132289`) alinhado diretamente ao pino 2 (`RF_IN`) de `U401`, trilha microstrip reta de `0,18 mm` (`~49,4 Ω` sobre prepreg `3313` de `0,0994 mm`) com antipad em `In1.Cu` (`SMA_J401_In1_Antipad`), Bias-T ativo (`R401 10 Ω` + `C405 100 nF` + `L401 47 nH` `LQW18AN47NG00D`), DC-block `C406` (`47 pF C0G`) e proteção ESD de baixa capacitância `D401` (`PESD5V0X1BA`).

### Alternativas Descartadas
- **USB dedicada ao `ZED-F9P` com divisor resistivo para `3,3 V`:** exigia segundo cabo/conector ou chaveamento complexo e apresentava risco de *back-powering* quando o `VCC` principal estava em `0 V`.

### Consequências e Trade-offs
- **Prós:** Eliminação definitiva do risco de queima do `ZED-F9P` por sobretensão; apenas um cabo USB-C (`J201`) para toda a placa; trilha RF curta (`~10,5 mm`) e casada em `50 Ω`.
- **Contras:** Configurar o `ZED-F9P` no *u-center* exige um firmware simples de ponte serial (*UART passthrough*) gravado no STM32 — que já faz parte da suíte de testes planejada em `firmware/`.

---

## ADR-05: Dual CAN-FD (`TCAN332D`) e Entrada `RC_IN` (`J504`) para Arquitetura Distribuída

### Contexto
- A aeronave precisa coletar telemetria de propulsão do **VESC** e, na visão de médio/longo prazo da iniciativa, conectar uma rede distribuída de sensores ao longo da asa e fuselagem: **múltiplos tubos de Pitot (ex.: 4 sondas)** para mapeamento de pressão diferencial, nós de medição de **deflexão das superfícies de comando** e sensores de **esforços estruturais / fator de carga**.
- Adicionalmente, a equipe precisa registrar os **comandos do rádio RC** para correlacionar o comando enviado pelo piloto com a deflexão real medida nas superfícies.

### Decisão
- **Dual CAN-FD isolado por função:**
  - **`CAN1` (`FDCAN2`, `U501 TCAN332D` → `J502`):** dedicado ao **VESC** (pino 1 `NC` para nunca colidir o 5 V do VESC com o `+5V` do DAS);
  - **`CAN2` (`FDCAN3`, `U502 TCAN332D` → `J503`):** dedicado à **rede de nós sensores externos** (fornecendo `+5V_EXT` protegido por PTC `F101` no pino 1);
  - Ambos com TVS bidirecional dedicado (`D501`/`D502 NUP2105L`) e terminação *split* `120 Ω` (`2× 60 Ω + 4,7 nF`) selecionável via *solder jumpers* (`JP501/JP502` e `JP503/JP504`).
- **Porta `RC_IN` (`J504`, `USART3` `PB10/PB11` + ESD `U503 USBLC6-2SC6` em `+3.3V` + `R509/R510 1 kΩ`):** suporta nativamente protocolos seriais/multiplexados de rádio `3,3 V` (`SBUS` invertido via `RXINV` em hardware do STM32G4 sem inversor externo, `CRSF`/`ELRS`, e `CPPM` via `TIM2_CH4` em `PB11`). Como `PB10`/`PB11` são pinos `TT_a` (`3,6 V` máx.), o pino `VBUS` de `U503` é referenciado em **`+3.3V`** (com `C507` local) e `R509`/`R510` limitam corrente em `1 kΩ`.
- **Telemetria RF (`J505`, `USART2`) + Expansão (`J506`, `LPUART1`):** portas seriais dedicadas para rádio modem (XBee / SiK / LoRa) e expansão futura, ambas com resistores série `100 Ω` e `+5V_EXT`.

### Alternativas Descartadas
- **Barramento I2C longo pela asa para 4 Pitots:** I2C não tolera cabos longos nem ruído EMI do ESC/motor; CAN diferencial com terminação `120 Ω` é imune a ruído de modo comum e suporta *daisy-chain* multi-nó.
- **Múltiplas entradas PWM paralelas (6–8 pinos dedicados):** consumiria 6–8 pinos do MCU e um conector volumoso; protocolos multiplexados (`SBUS`, `CRSF`, `CPPM`) entregam todos os canais do rádio em 1 ou 2 fios.

### Consequências e Trade-offs
- **Prós:** Separa o domínio crítico de propulsão (`CAN1`) da rede experimental de sensores (`CAN2`); escala facilmente para dezenas de nós distribuídos na aeronave.
- **Contras / Atenção Operacional:** `J504` (`RC_IN`) possui apenas 1 linha RX e 1 linha TX. Portanto, receptores que entregam **apenas PWM paralelo por canal** (1 fio por servo) exigem ou um receptor com saída **SBUS / CPPM / CRSF** (padrão na maioria dos receptores FrSky/ELRS/FlySky atuais) ou um conversor PWM→SBUS/CAN externo.

---

## ADR-06: Conectores JST-PH 2.0 mm SMD Horizontais no `B.Cu` e Passivos `0603+`

### Contexto
- A placa é um projeto de continuidade da equipe AeroDesign ITA e precisa caber em diferentes configurações de fuselagem (classe Regular atual e eventual retorno à classe Advanced).
- Na V1, o uso extensivo de passivos `0402` tornou a soldagem manual extremamente difícil. Além disso, conectores miniatura como JST-GH (`1,25 mm`) são difíceis de crimpar manualmente sem ferramentas caras e falham com frequência quando montados por alunos iniciantes.

### Decisão
- **Conectores externos padronizados em JST-PH 2.0 mm SMD horizontais** (`S4B-PH-SM4-TB` / `S6B-PH-SM4-TB`) posicionados na **face inferior (`B.Cu`)**, apontando para fora nas bordas da PCB;
- **Pinagem consistente** com **`GND` sempre no último pino** (pino 4 nos 4P e pino 6 no 6P) e alimentação (`+5V_EXT` / `+3V3_EXT` / `NC`) sempre no pino 1, com legenda completa na serigrafia `B.SilkS`;
- **Entrada de bateria `J101` em XT30 horizontal** (`AMASS XT30PW-M`) e **USB-C `J201` + SMA `J401`** em perfil baixo nas bordas;
- **Passivos discretos padronizados em `0603` / `0805` / `1206`** com footprints `HandSolder` (exceto `C406` na linha RF `50 Ω`, que usa `0603` padrão para evitar excesso de capacitância parasita nos pads).

### Alternativas Descartadas
- **JST-GH 1.25 mm (padrão Pixhawk):** mais compacto, mas muito difícil de crimpar e reparar em pista/laboratório universitário.
- **JST-PH verticais no `F.Cu` (como na V2.0):** aumentam a altura total com os cabos plugados e dificultam encaixe em fuselagens estreitas ou sob bandejas.

### Consequências e Trade-offs
- **Prós:** Perfil vertical baixo, facilidade de crimpagem de chicotes pela equipe, encaixe flexível em diversos aeromodelos e soldagem manual viável dos passivos.
- **Contras:** Conectores SMD na face inferior (`B.Cu`) exigem boa solda nas abas mecânicas (`MP`) para não arrancar pads ao desconectar chicotes e impõem sequência de montagem em 2 etapas (ver [MANUFACTURING_AND_ONBOARDING.md](MANUFACTURING_AND_ONBOARDING.md)). A geometria externa atual (`60 × 100 mm`, corpo `60 × 90 mm` com 4 orelhas semicirculares M3) pode ser revisada para contorno retangular limpo em uma futura revisão mecânica, se desejado.

---

## ADR-07: PCB 4 Camadas `SIG-GND-GND-SIGPWR` (`JLC04161H-3313` ENIG)

### Contexto
- A placa concentra em `60 × 100 mm` um receptor GNSS multibanda `1,575 / 1,227 GHz`, um Buck chaveado `TPS54302`, cristal `16 MHz`, USB Full-Speed, 2× CAN-FD e sensores inerciais de baixo ruído.

### Decisão
Adotar PCB de **4 camadas** no stackup padrão **JLCPCB `JLC04161H-3313`** (`1,6 mm` nominal) com acabamento **ENIG**:
- **`F.Cu` (`35 µm`):** componentes ativos principais, linha RF `50 Ω` (`0,18 mm`), par USB (`0,20 mm`, gap `0,20 mm`), cristal HSE e ilhas/polígonos locais de potência (`VBAT_PROT`, `SW`, `+5V_BUCK`, `+5V`, `+3.3V`);
- **Prepreg `3313` (`0,0994 mm`, $\varepsilon_r = 4{,}05$):** acoplamento estreito entre sinais de `F.Cu` e plano de retorno;
- **`In1.Cu` (`35 µm`):** **plano `GND` contínuo** (com único recorte intencional `SMA_J401_In1_Antipad` sob o pad central de `J401`);
- **Core FR4 (`1,265 mm`, $\varepsilon_r = 4{,}6$)**;
- **`In2.Cu` (`35 µm`):** **segundo plano `GND` contínuo**, garantindo retorno imediato também para os sinais de `B.Cu` (CAN1, CAN2, MicroSD, UARTs e conectores) e forte blindagem entre faces;
- **`B.Cu` (`35 µm`):** conectores JST-PH, slot MicroSD, transceptores CAN e distribuição de trilhos;
- **336 vias de `GND`** (`0,6 / 0,3 mm`) costurando os planos de referência em toda a placa.

### Alternativas Descartadas
- **PCB 2 camadas:** inviável manter `50 Ω` em largura prática (`~3 mm` em `1,6 mm` FR4) e impossível garantir plano de retorno contínuo sob RF, Buck e IMUs simultaneamente.
- **Stackup `SIG / GND / PWR / SIG` (usado na V1 com `In2.Cu = +3V3`):** com 5 trilhos distintos na V2.1 (`+5V`, `+3.3V`, `+3.3VA`, `+5V_EXT`, `+3V3_EXT`), usar ou dividir `In2.Cu` como plano de alimentação obrigaria sinais roteados em `B.Cu` (CAN-FD, MicroSD, UARTs) a referenciar um trilho de alimentação em vez de `GND` (como ocorreu na V1) ou cruzar fendas. Manter `In1.Cu` e `In2.Cu` como planos `GND` sólidos oferece referência limpa para ambas as faces externas.
- **Acabamento HASL (padrão implícito na V1 com `Finish: None`):** irregularidade na altura do estanho dificulta o assentamento plano dos LGAs (`0,5 mm` pitch) e do `ZED-F9P` (`54` pads) na chapa aquecedora.

### Consequências e Trade-offs
- **Prós:** Excelente integridade de sinal e imunidade EMI em ambas as faces; impedância RF `50 Ω` obtida com trilha fina de `0,18 mm`; acabamento **ENIG** perfeitamente plano para soldagem de LGAs e QFP.
- **Contras:** Custo um pouco maior do que HASL 2 camadas; distribuição de alimentação feita por polígonos e trilhas dedicadas em `F.Cu`/`B.Cu` em vez de plano dedicado interno (mitigado por desacoplamento local junto a cada CI e conector).
