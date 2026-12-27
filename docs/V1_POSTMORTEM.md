# Post-Mortem da V1 e Evolução para o DAS V2.1

Este documento registra os problemas reais observados nos protótipos físicos do **DAS V1**, suas causas raiz e as mudanças de engenharia implementadas no **DAS V2.1** para garantir que a equipe não repita os mesmos erros em futuras revisões.

---

## 1. Resumo do Histórico da V1

- **Unidades montadas:** 2 placas **DAS V1** soldadas manualmente pela equipe.
- **Objetivo operacional na bancada:** gravar um bootloader USB no `STM32F103VET6` via ST-Link para simplificar futuras gravações por USB, e usar a porta USB dedicada do `ZED-F9P` para configurá-lo diretamente no software *u-center*.
- **Resultado real:** **nenhuma das duas placas chegou a voar.** Ambas apresentaram exatamente o mesmo padrão de falha progressiva em bancada:
  1. Logo após a soldagem e gravação do bootloader via ST-Link, o notebook reconhecia normalmente a interface USB do MCU e a interface USB do GNSS;
  2. Após pouco tempo de operação, **ambas as interfaces USB pararam de enumerar permanentemente** — a placa continuava recebendo alimentação pelo cabo USB, mas o computador deixava de reconhecer qualquer dispositivo;
  3. Além das falhas elétricas, a montagem manual foi severamente prejudicada pelo uso de muitos passivos `0402`.

<!-- TODO [IMAGEM]: Adicionar foto real da placa DAS V1 montada (vista superior e/ou detalhe dos componentes 0402 e regulador LD1117S50) em docs/images/v1_board_photo.jpg -->
> **📷 Evidência Pendente — Foto do Protótipo V1**
> - **Arquivo sugerido:** `docs/images/v1_board_photo.jpg`
> - **O que registrar:** Vista geral de uma das placas DAS V1 montadas em bancada (e, se possível, detalhe da região do MCU sem cristal e dos passivos `0402`).

---

## 2. Análise de Causa Raiz (Falhas da V1)

### 2.1 Falha 1 — Perda da USB do Microcontrolador (`STM32F103VET6`)
- **Sintoma:** Após gravar o bootloader USB via ST-Link, a USB inicialmente enumerou no notebook e depois passou a não ser mais reconhecida.
- **Causa Raiz:** O esquemático/PCB da V1 foi projetado **sem cristal oscilador externo (HSE)** nos pinos `OSC_IN`/`OSC_OUT` do `STM32F103VET6` (além da ausência de pull-up de `1,5 kΩ` em `D+`).
  - O protocolo USB 2.0 Full-Speed exige precisão de clock de **$\pm 0{,}25\%$** (`48 MHz`).
  - No `STM32F103`, o oscilador RC interno (`HSI`, precisão típica $\pm 1\%$ a $\pm 2\%$) não é suportado como fonte estável para o periférico USB e sofre deriva rápida com o aquecimento da placa (agravado pelo regulador linear quente na mesma PCB). Pequenas variações de temperatura tiram o clock completamente fora da janela de enumeração do host USB.
- **Correção na V2.1:**
  - Migração para `STM32G474RET6` (`U201`) com **cristal HSE externo `16 MHz 12 pF`** (`Y201`, `X322516MLB4SI`) + capacitores `C201/C202` (`15 pF C0G`) posicionados imediatamente junto a `PF0`/`PF1` (`OSC_IN`/`OSC_OUT`), com trilhas curtas (`8,06 mm` e `5,63 mm`) sobre plano `GND` contínuo;
  - Interface USB-C (`J201`) com resistores CC `5,1 kΩ` (`R204/R205`), proteção ESD `U202` (`USBLC6-2SC6`), par diferencial acoplado (`0,20 mm` / gap `0,20 mm`) e pull-up interno de `D+` nativo do `STM32G4`.

