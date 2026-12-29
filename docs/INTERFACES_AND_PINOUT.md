# Referência Única de Interfaces, Pinagem e Alimentação — DAS V2.1

> **Fonte única de verdade (Hardware ↔ Firmware ↔ Chicotes):** Todas as tabelas abaixo foram extraídas diretamente dos esquemáticos e da PCB da revisão **DAS V2.1** (`hardware/DAS_V2.kicad_sch` e `hardware/DAS_V2.kicad_pcb`). Qualquer outro documento do repositório deve referenciar esta página em vez de duplicar pinagens.

---

## 1. Requisitos Críticos de Inicialização (Firmware)

Antes de habilitar periféricos de comunicação no `STM32G474RET6` (`U201`), o firmware **deve** respeitar 4 regras de hardware:

1. **Desabilitar pull-downs *Dead-Battery* do UCPD (`PB4` e `PB6`):**
   - No reset, o `STM32G474` ativa pull-downs internos de `5,1 kΩ` em `PB6` (`CAN1_TX`) e `PB4` (`CAN2_TX`). Como `TXD = LOW` coloca os transceptores `U501`/`U502` (`TCAN332D`) em estado **dominante** (travando ambos os barramentos CAN), execute no início do `main()` logo após `HAL_Init()`:
     ```c
     HAL_PWREx_DisableUCPDDeadBattery(); // PWR->CR3 |= PWR_CR3_UCPD_DBDIS;
     ```
2. **Debug em modo SWD apenas (sem JTAG):**
   - Libera `PA15` (`I2C1_SCL`), `PB3` (`CAN2_RX`) e `PB4` (`CAN2_TX`), mantendo `PA13` (`SWDIO`) e `PA14` (`SWCLK`) no header `J202`.
3. **Alocação de memória DMA:**
   - Alocar **todos os buffers DMA** (`SPI1`, `SPI2`, `USART1/2/3`, `LPUART1`, `USB`) em **`SRAM1 + SRAM2`** (`0x2000 0000`, `96 KB`). Reservar **`CCM SRAM`** (`0x1000 0000`, `32 KB`) para *stacks* e matrizes do EKF (não acessível pelo controlador DMA).
4. **Inicialização SPI do Acelerômetro do `BMI088` (`U302`):**
   - O pino `PS` de `U302` está em `GND` (modo SPI), mas o acelerômetro do `BMI088` inicializa internamente em modo I2C após *power-on*. O driver precisa gerar uma **transição *dummy* de subida em `BMI_ACC_CS` (`PC6`)** antes da primeira transação SPI com o acelerômetro (ex.: leitura *dummy* de chip ID).

---

## 2. Mapeamento Completo do MCU (`U201` — `STM32G474RET6`, LQFP-64)

