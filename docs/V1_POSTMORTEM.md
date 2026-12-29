# Post-Mortem de Hardware — DAS V1 (`DAS-KiCad`)

Este relatório documenta as falhas observadas em bancada nas duas unidades montadas da **DAS V1** e os defeitos identificados na revisão dos arquivos CAD do repositório de origem ([`Equipe-AeroDesign-ITA/DAS-KiCad`](https://github.com/Equipe-AeroDesign-ITA/DAS-KiCad), commit de manufatura `d0882f0`, `2025-02-27`). O objetivo é manter registro técnico das causas raiz e das regras permanentes adotadas a partir da revisão **DAS V2.1**.

Para o histórico completo de revisões (`V1.0` → `V2.0` → `V2.1`), ver [CHANGELOG.md](CHANGELOG.md).

---

## 1. Resumo da Revisão V1

- **Origem:** `Equipe-AeroDesign-ITA/DAS-KiCad` (Jan–Fev/2025, KiCad `8.0.7`, folha única A3).
- **Produção:** 2 placas soldadas manualmente pela equipe.
- **Resultado em bancada:** nenhuma placa voou. Ambas perderam de forma permanente as duas interfaces USB (MCU e GNSS), apresentaram aquecimento excessivo nos reguladores lineares e exigiram retrabalho extensivo nos `46` passivos `0402`.

### Visualização da PCB V1

| Face Superior (`F.Cu`) | Face Inferior (`B.Cu`) | Isométrica |
| :---: | :---: | :---: |
| ![DAS V1 Top](archive/images_v1/das_v1_top.png) | ![DAS V1 Bottom](archive/images_v1/das_v1_bottom.png) | ![DAS V1 Iso](archive/images_v1/das_v1_iso.png) |

*Renders gerados a partir de `DAS-KiCad/DAS_V1.kicad_pcb`. Registro fotográfico da unidade física montada pendente de arquivamento em `docs/archive/images_v1/`.*

### Parâmetros Extraídos do CAD da V1 (`d0882f0`)

| Parâmetro | Valor verificado na V1 |
| :--- | :--- |
| **Dimensões / Mecânica** | `86,05 × 51,05 mm`, 4 furos `M2` (`2,2 mm` PTH); furo superior esquerdo deslocado em `0,17 mm` (`113,58` vs. `113,75 mm`). |
| **Stackup / Acabamento** | 4 camadas (`1,58 mm`), `F.Cu / In1.Cu (GND) / In2.Cu (+3V3) / B.Cu`, prepreg `2116` (`0,11 mm`, $\varepsilon_r = 4{,}29$), acabamento indefinido (`Finish: None`). |
| **Componentes / Vias** | `85` símbolos (`86` footprints: `84` Top, `2` Bottom), **`46` passivos `0402`** vs. `6` `0603`; `137` vias totais. |
| **MCU** | `U9` `STM32F103VET6` (`LQFP-100`, `72 MHz`, Cortex-M3 sem FPU), `61/100` pinos desconectados, **sem cristal HSE**. |
| **Alimentação** | `J4` XT30 vertical → `Q1` `FDN340P` + `D5` Zener `3 V` → `U7` `LD1117S50TR` (`+5VP`) + `U8` `TPS2116DRL` (`SOT-583-8`) → `U6` `LD1117S33TR` (`+3V3`). |
| **GNSS e Sensores** | `U5` `ZED-F9P-02B` (`J1` Micro-B direto em `V_USB`, `BT1` pilha moeda, apenas `I2C1` para o MCU), `U3` `BNO055` (`0x28`, sem cristal `32 kHz`), `U2` `BMP581` (`0x46`), todos no mesmo `I2C1` e no mesmo trilho `+3V3`. |
| **Lacunas funcionais** | Sem CAN, sem `RC_IN`, sem buzzer, sem IMU redundante, sem UART MCU↔GNSS, sem TVS de entrada, sem PTCs externos. |
| **ERC / DRC** | **ERC:** `450` avisos/erros (`1` `pin_to_pin`, `418` `endpoint_off_grid`, `2` fios soltos, biblioteca `BMP581` ausente). **DRC:** `184` violações (`2` vias `0,60 < 0,65 mm`, `91` serigrafias `< 0,8 mm`, `17` serigrafias cortadas pela borda). |

---

## 2. Falhas Críticas (Bloqueantes)

### F1 — Perda da USB do MCU (`U9 STM32F103VET6` sem HSE e sem pull-up `1,5 kΩ` em `D+`)
- **Evidência:** pinos 12 (`OSC_IN`) e 13 (`OSC_OUT`) de `U9` desconectados; `USB_D+` (`PA12`, pino 71) ligado apenas ao ESD `U4` (`USBLC6-2SC6`), sem resistor de pull-up de `1,5 kΩ` para `+3V3`.
- **Causa raiz:** o barramento USB 2.0 Full-Speed exige tolerância de clock de $\pm 0{,}25\%$ (`48 MHz`). O RC interno (`HSI`, $\pm 1\text{–}2\%$) deriva com o aquecimento da placa e inviabiliza enumeração estável. Além disso, o `STM32F103` não possui pull-up interno em `USB_DP`, impedindo detecção confiável pelo host.
- **Ação na V2.1:** adoção do `STM32G474RET6` (pull-up interno em `USB_DP`) com cristal HSE externo `16 MHz 12 pF` (`Y201` + `C201`/`C202` `15 pF C0G`, trilhas `5,6–8,1 mm` sobre `GND`) e conector único USB-C (`J201`) com `R204`/`R205` (`5,1 kΩ`) e `U202`.

### F2 — Queima permanente do PHY USB do `ZED-F9P` (`V_USB` em `+5,0 V` e *back-powering*)
- **Evidência:** a rede `V_ZED_USB` ligava o pino 1 (`+5,0 V`) de `J1` (`ZED_USB_B`) diretamente ao pino 38 (`V_USB`) de `U5`, isolada do restante da alimentação.
- **Causa raiz:**
  1. Conforme o datasheet da u-blox, `V_USB` alimenta o transceptor USB interno de `3,3 V` com **Absolute Maximum Rating de `3,6 V`**. A exposição contínua a `5,0 V` degradou o óxido de porta do transceptor até a falha permanente nas duas placas;
  2. Conectar `J1` sem alimentar `+3V3` aplicava `5 V` em `V_USB` com `VCC = 0 V` (*back-powering*), violando o sequenciamento do módulo;
  3. Sem `UART1` (`TXD/RXD` desconectados), sem `~RESET` e sem `TIMEPULSE` no MCU, a perda da USB inviabilizou o diagnóstico direto via *u-center*.
- **Ação na V2.1:** USB do `ZED-F9P` desabilitada em hardware (`V_USB` pino 38 aterrado em `GND`; `USB_DM`/`USB_DP` desconectados, conforme manual de integração u-blox). Comunicação dedicada via `USART1` (`PA9`/`PA10`), `GPS_PPS` (`PA0`) e `GPS_NRST` (`PB2`), com acesso ao *u-center* por ponte serial no STM32.

### F3 — Pinagem invertida no P-MOSFET de entrada (`Q1 FDN340P`)
- **Evidência:** o esquemático usou o símbolo genérico `Simulation_SPICE:PMOS` (`1=Drain, 2=Gate, 3=Source`) associado ao footprint `SuperSOT-3` do `FDN340P`, cuja pinagem física JEDEC SOT-23 é `1=Gate, 2=Source, 3=Drain`.
- **Consequência na PCB:** `Pad 1` (Gate físico) recebeu `+12 V` direto de `J4`; `Pad 2` (Source físico) ficou ligado a `R14` (`100 kΩ`) → `GND` e ao ânodo de `D5`; `Pad 3` (Drain físico) foi ligado à entrada `+12V` de `U7`. O canal de potência ficou aberto e a tensão $V_{GS}$ aplicada (`+12 V`) excedeu o limite máximo absoluto do `FDN340P` ($\pm 8\text{ V}$).
- **Ação na V2.1:** uso do símbolo específico `Transistor_FET:AO3401A` (`1=G, 2=S, 3=D`) casado ao footprint `SOT-23`, com Zener `D102` (`BZX84C9V1`) limitando $|V_{GS}| \le 9{,}1\text{ V}$ (margem frente ao limite $\pm 12\text{ V}$ do `AO3401A`) e TVS `D103` (`SMBJ18A`).

### F4 — Reguladores lineares em cascata (`LD1117`), capacitores `0402` inadequados e mux `SOT-583-8`
- **Evidência:** `U7` (`LD1117S50TR`, `12 V → 5 V`) alimentava `U8` (`TPS2116DRL`, `SOT-583-8` de `1,6 × 1,2 mm`) e `U6` (`LD1117S33TR`, `5 V → 3,3 V`), com MLCCs `0402` (`C17 10 µF 0402` em `U7` e `C15 1 µF 0402` na saída de `U6`), sem TVS de entrada e sem PTCs externos.
- **Causa raiz:**
  1. Em LiPo 3S (`11,1–12,6 V`) a 4S (`16,8 V`), `U7` dissipava `1,5–3,0 W` (a `250 mA`) em `SOT-223` sem área térmica suficiente, entrando em limitação térmica e aquecendo o restante da placa;
  2. O `LD1117` exige capacitância de saída $\ge 10\ \mu\text{F}$ com ESR controlada (`0,1–2 Ω`) para estabilidade. `C15` (`1 µF` MLCC `0402`) estava `10×` abaixo do mínimo e com ESR muito baixa; `C17` (`10 µF 0402` sob `5 V` DC) perde `70–85%` da capacitância nominal por *DC bias*;
  3. O encapsulamento `SOT-583-8` (`0,5 mm` pitch sem terminais expostos) dificultou severamente a soldagem e inspeção manual.
- **Ação na V2.1:** Buck síncrono `U101` (`TPS54302`, `5,29 V`) + OR-ing com diodos Schottky em `SMA` (`D101`/`D104`) + LDOs estáveis com MLCC (`U102 AP7361C-33E` digital `1 A` e `U103 AP2112K-3.3` analógico `600 mA`) + PTCs `F101` (`750 mA`) e `F102` (`250 mA`).

---

## 3. Defeitos Secundários Encontrados no Esquemático V1

| ID | Ref (V1) | Defeito identificado | Impacto | Correção na V2.1 |
| :---: | :--- | :--- | :--- | :--- |
| **S1** | `D7` (`WS2812B`) | Alimentado pelo trilho `+5V` direto da USB (`J3`), não por `VSEL`/`+5VP`. | Em operação por bateria, o LED RGB ficava apagado. | `D203` (`SK6812MINI`) alimentado pelo `+5V` pós-ORing via `D205` (`1N4148W`). |
| **S2** | `I2C1_INT` e `J10` (`I2C2`) | Três pares de pull-ups em paralelo no `I2C1` (`2,2k \|\| 4,7k \|\| 4,7k = 1,14 kΩ`); `J10` sem pull-ups. | Corrente de *sink* excessiva no `I2C1`; `I2C2` inoperante sem pull-up externo. | Um único par de pull-ups `4,7 kΩ` por barramento (`I2C1`, `I2C2`, `I2C3`). |
| **S3** | `D3` (`RTK_STAT`) | LED ligado entre `RTK_STAT` e `GND`. | `RTK_STAT` do `ZED-F9P` é ativo-baixo: o LED acendia sem RTK e apagava em *RTK Fixed*. | `D402` ligado em lógica ativo-baixo (`+3.3V → D402 → R410 1 kΩ → RTK_STAT`). |
| **S4** | `D1` + `BT1` | Diodo `D1` em footprint `C_0402` (sem marcação de polaridade) + circuito de carga (`+3V3 → D1 → R8 1k → BT1`). | Alto risco de inversão de montagem e risco de recarregar célula primária não recarregável. | Pilha moeda e circuito de carga removidos (`V_BCKP` ligado em `+3.3V`). |
| **S5** | Linha RF (`J2 → U5.2`) | Sem resistor limitador `10 Ω` no Bias-T, sem DC-block `47 pF`, sem ESD RF, sem antipad sob `J2`, `L1` em `0402`. | Curto no coaxial sobrecarrega `VCC_RF`; descontinuidade de impedância e exposição a ESD. | Microstrip `50 Ω` (`0,18 mm`, `10,5 mm`), antipad em `In1.Cu`, `R401 10 Ω`, `L401 47 nH` (`0603`), `C406 47 pF C0G` e `D401` (`PESD5V0X1BA`). |
| **S6** | `NRST` e `SW2` | `NRST` sem pull-up, sem capacitor `100 nF` e sem botão; `SW2` sem pull-down externo. | Vulnerável a resets por ruído EMI e sem reset físico sem ST-Link. | `SW202` + `R208 10 kΩ` + `C213 100 nF` em `MCU_NRST`; `SW201` com `R209 1 kΩ` e `R210 10 kΩ`. |
| **S7** | `J7` (`MicroSD`) | Sem pull-ups em `CS`/`MOSI`/`MISO`; blindagem e `Card Detect` desconectados. | Risco de falha na inicialização SPI do cartão e ausência de detecção física. | Pull-ups `10 kΩ` (`CS`/`SD_DET`), `47 kΩ` (`MOSI`/`MISO`), `SD_DET` em `PC5` e carcaça aterrada. |
| **S8** | `J8` (`SWD` `2×05`) | Pitch `2,00 mm` fora do padrão ARM e colunas ímpar/par invertidas (`1:SWDIO / 2:+3V3`). | Incompatível com cabos SWD padrão; risco de erro de conexão em bancada. | Header `1×05` `2,54 mm` (`J202`) com serigrafia `3V / IO / CK / G / R`. |
| **S9** | `BNO055` + `BMP581` | `BNO055` I2C (`100 Hz` caixa-preta, *clock stretching* problemático no STM32F1), sem redundância, em `+3V3` digital. | Impossibilita EKF próprio em alta taxa e análise de vibração; acopla ruído do MicroSD nos sensores. | Dual IMU SPI (`ICM-42688-P` + `BMI088`) + `MS5611` + `IST8310` em `+3.3VA` dedicado. |

---

## 4. Problemas de DFM, Layout e Processo

1. **Montagem manual inviável:** `46` passivos `0402`, mux `TPS2116DRL` (`SOT-583-8`), acabamento superficial não especificado (`Finish: None`, resultando em HASL irregular para LGAs), dois conectores USB Micro-B frágeis e `XT30` vertical.
2. **Referência de retorno na PCB 4L:** `In2.Cu` era plano `+3V3`, obrigando sinais de `B.Cu` (MicroSD, UART, SWD) a referenciar alimentação em vez de `GND`. Apenas `137` vias na placa inteira (contra `489` na V2.1, sendo `336` de `GND`) e um furo M2 desalinhado em `0,17 mm`.
3. **Processo CAD e controle de versão:** esquemático monolítico em 1 folha A3; Gerbers exportados ignorando `450` alertas de ERC e `184` de DRC; biblioteca local `BMP581` ausente do repositório; revisão indefinida (`rev?`); arquivos `.lck` commitados; ausência de BOM com MPNs.

---

## 5. Regras Permanentes Derivadas da V1

Cada falha acima foi convertida em item obrigatório do checklist pré-Gerber ([MANUFACTURING_AND_ONBOARDING.md](MANUFACTURING_AND_ONBOARDING.md#43-checklist-pré-gerber)):

1. Conferir *Absolute Maximum Ratings* e cenários de *back-powering* em todo pino ligado a `5 V` ou `VBAT` (especialmente domínios `3,3 V` e `V_USB` do GNSS).
2. Proibir símbolos `Simulation_SPICE:*` em placas; conferir pino a pino o mapeamento símbolo ↔ footprint ↔ datasheet em todos os MOSFETs, diodos, reguladores e conectores.
3. Incluir cristal HSE externo com capacitores `C0G` sempre que houver USB Full-Speed ou CAN-FD.
4. Calcular dissipação térmica $(V_{in}-V_{out})\cdot I$ em reguladores lineares (usar Buck para quedas `> 3 V`), validar estabilidade com MLCC e garantir que cargas de voo (LED de status, rádios) sejam alimentadas pós-ORing.
5. Manter exatamente um par de pull-ups por barramento I2C (`2,2–4,7 kΩ` equivalente) e confirmar polaridade de pinos ativo-baixo (`RTK_STAT`, `~RESET`, `~CS`).
6. Padronizar passivos em `0603`+ (`HandSolder`) para montagem manual, evitar pacotes sem terminais `< 0,5 mm` desnecessários e especificar acabamento **ENIG**.
7. Não gerar Gerbers com `ERC > 0`, `DRC > 0` ou bibliotecas externas fora do repositório; manter `.gitignore` bloqueando `.lck` e backups automáticos.