### 2.2 Falha 2 — Perda Permanente da USB do GNSS (`u-blox ZED-F9P`)
- **Sintoma:** A porta USB direta do `ZED-F9P` funcionou inicialmente com o *u-center* e, após pouco tempo de uso, morreu permanentemente nas duas placas montadas.
- **Causa Raiz:** No esquemático da V1, o pino 38 (**`V_USB`**) do `ZED-F9P` foi conectado **diretamente aos `+5,0 V`** do barramento `VBUS` da USB.
  - Conforme o *datasheet* e o *Integration Manual* da u-blox, o pino `V_USB` alimenta o transceptor USB interno de `3,3 V` e possui **limite máximo absoluto de `3,6 V`**.
  - Aplicar `5,0 V` contínuos em um domínio de `3,3 V` causa degradação acelerada do óxido de porta e falha irreversível do PHY USB — explicando exatamente por que funcionou por alguns minutos e depois parou de enumerar nas duas unidades.
- **Correção na V2.1:**
  - A USB interna do `ZED-F9P` foi desabilitada por arquitetura: pino 38 (`V_USB`) ligado **diretamente ao `GND`** e pinos 39/40 (`USB_DM`/`USB_DP`) deixados `NC` (conforme especificação oficial da u-blox);
  - Toda a comunicação com `U401` ocorre em `3,3 V` via `USART1` do STM32 (`PA9`/`PA10` com resistores série `R402/R403 22 Ω`), usando o próprio MCU como ponte USB-CDC ↔ UART1 quando necessário acessar o *u-center*.

### 2.3 Falha 3 — Superaquecimento e Instabilidade da Fonte (`LD1117S50`)
- **Sintoma:** Aquecimento severo do regulador de `5 V` ao alimentar a placa por bateria (~12 V).
- **Causa Raiz:** Regulador linear `LD1117S50` (SOT-223) dissipando toda a queda $(V_{BAT} - 5\text{ V}) \times I_{load}$ em calor (fácil ultrapassar `1,5–2,5 W` em 3S/4S, atingindo corte térmico), combinado com capacitores cerâmicos de ESR muito baixo fora da faixa de estabilidade de reguladores tipo `1117`.
- **Correção na V2.1:**
  - Conversor chaveado Buck síncrono **`U101 TPS54302`** (`4,5–28 V`, `3 A`, alta eficiência) gerando `+5V_BUCK ≈ 5,29 V` antes do OR-ing com USB (`D101 SS34` / `D104 SS14`);
  - Dois LDOs modernos estáveis com capacitores cerâmicos MLCC: `U102 AP7361C-33E` (`+3.3V` digital, 1 A) e `U103 AP2112K-3.3` (`+3.3VA` analógico/sensores, 600 mA);
  - Proteção de inversão de polaridade com P-MOSFET `Q101` (`AO3401A`) + Zener `D102` (`BZX84C9V1`) + TVS `D103` (`SMBJ18A`) e fusíveis PTC (`F101 750 mA` / `F102 250 mA`) nas portas externas.

### 2.4 Falha 4 — Manufaturabilidade Manual (`0402`), I2C e Linha RF
- **Problemas na V1:**
  - Uso extensivo de passivos **`0402`**, gerando retrabalho excessivo e alto risco de solda fria na montagem manual feita por estudantes;
  - Múltiplos pares de pull-ups I2C em paralelo resultando em resistência equivalente excessivamente baixa (`~1,13 kΩ`);
  - Trilha RF do GNSS sem controle de impedância, sem blindagem por vias e sem DC-block/TVS adequado.
- **Correções na V2.1:**
  - Passivos padronizados em **`0603` / `0805` / `1206`** com pads `HandSolder` (exceto `C406` `0603` padrão na linha RF);
  - Pull-ups I2C únicos de `4,7 kΩ` em cada barramento independente (`I2C1`, `I2C2`, `I2C3`);
  - PCB de 4 camadas `JLC04161H-3313` (ENIG) com linha RF `50 Ω` reta (`0,18 mm`, `~10,5 mm`), antipad `In1.Cu` sob `J401`, Bias-T (`R401`/`L401`), DC-block `C406` (`47 pF`) e TVS `D401` (`PESD5V0X1BA`).

---

## 3. Tabela Comparativa: V1 → V2.0 (Rascunho) → V2.1 (Atual)