| Pino | Nome MCU | Rede no KiCad | Periférico | AF | Direção / Tipo | Observações Críticas |
| :---: | :---: | :--- | :--- | :---: | :---: | :--- |
| 1 | `VBAT` | `+3.3V` | Alimentação | — | Power | Ligado direto a `+3.3V` (sem pilha RTC) |
| 2 | `PC13` | `MCU_LED_STATUS` | GPIO | — | Output | LED azul `D202` (**ativo em `HIGH`** via `R202 1 kΩ`) |
| 3 | `PC14` | `IMU1_INT1` | EXTI14 | — | Input | Interrupção `INT1` da `ICM-42688-P` (`U301`) |
| 4 | `PC15` | `BMI_ACC_INT` | EXTI15 | — | Input | Interrupção `INT1` (Accel) do `BMI088` (`U302`) |
| 5 | `PF0` | `OSC_IN` | RCC HSE | — | Analog | Cristal `16 MHz 12 pF` (`Y201`) + `C201 15 pF` |
| 6 | `PF1` | `OSC_OUT` | RCC HSE | — | Analog | Cristal `16 MHz 12 pF` (`Y201`) + `C202 15 pF` |
| 7 | `PG10` | `MCU_NRST` | Reset | — | I/O | `SW202` + `R208 10 kΩ` pull-up + `C213 100 nF` + `J202` pino 5 |
| 8 | `PC0` | `EXP_RX` | `LPUART1_RX` | `AF8` | Input (`FT_a`) | `J506` pino 3 via `R514 100 Ω` (5V-tolerante) |
| 9 | `PC1` | `EXP_TX` | `LPUART1_TX` | `AF8` | Output (`FT_a`) | `J506` pino 2 via `R513 100 Ω` (5V-tolerante) |
| 10 | `PC2` | `BMI_GYR_INT` | EXTI2 | — | Input | Interrupção `INT3` (Gyro) do `BMI088` (`U302`) |
| 11 | `PC3` | `MAG_DRDY` | EXTI3 | — | Input | `DRDY` do magnetômetro `IST8310` (`U304`) |
| 12 | `PA0` | `GPS_PPS` | `TIM2_CH1` / EXTI0 | `AF1` | Input | `TIMEPULSE` de `U401` (`ZED-F9P`) + LED `D403` (`R407 1,5 kΩ`) |
| 13 | `PA1` | `BUZZER_PWM` | `TIM2_CH2` / `TIM5_CH2` | `AF1`/`AF2` | Output | Gate de `Q201` (`AO3400A`) via `R206 100 Ω` / `R207 100 kΩ` → `BZ201` |
| 14 | `PA2` | `TELE_TX` | `USART2_TX` | `AF7` | Output (`FT_a`) | `J505` pino 2 via `R511 100 Ω` (Telemetria RF) |
| 15 | `VSS` | `GND` | Alimentação | — | Ground | Plano `GND` |
| 16 | `VDD` | `+3.3V` | Alimentação | — | Power | Desacoplamento local (`C203–C208`) |
| 17 | `PA3` | `TELE_RX` | `USART2_RX` | `AF7` | Input (`FT_a`) | `J505` pino 3 via `R512 100 Ω` (Telemetria RF) |
| 18 | `PA4` | `SD_CS` | GPIO (`SPI1`) | — | Output | Chip Select MicroSD (`J501`, pull-up `R501 10 kΩ`) |
| 19 | `PA5` | `SD_CLK` | `SPI1_SCK` | `AF5` | Output | Clock MicroSD (`J501` pino 5) |
| 20 | `PA6` | `SD_MISO` | `SPI1_MISO` | `AF5` | Input | `DAT0` MicroSD (`J501` pino 7, pull-up `R504 47 kΩ`) |
| 21 | `PA7` | `SD_MOSI` | `SPI1_MOSI` | `AF5` | Output | `CMD` MicroSD (`J501` pino 3, pull-up `R502 47 kΩ`) |
| 22 | `PC4` | `I2C2_SCL` | `I2C2_SCL` | `AF4` | Open-Drain | `J301` pino 2 (pull-up `R309 4,7 kΩ` → `+3V3_EXT`) |
| 23 | `PC5` | `SD_DET` | GPIO / EXTI5 | — | Input | Card Detect `J501` pino 9 (pull-up `R505 10 kΩ`, fecha a `GND` com cartão) |
| 24 | `PB0` | `RGB_LED_DIN` | `TIM3_CH3` (PWM+DMA) | `AF2` | Output | `D203` (`SK6812MINI`) via `R203 220 Ω` (`VDD` via `D205 1N4148W` → `~4,30 V`) |
| 25 | `PB1` | `MAG_RST` | GPIO | — | Output | Reset ativo-baixo `~RST` do `IST8310` (`U304`, pull-up `R304 10 kΩ`) |
| 26 | `PB2` | `GPS_NRST` | GPIO | — | Output | Reset ativo-baixo `~RESET_N` do `ZED-F9P` (`U401`, pull-up `R405 10 kΩ`) |
| 27 | `VSSA` | `GND` | Alimentação Analógica | — | Ground | Plano `GND` |
| 28 | `VREF+` | `VDDA` | Referência Analógica | — | Power | Filtrado por `FB201 600 Ω` (`+3.3VA`) + `C210 100 nF` + `C211 1 µF` |
| 29 | `VDDA` | `VDDA` | Alimentação Analógica | — | Power | Filtrado por `FB201 600 Ω` (`+3.3VA`) + `C210 100 nF` + `C211 1 µF` |
| 30 | `PB10` | `RC_TX` | `USART3_TX` | `AF7` | Output (`TT_a`) | `J504` pino 2 via `R509 1 kΩ` + ESD `U503` em `+3.3V` (**`3,3 V` estrito — NÃO 5 V-tolerante**) |
| 31 | `VSS` | `GND` | Alimentação | — | Ground | Plano `GND` |
| 32 | `VDD` | `+3.3V` | Alimentação | — | Power | Desacoplamento local |
| 33 | `PB11` | `RC_RX` | `USART3_RX` / `TIM2_CH4` | `AF7`/`AF1` | Input (`TT_a`) | `J504` pino 3 via `R510 1 kΩ` + ESD `U503` em `+3.3V` (`RXINV` SBUS/CPPM; **`3,3 V` estrito — NÃO 5 V-tolerante**) |
| 34 | `PB12` | `IMU1_CS` | GPIO (`SPI2`) | — | Output | CS da `ICM-42688-P` (`U301`, pull-up `R301 10 kΩ` → `+3.3VA`) |
| 35 | `PB13` | `IMU_SCK` | `SPI2_SCK` | `AF5` | Output | Clock SPI compartilhado por `U301` e `U302` |
| 36 | `PB14` | `IMU_MISO` | `SPI2_MISO` | `AF5` | Input | MISO `U301` direto + `U302 SDO1/SDO2` via `R307/R308 22 Ω` |
| 37 | `PB15` | `IMU_MOSI` | `SPI2_MOSI` | `AF5` | Output | MOSI SPI compartilhado por `U301` e `U302` |
| 38 | `PC6` | `BMI_ACC_CS` | GPIO (`SPI2`) | — | Output | CS Acelerômetro `BMI088` (`U302 CSB1`, pull-up `R305 10 kΩ` → `+3.3VA`) |
| 39 | `PC7` | `BMI_GYR_CS` | GPIO (`SPI2`) | — | Output | CS Giroscópio `BMI088` (`U302 CSB2`, pull-up `R306 10 kΩ` → `+3.3VA`) |
| 40 | `PC8` | `I2C3_SCL` | `I2C3_SCL` | `AF8` | Open-Drain | `J302` pino 2 (pull-up `R311 4,7 kΩ` → `+3V3_EXT`) |
| 41 | `PC9` | `I2C3_SDA` | `I2C3_SDA` | `AF8` | Open-Drain | `J302` pino 3 (pull-up `R312 4,7 kΩ` → `+3V3_EXT`) |
| 42 | `PA8` | `I2C2_SDA` | `I2C2_SDA` | `AF4` | Open-Drain | `J301` pino 3 (pull-up `R310 4,7 kΩ` → `+3V3_EXT`) |
| 43 | `PA9` | `GPS_RX` | `USART1_TX` | `AF7` | Output | Envia para `RXD` de `U401` (`ZED-F9P` pino 43 via `R403 22 Ω`) |
| 44 | `PA10` | `GPS_TX` | `USART1_RX` | `AF7` | Input | Recebe de `TXD` de `U401` (`ZED-F9P` pino 42 via `R402 22 Ω`) |
| 45 | `PA11` | `USB_DM` | `USB_DM` | Dedicado | I/O Diff | Via ESD `U202` (`USBLC6-2SC6`) → `J201` USB-C |
| 46 | `PA12` | `USB_DP` | `USB_DP` | Dedicado | I/O Diff | Via ESD `U202` (`USBLC6-2SC6`) → `J201` USB-C (pull-up interno) |
| 47 | `VSS` | `GND` | Alimentação | — | Ground | Plano `GND` |
| 48 | `VDD` | `+3.3V` | Alimentação | — | Power | Desacoplamento local |
| 49 | `PA13` | `SWDIO` | SWD | `AF0` | I/O | `J202` pino 2 (Debug/Gravação) |
| 50 | `PA14` | `SWCLK` | SWD | `AF0` | Input | `J202` pino 3 (Debug/Gravação) |
| 51 | `PA15` | `I2C1_SCL` | `I2C1_SCL` | `AF4` | Open-Drain | Onboard `U303` + `U304` (pull-up `R302 4,7 kΩ` → `+3.3VA`; **desabilitar JTAG**) |
| 52 | `PC10` | `SPI3_SCK` | `SPI3_SCK` | `AF6` | Output | `J303` pino 2 via `R313 33 Ω` |
| 53 | `PC11` | `SPI3_MISO` | `SPI3_MISO` | `AF6` | Input | `J303` pino 3 via `R314 33 Ω` |
| 54 | `PC12` | `SPI3_MOSI` | `SPI3_MOSI` | `AF6` | Output | `J303` pino 4 via `R315 33 Ω` |
| 55 | `PD2` | `SPI3_CS` | GPIO (`SPI3`) | — | Output | `J303` pino 5 (pull-up `R316 10 kΩ` → `+3V3_EXT`) |
| 56 | `PB3` | `CAN2_RX` | `FDCAN3_RX` | `AF11` | Input | `U502` pino 4 (`TCAN332D` → `J503`; **desabilitar JTAG**) |
| 57 | `PB4` | `CAN2_TX` | `FDCAN3_TX` | `AF11` | Output | `U502` pino 1 (**requer `UCPD_DBDIS=1` e desabilitar JTAG**) |
| 58 | `PB5` | `CAN1_RX` | `FDCAN2_RX` | `AF9` | Input | `U501` pino 4 (`TCAN332D` → `J502` VESC) |
| 59 | `PB6` | `CAN1_TX` | `FDCAN2_TX` | `AF9` | Output | `U501` pino 1 (**requer `UCPD_DBDIS=1`**) |
| 60 | `PB7` | `I2C1_SDA` | `I2C1_SDA` | `AF4` | Open-Drain | Onboard `U303` + `U304` (pull-up `R303 4,7 kΩ` → `+3.3VA`) |
| 61 | `PB8` | `BOOT0` | Bootloader | — | Input | `SW201` (via `R209 1 kΩ` → `+3.3V`) + pull-down `R210 10 kΩ` → `GND` |
| 62 | `PB9` | `NC` | Livre | — | — | Único GPIO não conectado (disponível para futuras revisões) |
| 63 | `VSS` | `GND` | Alimentação | — | Ground | Plano `GND` |
| 64 | `VDD` | `+3.3V` | Alimentação | — | Power | Desacoplamento local |

