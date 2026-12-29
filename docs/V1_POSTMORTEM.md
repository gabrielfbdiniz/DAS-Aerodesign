# Post-Mortem Forense da DAS V1 e Evolução para o DAS V2.1

Este documento consolida a **auditoria forense completa do repositório da DAS V1** ([`Equipe-AeroDesign-ITA/DAS-KiCad`](https://github.com/Equipe-AeroDesign-ITA/DAS-KiCad), commit de manufatura `d0882f0`, `2025-02-27`), cruzada com os sintomas reais observados em bancada nos 2 protótipos montados pela equipe.

O objetivo é manter memória técnica institucional, rastrear a evolução de engenharia (**V1 → V2.0 → V2.1**) e transformar cada falha em regra permanente de projeto para futuras revisões do **AeroDesign ITA**.

> **Histórico de revisões e política de versionamento:** consulte [CHANGELOG.md](CHANGELOG.md).

---

## 1. Resumo Histórico e Especificações Reais da DAS V1

- **Repositório de origem:** `Equipe-AeroDesign-ITA/DAS-KiCad` (desenvolvida entre **17/01/2025** e **27/02/2025**, em **KiCad 8.0.7**).
- **Unidades montadas:** 2 placas **DAS V1** soldadas manualmente pela equipe.
- **Resultado em bancada:** **nenhuma das duas placas chegou a voar.** Ambas apresentaram perda progressiva e permanente das duas interfaces USB (MCU e GNSS), além de aquecimento severo na alimentação e enorme dificuldade de retrabalho manual nos `46` passivos `0402`.

### 1.1 Visualização da PCB V1 (Renders 3D + Foto Real Montada)

| Vista Superior (`F.Cu`) | Vista Inferior (`B.Cu`) | Vista Isométrica |
| :---: | :---: | :---: |
| ![DAS V1 Top](archive/images_v1/das_v1_top.png) | ![DAS V1 Bottom](archive/images_v1/das_v1_bottom.png) | ![DAS V1 Iso](archive/images_v1/das_v1_iso.png) |

*(Renders 3D gerados a partir de `DAS-KiCad/DAS_V1.kicad_pcb` via KiCad 10 CLI com os modelos 3D padrão — evidenciam os `46` passivos `0402`, os dois conectores USB Micro-B, o `XT30` vertical, o `LQFP-100` sem cristal externo e os `JST-PH` na face superior.)*

<!-- TODO [IMAGEM]: Salvar a foto real da placa DAS V1 montada em docs/archive/images_v1/das_v1_montada.jpg (mesma estrutura de docs/archive/images_v2_0/) e descomentar o bloco abaixo -->
> **📷 Foto Real da Placa Montada (A Adicionar)**
> Salve sua foto da placa V1 montada na mesma pasta dos renders da V1 (`docs/archive/images_v1/`, ao lado de `docs/archive/images_v2_0/`):
> - **Foto principal:** `docs/archive/images_v1/das_v1_montada.jpg` *(e opcionalmente `das_v1_montada_bottom.jpg` se houver foto da face inferior)*
>
> <!--
> | Render 3D (`F.Cu`) | Placa Real Montada (Bancada) |
> | :---: | :---: |
> | ![DAS V1 Render Top](archive/images_v1/das_v1_top.png) | ![DAS V1 Montada](archive/images_v1/das_v1_montada.jpg) |
> -->

### 1.2 Ficha Técnica Verificada nos Arquivos CAD da V1 (`d0882f0`)

| Parâmetro | Valor Real na DAS V1 (`DAS_V1.kicad_pcb` / `DAS_V1-job.gbrjob`) |
| :--- | :--- |
| **Ferramenta / Revisão** | KiCad `8.0.7` (folha única monolítica A3; campo *Revision* indefinido: `rev?`) |
| **Dimensões / Mecânica** | `86,05 × 51,05 mm`, 4 furos `M2` (`2,2 mm` PTH); furo superior esquerdo desalinhado em `0,17 mm` (`113,58` vs. `113,75 mm`) |
| **Stackup / Camadas** | **4 camadas** (`1,58 mm`), `F.Cu / In1.Cu (GND) / In2.Cu (+3V3) / B.Cu`, prepreg `2116` (`0,11 mm`, $\varepsilon_r = 4{,}29$), acabamento não especificado (`Finish: None`) |
| **Contagem de Peças / Vias** | `85` símbolos elétricos (`86` footprints: `84` Top, `2` Bottom), **`46` passivos `0402`** vs. apenas `6` `0603`; `137` vias totais; `787` segmentos de trilha |
| **Microcontrolador** | `U9` **`STM32F103VET6`** (`LQFP-100`, `72 MHz`, Cortex-M3 sem FPU) — **`61/100` pinos desconectados**, **sem cristal externo (HSE)** |
| **Alimentação** | `J4` XT30 vertical → `Q1` `FDN340P` + `D5` Zener `3 V` → `U7` `LD1117S50TR` (`+5VP`) + `U8` `TPS2116DRL` (`SOT-583-8`, mux USB/Bat) → `U6` `LD1117S33TR` (`+3V3`) |
| **GNSS** | `U5` **`u-blox ZED-F9P-02B`** (`J1` USB Micro-B dedicada em `V_USB`, `J2` SMA edge-mount, `BT1` pilha moeda `Keystone 2998`, `J5` RTCM `UART2`, comunicação com MCU **apenas via I2C1**) |
| **Sensores Onboard** | `U3` **`BNO055`** (`LGA-28`, I2C `0x28`, sem cristal `32 kHz`) + `U2` **`BMP581`** (`LGA-10`, I2C `0x46`) — ambos no mesmo `I2C1` do `ZED-F9P` e no mesmo trilho `+3V3` digital |
| **Storage / Comms / UI** | `J7` MicroSD (`SPI1`, Bottom), `J9` `TELE` (`SPI2`, 6P), `J6` `UART` (`USART3`, 4P), `J10` `I2C` (`I2C2`, 4P), `J8` `SWD` (`2×05` `2,00 mm`), `D7` `WS2812B`, `D2–D4` LEDs GNSS, `SW1–SW3` |
| **Ausências Arquiteturais** | **Sem CAN / CAN-FD**, **sem `RC_IN`**, **sem buzzer**, **sem dual IMU**, **sem UART1 MCU↔GNSS**, **sem PTCs externos**, **sem TVS de entrada** |
| **Qualidade ERC / DRC (KiCad)** | **ERC:** `450` mensagens (`1` erro `pin_to_pin`, `418` `endpoint_off_grid`, `2` fios soltos, biblioteca `BMP581` ausente)<br>**DRC:** `184` violações (`2` erros de via `0,60 < 0,65 mm`, `91` serigrafias ilegíveis `0,5–0,7 mm`, `17` serigrafias cortadas pela borda) |

---

## 2. Auditoria Forense de Falhas e Defeitos Encontrados na V1

Os problemas identificados no repositório `DAS-KiCad` dividem-se em três níveis: **falhas críticas bloqueantes** (responsáveis diretas pelas falhas em bancada), **defeitos de circuito secundários** (latentes no esquemático/PCB) e **falhas de manufaturabilidade, layout e processo**.

### 2.1 Falhas Críticas de Hardware (Bloqueantes)

#### F1 — Perda da USB do Microcontrolador (`U9 STM32F103VET6`: sem HSE e sem pull-up `1,5 kΩ` em `D+`)
- **Evidência na V1:** No esquemático e na PCB (`d0882f0`), os pinos 12 (`OSC_IN`) e 13 (`OSC_OUT`) de `U9` foram deixados **completamente desconectados**, e a rede `USB_D+` (`PA12`, pino 71) liga-se apenas a `U4` (`USBLC6-2SC6`), **sem resistor de pull-up externo de `1,5 kΩ` para `+3V3`**.
- **Causa Raiz:**
  1. O protocolo USB 2.0 Full-Speed exige precisão de clock de **$\pm 0{,}25\%$** (`48 MHz`). No `STM32F103`, o oscilador RC interno (`HSI`, $\pm 1\text{–}2\%$) não atende ao requisito de precisão da USB e deriva rapidamente com o aquecimento da placa (agravado pelos reguladores lineares `LD1117` quentes na mesma PCB);
  2. Diferentemente das famílias mais novas (`STM32G4`), o `STM32F103` **não possui pull-up interno de `1,5 kΩ` em `USB_DP`** — sem ele, o host USB não detecta de forma confiável a conexão do dispositivo Full-Speed.
- **Correção na V2.1:** Migração para **`STM32G474RET6`** (pull-up interno nativo em `USB_DP`) com **cristal HSE externo `16 MHz 12 pF`** (`Y201` + `C201/C202 15 pF C0G`, trilhas `5,6–8,1 mm` sobre `GND`), conector único **USB-C (`J201`)** com resistores CC `5,1 kΩ` e ESD `U202`.

#### F2 — Destruição Permanente do PHY USB do GNSS (`U5 ZED-F9P`: `V_USB` em `+5,0 V` + *Back-Powering*)
- **Evidência na V1:** A rede `V_ZED_USB` conecta o pino 1 (`VBUS = +5,0 V`) de `J1` (`ZED_USB_B`) diretamente ao pino 38 (`V_USB`) de `U5` (`ZED-F9P-02B`), totalmente isolada do restante da alimentação da placa.
- **Causa Raiz:**
  1. Pelo *datasheet* da u-blox, o pino `V_USB` alimenta o transceptor USB interno de `3,3 V` e tem **Absolute Maximum Rating de `3,6 V`**. Aplicar `5,0 V` contínuos degrada rapidamente o óxido de porta do transceptor — explicando por que o *u-center* funcionou inicialmente e depois **morreu permanentemente nas duas placas**;
  2. Como `J1` não alimentava o barramento `+3V3`, conectar apenas o cabo USB do GNSS aplicava `5 V` em `V_USB` com `VCC = 0 V` (*back-powering*), violando o sequenciamento de alimentação do módulo;
  3. Além disso, `U5` estava sem `UART1` (`TXD/RXD` pinos 42/43 `NC`), sem `~RESET` (pino 49 `NC`) e sem `TIMEPULSE` ligado ao MCU — dependendo exclusivamente do barramento `I2C1` compartilhado.
- **Correção na V2.1:** USB interna do `ZED-F9P` **desabilitada em hardware** (`V_USB` pino 38 aterrado no `GND`, `USB_DM`/`USB_DP` `NC`, conforme manual u-blox); comunicação dedicada em `3,3 V` via **`USART1` (`PA9`/`PA10`)**, **`GPS_PPS` (`PA0`)** e **`GPS_NRST` (`PB2`)**, usando o STM32 como ponte USB-CDC ↔ UART1 (`das gnss bridge`) para o *u-center*.

#### F3 — Pinagem Invertida no P-MOSFET de Entrada (`Q1 FDN340P`: Símbolo `Simulation_SPICE:PMOS` ≠ `SuperSOT-3`)
- **Evidência na V1 (descoberta na auditoria do netlist):** O esquemático usou o símbolo genérico `Simulation_SPICE:PMOS`, cuja numeração de pinos é **`1 = Drain`, `2 = Gate`, `3 = Source`**. Porém, o footprint físico `SuperSOT-3` do `FDN340P` (padrão JEDEC SOT-23) possui pinagem **`1 = Gate`, `2 = Source`, `3 = Drain`**.
- **Consequência Física na PCB:**
  - `Pad 1` (Gate físico) recebeu `+12 V` direto de `J4` (pino 2 da bateria);
  - `Pad 2` (Source físico) ficou ligado a `R14 (100 kΩ)` → `GND` e ao ânodo de `D5`;
  - `Pad 3` (Drain físico) foi para a rede `+12V` (entrada de `U7`).
  - Na prática, o canal de potência entre `J4` e `U7` ficou **aberto** e a tensão `V_GS` aplicada ao Gate (`+12 V` com `R14` ao terra) violou o limite máximo absoluto de **`V_GS(max) = ±8 V`** do `FDN340P`!
- **Correção na V2.1:** Uso do símbolo explícito **`Device:Q_PMOS_GSD`** (`1=G, 2=S, 3=D`) casado com `AO3401A` (`SOT-23`, `V_DS = -30 V`, `V_GS = ±12 V`), Zener `D102` (`BZX84C9V1`, limitando $|V_{GS}| \le 9{,}1\text{ V}$ em LiPo 4S) e TVS `D103` (`SMBJ18A`), com verificação obrigatória pino a pino contra o datasheet.

#### F4 — Fonte Linear em Cascata (`LD1117S50` → `LD1117S33`), Capacitores Incompatíveis e Mux Microscópico (`TPS2116`)
- **Evidência na V1:** Regulador linear `U7` (`LD1117S50TR`, `12 V → 5 V`) alimentando `U8` (`TPS2116DRL`, `SOT-583-8` de `1,6 × 1,2 mm`, pitch `0,5 mm`) e depois `U6` (`LD1117S33TR`, `5 V → 3,3 V`), usando apenas capacitores cerâmicos `0402` (`C17 10 µF 0402` em `U7` e **`C15 1 µF 0402`** na saída de `U6`), sem TVS na entrada e sem fusíveis PTC nas saídas externas.
- **Causa Raiz:**
  1. Em LiPo 3S (`12 V`) ou 4S (`16,8 V`), `U7` dissipava $(V_{BAT} - 5\text{ V}) \times I_{load} \approx 1{,}75\text{–}3{,}0\text{ W}$ em SOT-223 sem área térmica adequada, entrando em corte térmico e aquecendo o resto da placa;
  2. A família `LD1117` exige capacitor de saída de **`≥ 10 µF` com ESR controlada (`0,1–2 Ω`)** para estabilidade da malha de controle. `C15` (`1 µF` MLCC `0402`) estava **10× abaixo do mínimo** e com ESR ultrabaixa, além de `C17` (`10 µF 0402` @ `5 V`) perder `70–85%` da capacitância por *DC bias derating*;
  3. O mux `U8` (`TPS2116DRL`) em pacote `SOT-583-8` (`0,5 mm` pitch sem terminais expostos) era extremamente difícil de soldar e inspecionar manualmente.
- **Correção na V2.1:** Conversor chaveado Buck **`U101 TPS54302`** (`4,5–28 V`, `3 A`, `5,29 V` pré-ORing) + OR-ing simples e soldável (`D101 SS34` / `D104 SS14`) + dois LDOs modernos estáveis com MLCC (**`U102 AP7361C-33E`** digital `1 A` e **`U103 AP2112K-3.3`** analógico `600 mA`) + PTCs **`F101 750 mA`** e **`F102 250 mA`**.

---

### 2.2 Defeitos Funcionais e de Circuito Secundários (Latentes no Esquemático V1)

| ID | Subsistema / Ref | Defeito Encontrado na Auditoria da V1 | Impacto Técnico | Correção Aplicada na V2.1 |
| :---: | :--- | :--- | :--- | :--- |
| **S1** | `D7` (`WS2812B`) + `D6` (`1N4148W`) | `D7` alimentado pela rede `+5V` (saída direta da USB `J3`), **e não por `VSEL`/`+5VP`** | Em voo (alimentado apenas pela bateria `J4`), o LED RGB de status ficava **100% apagado** | `D203` (`SK6812MINI`) alimentado a partir do barramento unificado `+5V` (pós-ORing Bat/USB) via `D205` (`1N4148W`, queda `~0,65 V` garantindo $V_{IH} \approx 3{,}0\text{ V} < 3{,}3\text{ V}$ na bateria) |
| **S2** | `I2C1_INT` (`U2`, `U3`, `U5`) e `J10` (`I2C2_EXT`) | **3 pares de pull-ups em paralelo** no `I2C1` (`R10 2k2 \|\| R3 4k7 \|\| R7 4k7 = 1,136 kΩ`); `J10` (`I2C2_EXT`) **sem nenhum pull-up** | Corrente excessiva de *sink* no `I2C1` (bordas degradadas em dispositivos fracos); barramento externo `J10` inoperante sem pull-ups externos | Um único par de pull-ups `4,7 kΩ` dedicado por barramento independente (`I2C1`, `I2C2`, `I2C3`) |
| **S3** | `D3` (`RTK_STAT`, `U5` pino 20) | LED `D3` ligado para `GND` (`RTK_STAT → R12 → D3 → GND`) | O pino `RTK_STAT` do `ZED-F9P` é **ativo-baixo** (`LOW` em *RTK Fixed*). O LED ficava aceso **sem** RTK e apagava **com** RTK | `D402` ligado em lógica ativo-baixo correta (`+3.3V → D402 → R410 1 kΩ → RTK_STAT`) |
| **S4** | `D1` (`0.5A/40V`) + `BT1` (`Keystone 2998`) | Diodo `D1` usando footprint de **capacitor `C_0402`** (sem marcação de polaridade) + circuito de carga (`+3V3 → D1 → R8 1k → BT1`) | Alto risco de montar `D1` invertido; risco de carregar/danificar célula moeda caso inserida bateria primária não recarregável | Pilha moeda e circuito de carga removidos (`V_BCKP` alimentado por `+3.3V` conforme necessidade operacional; foco em *hot/warm start* confiável) |
| **S5** | Linha RF (`J2 → U5.2`, `L1`) | Sem resistor limitador `10 Ω` no Bias-T, sem DC-block `47 pF`, sem ESD RF, sem antipad em `In1.Cu` sob `J2`, sem *via fencing* e `L1` em `0402` | Curto no cabo coaxial sobrecarrega `VCC_RF`; descontinuidade de impedância sob o pad SMA e vulnerabilidade a ESD na pista | Linha `50 Ω` (`0,18 mm`, `~10,5 mm`) com antipad `In1.Cu`, Bias-T completo (`R401 10 Ω` + `L401 47 nH` `0603`), DC-block `C406` (`47 pF`) e ESD `D401` (`PESD5V0X1BA`) |
| **S6** | `NRST` (`U9.14`) e `SW2` (`OP_MODE`) | `NRST` sem pull-up externo, sem capacitor `100 nF` e sem botão de reset; `SW2` sem pull-down externo | Suscetibilidade a resets espúrios por ruído EMI/motor e impossibilidade de resetar a placa sem ST-Link | `SW202` (`RESET`) + `R208 10 kΩ` + `C213 100 nF` em `MCU_NRST`; `SW201` (`BOOT0`) com `R209 1 kΩ` e pull-down `R210 10 kΩ` |
| **S7** | `J7` (`MicroSD`) | Sem pull-ups em `CS`/`MOSI`/`MISO`, `SHIELD` e `Card Detect` desconectados | Risco de travamento na inicialização SPI do cartão e ausência de detecção de cartão inserido | Pull-ups `10 kΩ` (`CS`/`SD_DET`), `47 kΩ` (`MOSI`/`MISO`), `SD_DET` em `PC5` e blindagem aterrada |
| **S8** | `J8` (`SWD` `2×05`, `2,00 mm`) | Pitch `2,00 mm` fora do padrão ARM (`1,27 mm` ou `2,54 mm`) e colunas ímpar/par invertidas (`1:SWDIO / 2:+3V3` em vez de `1:+3V3 / 2:SWDIO`) | Incompatível com cabos SWD padrão; alto risco de inversão de fios em bancada | Header `1×05` `2,54 mm` (`J202`) com serigrafia explícita `3V / IO / CK / G / R` |
| **S9** | `U3` (`BNO055`) + `U2` (`BMP581`) | `BNO055` em I2C (fusão caixa-preta `100 Hz`, *clock stretching* problemático no STM32F1, sem cristal `32 kHz`), sem redundância e no trilho `+3V3` digital | Impossível rodar EKF próprio de alta taxa ou analisar vibração/aeroelasticidade; ruído do MicroSD acoplado aos sensores | **Dual IMU SPI (`ICM-42688-P` + `BMI088`)** + **`MS5611`** + **`IST8310`** isolados em **`+3.3VA`** e afastados da fonte/buzzer |

---

### 2.3 Problemas de Manufaturabilidade, Layout PCB e Controle de Versionamento

1. **Inviabilidade para soldagem manual (`46` peças `0402` + `SOT-583-8` + `HASL` implícito):**
   - `46` resistores/capacitores/indutor em `0402` e `U8` (`TPS2116DRL`, `1,6 × 1,2 mm`) geraram retrabalho severo e soldas frias nas duas unidades montadas;
   - Acabamento superficial não especificado (`Finish: None` no `.gbrjob`, implicando HASL), prejudicando a planaridade dos LGAs e dos 54 pads do `ZED-F9P`;
   - Dois conectores **USB Micro-B** (`J1` e `J3`) mecanicamente frágeis e `XT30` vertical (`J4`) aumentando o perfil da placa.
2. **Integridade de sinal e referência na PCB de 4 camadas:**
   - Embora a V1 já fosse 4 camadas (`86,05 × 51,05 mm`), o stackup usou `In1.Cu = GND` e **`In2.Cu = +3V3`**: sinais roteados em `B.Cu` (como SPI do MicroSD, UART e SWD) tinham referência no plano `+3V3` em vez de `GND`;
   - Apenas **`137` vias** no total (contra `489` na V2.1, sendo `336` só de `GND`), com 2 vias violando o próprio DRC (`0,60 mm < 0,65 mm`);
   - Um dos 4 furos de montagem `M2` estava deslocado `0,17 mm` fora de alinhamento.
3. **Falhas de processo, verificação (ERC/DRC) e versionamento no repositório `DAS-KiCad`:**
   - **Esquemático monolítico em 1 folha A3**, dificultando revisão por pares;
   - **ERC e DRC ignorados antes de gerar Gerbers:** `450` mensagens no ERC (`1` erro `pin_to_pin`, `418` conexões fora do grid, `2` fios desconectados) e `184` no DRC (`2` erros de via, `91` textos de serigrafia abaixo do mínimo legível `0,5–0,7 mm`, `17` serigrafias cortadas pela borda);
   - **Biblioteca externa não versionada (`BMP581`):** símbolo e footprint referenciavam uma biblioteca local ausente do repositório, quebrando a abertura limpa em outros computadores;
   - **Higiene de Git e documentação:** `README.md` com apenas 2 linhas, ausência de BOM com MPNs, sem controle de revisão no *Title Block* (`rev?`), arquivos de lock (`~DAS_V1.kicad_*.lck`) commitados no Git, histórico de commits sem rastreabilidade (`"aula GD"`, `"Mudança final (espero)"`) e migrações não commitadas entre KiCad 8/9/10 misturadas com relatórios temporários.

---

## 3. Evolução Completa do Projeto: V1 → V2.0 → V2.1

| Aspecto | DAS V1 *(Fev/2025 — Fabricada, Falhou em Bancada)* | DAS V2.0 *(Nov/2026 — Rascunho Não Fabricado)* | DAS V2.1 *(Atual — Validada `ERC=0 / DRC=0`)* |
| :--- | :--- | :--- | :--- |
| **Repositório / CAD** | `DAS-KiCad` (`d0882f0`), KiCad `8.0.7`, 1 folha A3 | `DAS-Aerodesign` (`95dac04`), KiCad `9/10`, 6 folhas | `DAS-Aerodesign` (`3eb049a`+), **KiCad 10**, 6 folhas hierárquicas |
| **Dimensão / Mecânica** | `86,05 × 51,05 mm`, 4× M2 (1 furo desalinhado) | `50,0 × 90,0 mm`, 4× M3 | **`60,0 × 100,0 mm`** (corpo `60 × 90 mm` + 4 abas M3, `50 × 90 mm`) |
| **Stackup / Acabamento** | 4L `SIG / GND / +3V3 / SIG` (`2116`), `Finish: None` | 4L `SIG / GND / PWR / SIG` | **4L `SIG / GND / GND / SIG+PWR`** (`JLC04161H-3313`), **ENIG**, `489` vias (`336` `GND`) |
| **MCU** | `STM32F103VET6` (`LQFP-100`, `72 MHz`, sem FPU, `61` pinos NC) | `STM32G431CBT6` (`LQFP-48`, `128K/32K`, conflito `BOOT0/CAN`) | **`STM32G474RET6`** (`LQFP-64`, `170 MHz`, `512K/128K`, FPU+CORDIC+FMAC, `63/64` pinos úteis) |
| **Cristal HSE & USB** | **Sem HSE**, sem pull-up `1,5 kΩ` em `D+`, 2× Micro-B | HSE `16 MHz` (distante do MCU), USB-C | **HSE `16 MHz 12 pF`** (`5,6–8,1 mm`), **USB-C único (`J201`)** + ESD + pull-up interno |
| **Proteção de Entrada** | `Q1 FDN340P` (**pinagem invertida** `1=D/2=G/3=S`), sem TVS | P-MOSFET + TVS | **`Q101 AO3401A`** (`Q_PMOS_GSD` validado) + Zener `9,1 V` + TVS **`SMBJ18A`** |
| **Fonte 5 V / 3,3 V** | Linear `LD1117S50` → `TPS2116` → `LD1117S33` (`0402` MLCC) | Buck `TPS563200` + LDO único (`VBUS` não alimentava `+5V`) | **Buck `TPS54302`** (`5,29 V`) + OR-ing (`SS34`/`SS14`) + **`AP7361C-33E`** (`+3.3V`) + **`AP2112K-3.3`** (`+3.3VA`) |
| **Proteção Externa** | Sem PTC | Sem PTC | **PTCs `F101 750 mA`** (`+5V_EXT`) e **`F102 250 mA`** (`+3V3_EXT`) |
| **GNSS & RF** | `ZED-F9P` (`V_USB = +5V`, só I2C1, sem PPS/NRST no MCU, RF sem `10 Ω`/DC-block/ESD/antipad, LED RTK invertido) | `ZED-F9P` (`V_USB` divisor `3,33 V` — risco de *back-powering*) | **`ZED-F9P-02B`** (**`V_USB = GND`**, `USART1` + `PPS` + `NRST`, RF `50 Ω` + antipad + `10 Ω` + `47 pF` + ESD, LED RTK ativo-baixo) |
| **Sensores Onboard** | `BNO055` (I2C) + `BMP581` (I2C `1,13 kΩ` sobrecarregado, `+3V3` digital) | `BNO055` + `MS5611` + Mux `PCA9548` | **Dual IMU SPI (`ICM-42688-P` + `BMI088`)** + **`MS5611`** + **`IST8310`** em **`+3.3VA`** |
| **Barramento CAN** | Ausente | 1× CAN (`SN65HVD230`, conflito `BOOT0`) | **Dual CAN-FD (`2× TCAN332D`)**: `CAN1` VESC + `CAN2` nós sensores + terminação split |
| **Rádio RC & UI** | Sem `RC_IN`, sem buzzer, `WS2812B` morto na bateria | Sem `RC_IN`, sem buzzer | **`RC_IN` (`J504` + ESD)**, Buzzer **`BZ201`**, RGB **`SK6812MINI`** (pós-ORing) |
| **Conectores & Passivos** | 4× JST-PH Top, XT30 vertical, SWD `2×05` fora padrão, **`46× 0402`** | 9× JST-PH verticais no Top, `0603` | **9× JST-PH SMD horizontais no `B.Cu`**, XT30 horizontal, SWD `1×05`, **`0603/0805/1206 HandSolder`** |
| **ERC / DRC / Docs** | ERC `450` / DRC `184` / README 2 linhas / sem MPNs | Em construção | **`ERC = 0` / `DRC = 0`** / BOM com MPNs / ADRs / Pinout canônico / Bring-up / Firmware Zephyr |

---

## 4. Lições Permanentes Transformadas em Regras de Projeto

Cada falha da V1 foi convertida em uma regra verificável no checklist pré-Gerber ([MANUFACTURING_AND_ONBOARDING.md](MANUFACTURING_AND_ONBOARDING.md#43-checklist-obrigatório-pré-gerber-antes-de-pedir-nova-revisão)):

1. **Conferência obrigatória de *Absolute Maximum Ratings* e *Back-Powering*:** nunca ligar um pino rotulado `V_USB` ou `IO` a `5 V` sem confirmar o limite absoluto no datasheet (`ZED-F9P` exige `≤ 3,6 V`), e nunca alimentar um pino isolado de um CI enquanto seu `VCC` principal pode estar em `0 V`.
2. **Proibição de símbolos genéricos de simulação em PCB (`Simulation_SPICE:*`) e conferência física de pinagem:** sempre usar símbolos com ordem de pinos explícita (ex.: `Device:Q_PMOS_GSD`) e validar **cada pino de MOSFETs, diodos, reguladores e conectores** contra o desenho mecânico do datasheet antes de fechar o layout.
3. **Clock externo obrigatório para USB Full-Speed e barramentos síncronos:** nunca omitir cristal HSE quando houver USB FS ou CAN-FD; verificar também requisitos de pull-up de `D+` e capacitores de carga `C0G`.
4. **Respeitar ESR, *DC bias derating* e limites térmicos na alimentação:** calcular dissipação térmica $(V_{in}-V_{out})\cdot I$ de reguladores lineares (usar Buck para quedas `> 3 V`), evitar `LD1117` com cerâmicos `0402` e validar que todos os periféricos críticos de voo (como LEDs de status e rádio) estejam pendurados no barramento **pós-ORing**, não apenas na USB.
5. **Um par de pull-ups por barramento I2C e polaridade verificada em pinos ativo-baixo:** somar sempre os pull-ups em paralelo no esquemático (alvo `2,2–4,7 kΩ` total) e conferir no datasheet se pinos de status (`RTK_STAT`, `~RESET`, `~CS`) são *active-low* ou *active-high*.
6. **DFM para montagem manual universitária:** enquanto a montagem for manual na equipe, padronizar passivos em **`0603`+ (`HandSolder`)**, evitar pacotes sem terminais `< 0,5 mm` desnecessários (como `SOT-583-8`), especificar acabamento **ENIG** para LGAs e evitar footprints trocados (como diodo em `C_0402`).
7. **Zero tolerância a `ERC > 0`, `DRC > 0` e bibliotecas externas não versionadas:** não exportar Gerbers com erros/avisos ignorados; toda biblioteca customizada (símbolo + footprint) deve estar versionada dentro do próprio repositório.
8. **Controle de versionamento disciplinado:** esquemático hierárquico, revisão explícita no *Title Block* e na serigrafia, `.gitignore` bloqueando arquivos `.lck` e backups automáticos, BOM completa com MPNs e registro formal em [CHANGELOG.md](CHANGELOG.md).