| Aspecto | DAS V1 *(Fabricada — Falhou em Bancada)* | DAS V2.0 *(Rascunho Intermediário — Não Fabricada)* | DAS V2.1 *(Revisão Atual no Repositório)* |
| :--- | :--- | :--- | :--- |
| **Status** | 2 unidades montadas; falharam em bancada | Substituída antes da fabricação | Esquemático e Layout 4L concluídos; fabricação pendente |
| **Dimensão / Camadas** | 2 camadas | `50 × 90 mm`, 4 camadas | `60 × 100 mm` (corpo `60 × 90 mm` + 4 abas M3), 4L `GND/GND`, ENIG |
| **MCU** | `STM32F103VET6` (LQFP-100, 72 MHz, sem FPU) | `STM32G431CBT6` (LQFP-48, 128K/32K) | **`STM32G474RET6`** (LQFP-64, 170 MHz, 512K Flash / 128K SRAM) |
| **Cristal HSE** | **Ausente** (causa da falha USB do MCU) | `16 MHz` (distante do MCU) | **`16 MHz 12 pF`** (`Y201`), trilhas curtas `5,6–8,1 mm` |
| **Fonte 5 V / 3,3 V** | Linear `LD1117S50` (superaquecia) | Buck `TPS563200` + LDO único | **Buck `TPS54302`** (`5,29 V`) + OR-ing + **`AP7361C-33E`** (`+3.3V`) + **`AP2112K-3.3`** (`+3.3VA`) |
| **Proteção Externa** | Sem PTC | Sem PTC / `VBUS` não alimentava `+5V` | **PTCs `F101 750 mA`** (`+5V_EXT`) e **`F102 250 mA`** (`+3V3_EXT`) + OR-ing USB |
| **GNSS `V_USB`** | **`+5,0 V` direto** (queimou 2× `ZED-F9P`) | Divisor `3,33 V` (risco de *back-powering*) | **Aterrado em `GND`** (USB do ZED desabilitada; ponte via MCU) |
| **IMU / Sensores** | IMU básica + I2C sobrecarregado (`1,13 kΩ`) | `BNO055` (I2C) + `MS5611` + Mux `PCA9548` | **Dual IMU SPI (`ICM-42688-P` + `BMI088`)** + `MS5611` + `IST8310` em `+3.3VA` |
| **Barramento CAN** | Ausente | 1× CAN (`SN65HVD230`, conflito com `BOOT0`) | **Dual CAN-FD (`2× TCAN332D`)**: `CAN1` VESC + `CAN2` sensores |
| **Entrada RC & UI** | Ausente | Sem `RC_IN`, sem buzzer | **`RC_IN` (`J504` + ESD `U503`)**, Buzzer `BZ201`, RGB `SK6812MINI` |
| **Conectores** | Pin headers / mistos | 9× JST-PH verticais no Top | **9× JST-PH 2.0 mm SMD horizontais no `B.Cu`** + XT30 horizontal |
| **Passivos** | Maioria `0402` | `0603` | **`0603` / `0805` / `1206` (`HandSolder`)** |

---

## 4. Lições Permanentes para Futuras Revisões

1. **Sempre conferir os *Absolute Maximum Ratings* de cada domínio de tensão:** nunca assumir que um pino chamado `V_USB` aceita `5 V` sem verificar no datasheet (`ZED-F9P` exige $\le 3{,}6\text{ V}$).
2. **Nunca omitir cristal externo quando houver USB Full-Speed ou periféricos sensíveis a clock (CAN-FD / UART alta taxa):** verificar `OSC_IN`/`OSC_OUT`, capacitores de carga e retorno `GND` no checklist pré-Gerber.
3. **Respeitar o limite físico da montagem da equipe:** enquanto a soldagem for manual no laboratório, evitar passivos menores que `0603` e priorizar conectores fáceis de crimpar (`JST-PH 2,0 mm`).
4. **Testar em etapas antes de integrar:** energizar primeiro por fonte/USB limitada, medir todos os trilhos com multímetro antes de plugar bateria LiPo e validar cada subsistema com códigos de teste isolados (ver [BRINGUP_AND_VALIDATION.md](BRINGUP_AND_VALIDATION.md)).