---

## 3. Pinout Completo de Todos os Conectores (Guia de Chicotes)

> **Convenção geral dos 9 conectores JST-PH (`B.Cu`):** Todos possuem **`GND` no último pino** (pino 4 nos conectores de 4 vias; pino 6 no conector de 6 vias `J303`) e alimentação (`+5V_EXT`, `+3V3_EXT` ou `NC`) no **pino 1**. A legenda está impressa em `B.SilkS` ao lado de cada conector — sempre confira antes de plugar um chicote novo.

### 3.1 Conectores da Face Superior (`F.Cu`)

| Ref | Modelo / MPN | Função | Pinagem Completa | Tensão / Proteção | Cuidados de Montagem e Uso |
| :---: | :--- | :--- | :--- | :--- | :--- |
| **`J101`** | `AMASS XT30PW-M` (Horizontal) | Entrada Bateria LiPo 2S–4S | **Pad 1 (`-`):** `GND`<br>**Pad 2 (`+`):** `VBAT_RAW` | `7,4–16,8 V` (máx. abs. `18 V` TVS `D103`); P-MOSFET `Q101` contra inversão | **Não exceder LiPo 4S (`16,8 V`)** (`SMBJ18A` conduz em `~18–20 V`). Conferir marcação `+`/`-` no corpo do XT30 antes de soldar. |
| **`J201`** | `GCT USB4105-GF-A` (USB-C 16P) | USB 2.0 FS (CLI, CDC, DFU, ponte *u-center*) | `A1/A12/B1/B12/SH`: `GND`<br>`A4/A9/B4/B9`: `VBUS`<br>`A5/B5`: `CC1/CC2` (`5,1 kΩ`→`GND`)<br>`A6/B6`: `USB_DP`, `A7/B7`: `USB_DM` | `5 V` via OR-ing `D104` (`SS14`, 1 A) + ESD `U202` (`USBLC6-2SC6`) | Pode ficar conectado junto com bateria sem retorno de corrente para o PC. Em bancada só via USB, `+5V ≈ 4,6 V`. |
| **`J202`** | PinHeader `1×05` `2,54 mm` Vertical | Debug / Gravação SWD (ST-Link) | **1:** `+3.3V`<br>**2:** `SWDIO` (`PA13`)<br>**3:** `SWCLK` (`PA14`)<br>**4:** `GND`<br>**5:** `MCU_NRST` (`PG10`) | `+3,3 V` direto (sem PTC) | Serigrafia `F.SilkS`: `3V / IO / CK / G / R`. Não alimentar a placa pelo pino `3.3V` do ST-Link se já houver USB/bateria; usar apenas como referência `VTref` (ou desligar as demais fontes). |
| **`J401`** | `Amphenol 132289` (SMA Fêmea Borda) | Antena GNSS Multibanda L1/L2 | **Centro (1):** `RF_IN_50R`<br>**Blindagem (2):** `GND` | Bias-T ativo `3,3 V` via `R401 10 Ω` + `L401 47 nH`; ESD `D401` (`PESD5V0X1BA`) | Usar antena **ativa L1/L2 `3,3 V`** (`50 Ω`). Evitar curto no cabo coaxial (limitado por `R401 10 Ω`). |

### 3.2 Conectores da Face Inferior (`B.Cu`)

| Ref | Modelo / MPN | Função | Pino 1 | Pino 2 | Pino 3 | Pino 4 | Pino 5 | Pino 6 | Proteção | Cuidados de Chicote |
| :---: | :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- | :--- |
| **`J301`** | `JST S4B-PH-SM4-TB` | `I2C2` (`I2C_EXT1`) | `+3V3_EXT` | `I2C2_SCL` (`PC4`) | `I2C2_SDA` (`PA8`) | `GND` | — | — | PTC `F102` (`250 mA`), pull-ups `4,7 kΩ` (`R309/R310`) | Cabos curtos (`< 30 cm`); não conectar sensores `5 V` sem conversor lógico. |
| **`J302`** | `JST S4B-PH-SM4-TB` | `I2C3` (`I2C_EXT2`) | `+3V3_EXT` | `I2C3_SCL` (`PC8`) | `I2C3_SDA` (`PC9`) | `GND` | — | — | PTC `F102` (`250 mA`), pull-ups `4,7 kΩ` (`R311/R312`) | Barramento independente de `J301` (permite dois sensores com mesmo endereço I2C). |
| **`J303`** | `JST S6B-PH-SM4-TB` | `SPI3` (`SPI_EXP`) | `+3V3_EXT` | `SPI3_SCK` (`PC10`) | `SPI3_MISO` (`PC11`) | `SPI3_MOSI` (`PC12`) | `SPI3_CS` (`PD2`) | `GND` | PTC `F102` (`250 mA`), série `33 Ω` (`R313–R315`), pull-up CS `10 kΩ` (`R316`) | Apenas dispositivos `3,3 V`. Manter chicote curto e trançado com `GND`. |
| **`J402`** | `JST S4B-PH-SM4-TB` | `RTCM` (`ZED-F9P UART2`) | `+3V3_EXT` | `RTCM_TX` (`U401` p.27) | `RTCM_RX` (`U401` p.26) | `GND` | — | — | PTC `F102` (`250 mA`), série `100 Ω` (`R408/R409`) | **Nível `3,3 V` estrito** (vai direto ao `ZED-F9P`). Cruzar `TX↔RX` com o rádio de correção RTCM. |
| **`J501`** | `Hirose DM3AT-SF-PEJM5` | Slot MicroSD (`SPI1`) | `NC` (DAT2) | `SD_CS` (`PA4`) | `SD_MOSI` (`PA7`) | `+3.3V` | `SD_CLK` (`PA5`) | `GND` | Pull-ups `10 kΩ` (`CS`/`DET`), `47 kΩ` (`MOSI`/`MISO`); `C501/C502` | Pinos 7–10: `7: SD_MISO (PA6)`, `8: NC`, `9: SD_DET (PC5)`, `10/SH: GND`. Cartão FAT32/exFAT formatado em bloco padrão. |
| **`J502`** | `JST S4B-PH-SM4-TB` | **`CAN1` (VESC / `FDCAN2`)** | **`NC`** | **`CAN1_L`** | **`CAN1_H`** | `GND` | — | — | TVS `D501` (`NUP2105L`), split `120 Ω` (`JP501/JP502`) | **⚠️ ATENÇÃO VESC:** Pino 1 é `NC` de propósito para **nunca ligar o 5 V do VESC no DAS**. Conferir a serigrafia do seu modelo de VESC antes de crimpar (alguns VESCs usam `2:CANH / 3:CANL`, exigindo cruzar os fios `2` e `3` no chicote!). Se DAS e VESC compartilharem a mesma bateria de propulsão, avaliar usar apenas `CAN1_H/CAN1_L` para evitar *ground loop* de alta corrente. |
| **`J503`** | `JST S4B-PH-SM4-TB` | **`CAN2` (Expansão / `FDCAN3`)** | `+5V_EXT` | **`CAN2_L`** | **`CAN2_H`** | `GND` | — | — | PTC `F101` (`750 mA`), TVS `D502` (`NUP2105L`), split `120 Ω` (`JP503/JP504`) | Destinado à rede de nós CAN (Pitots distribuídos, deflexão de superfícies, esforço estrutural). Respeitar limite total de `750 mA` em `+5V_EXT`. |
| **`J504`** | `JST S4B-PH-SM4-TB` | **`RC_IN` (`USART3` / `TIM2_CH4`)** | `+5V_EXT` | `RC_TX` (`PB10`) | `RC_RX` (`PB11`) | `GND` | — | — | PTC `F101` (`750 mA`), ESD `U503` (`USBLC6-2SC6` em **`+3.3V`**), série **`1 kΩ`** (`R509/R510`) | **⚠️ Lógica `3,3 V` estrita:** `PB10`/`PB11` são pinos `TT_a` (máx. `3,6 V`, **NÃO 5 V-tolerantes**). Suporta `SBUS` (`RXINV`), `CRSF`/`ELRS` e `CPPM` `3,3 V`. **Não** ligar sinal lógico `5 V` sem divisor externo e **não** recebe canais PWM paralelos individuais. |
| **`J505`** | `JST S4B-PH-SM4-TB` | **`TELEM_RF` (`USART2`)** | `+5V_EXT` | `TELE_TX` (`PA2`) | `TELE_RX` (`PA3`) | `GND` | — | — | PTC `F101` (`750 mA`), série `100 Ω` (`R511/R512`), pinos `5V`-tolerantes | Para rádio de telemetria (XBee / SiK / LoRa). Cruzar `TELE_TX → RX` do rádio e `TELE_RX ← TX` do rádio. Se usar XBee `3,3 V`, usar regulador local no módulo adaptador (não ligar `3,3 V` em `+5V_EXT`). |
| **`J506`** | `JST S4B-PH-SM4-TB` | **`UART_EXP` (`LPUART1`)** | `+5V_EXT` | `EXP_TX` (`PC1`) | `EXP_RX` (`PC0`) | `GND` | — | — | PTC `F101` (`750 mA`), série `100 Ω` (`R513/R514`), pinos `5V`-tolerantes | Expansão serial genérica (ex.: telemetria secundária, placa auxiliar). Cruzar `TX ↔ RX`. |

---

## 4. Endereços I2C, Chip Selects SPI, Jumpers e Interface de Usuário

### 4.1 Mapa de Barramentos I2C

| Barramento | Pinos MCU | Pull-ups | Dispositivos / Portas | Endereço 7-bit | Observações |
| :--- | :---: | :---: | :--- | :---: | :--- |
| **`I2C1`** (Onboard) | `PA15` (SCL) / `PB7` (SDA) | `R302/R303` (`4,7 kΩ` → `+3.3VA`) | `U303` **MS5611-01BA** (Barômetro) | **`0x77`** | `CSB` (pinos 4/5) = `GND`, `PS` (pino 2) = `+3.3VA` |
| **`I2C1`** (Onboard) | `PA15` (SCL) / `PB7` (SDA) | `R302/R303` (`4,7 kΩ` → `+3.3VA`) | `U304` **IST8310** (Magnetômetro) | **`0x0C`** | `CAD0`/`CAD1` (pinos 5/6) = `GND`; `MAG_RST`=`PB1`, `MAG_DRDY`=`PC3` |
| **`I2C2`** (Externo 1) | `PC4` (SCL) / `PA8` (SDA) | `R309/R310` (`4,7 kΩ` → `+3V3_EXT`) | Conector `J301` | Livre | Sensores externos `3,3 V` |
| **`I2C3`** (Externo 2) | `PC8` (SCL) / `PC9` (SDA) | `R311/R312` (`4,7 kΩ` → `+3V3_EXT`) | Conector `J302` | Livre | Sensores externos `3,3 V` |

### 4.2 Mapa de Barramentos SPI e Chip Selects

| Barramento | Pinos SCK / MISO / MOSI | Dispositivo | Pino CS | Pull-up CS | Interrupções / Controle |
| :--- | :--- | :--- | :---: | :---: | :--- |
| **`SPI1`** | `PA5` / `PA6` / `PA7` | `J501` **MicroSD** | `PA4` (`SD_CS`) | `R501 10 kΩ` (`+3.3V`) | `PC5` (`SD_DET`, pull-up `R505 10 kΩ`) |
| **`SPI2`** | `PB13` / `PB14` / `PB15` | `U301` **ICM-42688-P** | `PB12` (`IMU1_CS`) | `R301 10 kΩ` (`+3.3VA`) | `PC14` (`IMU1_INT1`) |
| **`SPI2`** | `PB13` / `PB14` / `PB15` | `U302` **BMI088 (Accel)** | `PC6` (`BMI_ACC_CS`) | `R305 10 kΩ` (`+3.3VA`) | `PC15` (`BMI_ACC_INT`), `SDO1` via `R307 22 Ω` |
| **`SPI2`** | `PB13` / `PB14` / `PB15` | `U302` **BMI088 (Gyro)** | `PC7` (`BMI_GYR_CS`) | `R306 10 kΩ` (`+3.3VA`) | `PC2` (`BMI_GYR_INT`), `SDO2` via `R308 22 Ω` |
| **`SPI3`** | `PC10` / `PC11` / `PC12` | `J303` **Expansão SPI** | `PD2` (`SPI3_CS`) | `R316 10 kΩ` (`+3V3_EXT`) | Resistores série `33 Ω` (`R313–R315`) |

### 4.3 Jumpers de Terminação CAN (`B.Cu`)

Cada barramento CAN implementa terminação *split* de `120 Ω` (`2× 60 Ω` + `4,7 nF` para `GND`), **aberta por padrão** nos *solder jumpers*:

| Barramento | Jumpers (`B.Cu`) | Rede de Terminação | Quando fechar com solda? |
| :--- | :---: | :--- | :--- |
| **`CAN1` (`J502`, VESC)** | `JP501` (`TERM_H`) + `JP502` (`TERM_L`) | `R503 60 Ω` + `R506 60 Ω` + `C504 4,7 nF` | Fechar **ambos** se o DAS for uma das duas pontas físicas do barramento CAN1 (ex.: ligação ponto a ponto DAS ↔ VESC, onde o VESC já tem o outro `120 Ω`). |
| **`CAN2` (`J503`, Expansão)** | `JP503` (`TERM_H`) + `JP504` (`TERM_L`) | `R507 60 Ω` + `R508 60 Ω` + `C509 4,7 nF` | Fechar **ambos** se o DAS for a ponta raiz da rede de sensores CAN2 (o último nó na ponta da asa deve ter o segundo resistor de `120 Ω`). |

### 4.4 LEDs, Botões e Buzzer (`F.Cu`)

| Ref | Componente | Controle | Polaridade / Comportamento |
| :---: | :--- | :--- | :--- |
| **`D201`** | LED Verde (`PWR_GRN`) | Direto em `+3.3V` (`R201 1 kΩ`) | Sempre aceso quando `+3.3V` está presente |
| **`D202`** | LED Azul (`MCU_BLU`) | `PC13` (`R202 1 kΩ` → `GND`) | **Ativo em `HIGH`** (`PC13 = 1` acende) |
| **`D203`** | RGB `SK6812MINI` | `PB0` (`R203 220 Ω`), `VDD` via `D205 1N4148W` (`~4,30 V` bat / `~3,95 V` USB) | LED endereçável 1-wire (`V_IH ≈ 0,7·VDD ≈ 3,01 V` na bateria, compatível com lógica `3,3 V` do STM32) |
| **`D402`** | LED Verde (`RTK_GRN`) | `U401` pino 20 `RTK_STAT` (`+3.3V → D402 → R410 1 kΩ`) | **Ativo em `LOW`**: fixo aceso em *RTK Fixed*, piscando em *RTK Float*, apagado sem RTK |
| **`D403`** | LED Amarelo (`PPS_YEL`) | `U401` pino 53 `GPS_PPS` (`R407 1,5 kΩ` → `GND`) | **Ativo em `HIGH`**: pulsa a `1 Hz` com *time lock* GNSS |
| **`BZ201`** | Buzzer `SMT-0825` (`+3.3V`) | `PA1` → `Q201 AO3400A` + flyback `D204 1N4148W` | Acionar por **PWM `~2,7–4,0 kHz`** (não deixar DC ligado continuamente) |
| **`SW201`** | Botão `BOOT0` | `PB8` (`R209 1 kΩ`→`+3.3V`, `R210 10 kΩ`→`GND`) | Segurar pressionado durante o reset (`SW202`) para entrar no bootloader USB DFU ROM |
| **`SW202`** | Botão `RESET` | `PG10` (`MCU_NRST` → `GND`) | Reset de hardware do MCU |

---

## 5. Árvore de Alimentação e Orçamento Estimado de Corrente

```mermaid
flowchart LR
    BAT["J101 XT30\nLiPo 2S–4S (7,4–16,8 V)"] --> PROT["Q101 AO3401A\nD102 9V1 + D103 SMBJ18A"]
    PROT --> BUCK["U101 TPS54302\n+5V_BUCK ≈ 5,29 V (3 A)"]
    BUCK --> D101["D101 SS34"]
    USB["J201 USB-C\nVBUS 5,0 V"] --> D104["D104 SS14"]
    D101 --> R5V["+5V (~4,95–5,00 V bat / ~4,60 V USB)"]
    D104 --> R5V
    R5V --> D205["D205 1N4148W → D203 RGB"]
    R5V --> F101["F101 PTC 750 mA → +5V_EXT\n(J503, J504, J505, J506)"]
    R5V --> LDO_D["U102 AP7361C-33E (1 A)\n→ +3.3V Digital"]
    R5V --> LDO_A["U103 AP2112K-3.3 (600 mA)\n→ +3.3VA Sensores"]
    LDO_D --> F102["F102 PTC 250 mA → +3V3_EXT\n(J301, J302, J303, J402)"]
    LDO_A --> FB201["FB201 600 Ω → VDDA/VREF+"]
```

### 5.1 Orçamento Estimado por Trilho (Valores de Datasheet — A Validar em Bancada)

| Trilho | Fonte / Limite | Cargas Conectadas | Típico (mA) | Pico Estimado (mA) | Margem / Observação |
| :--- | :--- | :--- | :---: | :---: | :--- |
| **`+3.3VA`** | `U103` (`AP2112K-3.3`, `600 mA`) | `U301` ICM-42688-P (`~1 mA`), `U302` BMI088 (`~5 mA`), `U303` MS5611 (`~1,4 mA`), `U304` IST8310 (`~1 mA`), `VDDA` MCU (`~2 mA`) | **`~10 mA`** | **`~20 mA`** | Folga `> 25×`; dissipação desprezível (`~35 mW`), mantendo o LDO frio perto dos sensores. |
| **`+3V3_EXT`** | `F102` PTC (`250 mA` hold, via `+3.3V`) | Portas `J301`, `J302`, `J303`, `J402` | Depende da carga | **`≤ 250 mA`** | Não ultrapassar `200 mA` contínuos somando todas as portas `3,3 V` externas. |
| **`+3.3V`** | `U102` (`AP7361C-33E`, `1000 mA`) | `U201` STM32G474 @ 170 MHz (`~35–55 mA`), `U401` ZED-F9P + antena ativa (`~75–130 mA`), `J501` MicroSD (`20–150 mA` pico escrita), `U501/U502` TCAN332D (`~10–80 mA`), `BZ201` (`~40 mA` PWM), LEDs (`~8 mA`), `+3V3_EXT` | **`~180–260 mA`** *(sem ext.)* | **`~450–650 mA`** *(com ext. + SD)* | Em `5,0 V → 3,3 V` a `300 mA`, `U102` (SOT-223) dissipa `~0,51 W` (aceitável com área de cobre GND no Tab). Monitorar temperatura em bancada sob escrita contínua no SD + rádio RTCM em `J402`. |
| **`+5V_EXT`** | `F101` PTC (`750 mA` hold, via `+5V`) | `J503` (`CAN2`), `J504` (`RC_IN`), `J505` (`TELEM_RF`), `J506` (`UART_EXP`) | Depende da carga | **`≤ 750 mA`** | Rádio de telemetria (ex.: XBee/SiK) + receptor RC + nós CAN2 somados não devem exceder `~600 mA` contínuos para evitar aquecimento/desarme de `F101`. |
| **`+5V`** | `U101` (`TPS54302`, `3000 mA`) / USB `D104` (`1000 mA`) | `U102` + `U103` + `D203` RGB (`≤ 40 mA`) + `+5V_EXT` | **`~250–500 mA`** | **`~1100–1400 mA`** | Buck `3 A` opera com ampla folga térmica. **Atenção:** quando alimentado apenas via USB-C (porta PC `500 mA`), não plugar rádios de alta potência em `+5V_EXT`. |
