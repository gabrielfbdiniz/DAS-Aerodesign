# Interfaces, Pinagem e Alimentação — DAS V2.1

Referência de pinagem, conectores, barramentos e alimentação extraída diretamente de `hardware/DAS_V2.kicad_sch` e `hardware/DAS_V2.kicad_pcb` (revisão **DAS V2.1**).

---

## 1. Cuidados Críticos de Inicialização (Firmware)

O firmware no `STM32G474RET6` (`U201`) deve observar quatro requisitos de hardware desde o início do boot:

1. **Desabilitar pull-downs *Dead-Battery* do UCPD (`PB4` e `PB6`):**
   - No reset, o `STM32G474` habilita pull-downs internos de `5,1 kΩ` em `PB6` (`CAN1_TX`) e `PB4` (`CAN2_TX`). Como `TXD = LOW` coloca os transceptores `U501`/`U502` (`TCAN332D`) em estado dominante (travando ambos os barramentos CAN), desabilite o recurso antes de inicializar os periféricos FDCAN:
     ```c
     // Em Zephyr: LL_PWR_DisableDeadBatteryPD() em PRE_KERNEL_1 (board.c)
     // Em STM32Cube HAL: HAL_PWREx_DisableUCPDDeadBattery(); // PWR->CR3 |= PWR_CR3_UCPD_DBDIS;
     ```
2. **Debug em modo SWD apenas (JTAG desabilitado):**
   - Libera `PA15` (`I2C1_SCL`), `PB3` (`CAN2_RX`) e `PB4` (`CAN2_TX`), preservando `PA13` (`SWDIO`) e `PA14` (`SWCLK`) em `J202`.
3. **Alocação de buffers DMA:**
   - Todos os buffers DMA (`SPI1`, `SPI2`, `USART1/2/3`, `LPUART1`, `USB`) devem ficar em **`SRAM1 + SRAM2`** (`0x2000 0000`, `96 KB`). A **`CCM SRAM`** (`0x1000 0000`, `32 KB`) não é acessível pelo controlador DMA e deve ser reservada para *stacks* e matrizes do EKF.
4. **Inicialização SPI do acelerômetro do `BMI088` (`U302`):**
   - Embora `PS` esteja em `GND`, o acelerômetro do `BMI088` liga internamente em modo I2C após *power-on*. O driver precisa gerar uma transição de subida *dummy* em `BMI_ACC_CS` (`PC6`) antes da primeira leitura SPI (o driver `bmi08x` do Zephyr executa essa sequência).

---

## 2. Mapeamento dos 64 Pinos do MCU (`U201` — `STM32G474RET6`, LQFP-64)

| Pino | Nome MCU | Rede no KiCad | Periférico | AF | Direção / Tipo | Observações |
| :---: | :---: | :--- | :--- | :---: | :---: | :--- |
| 1 | `VBAT` | `+3.3V` | Alimentação | — | Power | Ligado direto a `+3.3V` (sem pilha RTC) |
| 2 | `PC13` | `MCU_LED_STATUS` | GPIO | — | Output | LED azul `D202` (**ativo em `HIGH`** via `R202 1 kΩ`) |
| 3 | `PC14` | `IMU1_INT1` | EXTI14 | — | Input | `INT1` da `ICM-42688-P` (`U301`) |
| 4 | `PC15` | `BMI_ACC_INT` | EXTI15 | — | Input | `INT1` (Accel) do `BMI088` (`U302`) |
| 5 | `PF0` | `OSC_IN` | RCC HSE | — | Analog | Cristal `16 MHz 12 pF` (`Y201`) + `C201 15 pF C0G` |
| 6 | `PF1` | `OSC_OUT` | RCC HSE | — | Analog | Cristal `16 MHz 12 pF` (`Y201`) + `C202 15 pF C0G` |
| 7 | `PG10` | `MCU_NRST` | Reset | — | I/O | `SW202` + `R208 10 kΩ` + `C213 100 nF` + `J202` pino 5 |
| 8 | `PC0` | `EXP_RX` | `LPUART1_RX` | `AF8` | Input (`FT_a`) | `J506` pino 3 via `R514 100 Ω` (`5 V`-tolerante) |
| 9 | `PC1` | `EXP_TX` | `LPUART1_TX` | `AF8` | Output (`FT_a`) | `J506` pino 2 via `R513 100 Ω` (`5 V`-tolerante) |
| 10 | `PC2` | `BMI_GYR_INT` | EXTI2 | — | Input | `INT3` (Gyro) do `BMI088` (`U302`) |
| 11 | `PC3` | `MAG_DRDY` | EXTI3 | — | Input | `DRDY` do `IST8310` (`U304`) |
| 12 | `PA0` | `GPS_PPS` | `TIM2_CH1` / EXTI0 | `AF1` | Input | `TIMEPULSE` de `U401` (`ZED-F9P`) + `D403` (`R407 1,5 kΩ`) |
| 13 | `PA1` | `BUZZER_PWM` | `TIM2_CH2` / `TIM5_CH2` | `AF1`/`AF2` | Output | Gate de `Q201` (`AO3400A`) via `R206 100 Ω` / `R207 100 kΩ` → `BZ201` |
| 14 | `PA2` | `TELE_TX` | `USART2_TX` | `AF7` | Output (`FT_a`) | `J505` pino 2 via `R511 100 Ω` (`5 V`-tolerante) |
| 15 | `VSS` | `GND` | Alimentação | — | Ground | Plano `GND` |
| 16 | `VDD` | `+3.3V` | Alimentação | — | Power | Desacoplamento local (`C203–C208`) |
| 17 | `PA3` | `TELE_RX` | `USART2_RX` | `AF7` | Input (`FT_a`) | `J505` pino 3 via `R512 100 Ω` (`5 V`-tolerante) |
| 18 | `PA4` | `SD_CS` | GPIO (`SPI1`) | — | Output | Chip Select MicroSD (`J501`, pull-up `R501 10 kΩ`) |
| 19 | `PA5` | `SD_CLK` | `SPI1_SCK` | `AF5` | Output | Clock MicroSD (`J501` pino 5) |
| 20 | `PA6` | `SD_MISO` | `SPI1_MISO` | `AF5` | Input | `DAT0` MicroSD (`J501` pino 7, pull-up `R504 47 kΩ`) |
| 21 | `PA7` | `SD_MOSI` | `SPI1_MOSI` | `AF5` | Output | `CMD` MicroSD (`J501` pino 3, pull-up `R502 47 kΩ`) |
| 22 | `PC4` | `I2C2_SCL` | `I2C2_SCL` | `AF4` | Open-Drain | `J301` pino 2 (pull-up `R309 4,7 kΩ` → `+3V3_EXT`) |
| 23 | `PC5` | `SD_DET` | GPIO / EXTI5 | — | Input | Card Detect `J501` pino 9 (pull-up `R505 10 kΩ`, fecha a `GND` com cartão) |
| 24 | `PB0` | `RGB_LED_DIN` | GPIO / `TIM3_CH3` | `AF2` | Output | `D203` (`SK6812MINI`) via `R203 220 Ω` (`VDD` via `D205 1N4148W`) |
| 25 | `PB1` | `MAG_RST` | GPIO | — | Output | Reset ativo-baixo `~RST` de `U304` (pull-up `R304 10 kΩ` → `+3.3VA`) |
| 26 | `PB2` | `GPS_NRST` | GPIO | — | Output | Reset ativo-baixo `~RESET_N` de `U401` (pull-up `R405 10 kΩ` → `+3.3V`) |
| 27 | `VSSA` | `GND` | Alimentação Analógica | — | Ground | Plano `GND` |
| 28 | `VREF+` | `VDDA` | Referência Analógica | — | Power | Filtrado por `FB201 600 Ω` (`+3.3VA`) + `C210 100 nF` + `C211 1 µF` |
| 29 | `VDDA` | `VDDA` | Alimentação Analógica | — | Power | Filtrado por `FB201 600 Ω` (`+3.3VA`) + `C210 100 nF` + `C211 1 µF` |
| 30 | `PB10` | `RC_TX` | `USART3_TX` | `AF7` | Output (`TT_a`) | `J504` pino 2 via `R509 1 kΩ` + `U503` em `+3.3V` (**`3,3 V` estrito, não `5 V`-tolerante**) |
| 31 | `VSS` | `GND` | Alimentação | — | Ground | Plano `GND` |
| 32 | `VDD` | `+3.3V` | Alimentação | — | Power | Desacoplamento local |
| 33 | `PB11` | `RC_RX` | `USART3_RX` / `TIM2_CH4` | `AF7`/`AF1` | Input (`TT_a`) | `J504` pino 3 via `R510 1 kΩ` + `U503` em `+3.3V` (`RXINV` SBUS/CPPM; **`3,3 V` estrito**) |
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
| 49 | `PA13` | `SWDIO` | SWD | `AF0` | I/O | `J202` pino 2 |
| 50 | `PA14` | `SWCLK` | SWD | `AF0` | Input | `J202` pino 3 |
| 51 | `PA15` | `I2C1_SCL` | `I2C1_SCL` | `AF4` | Open-Drain | Onboard `U303` + `U304` (pull-up `R302 4,7 kΩ` → `+3.3VA`; desabilitar JTAG) |
| 52 | `PC10` | `SPI3_SCK` | `SPI3_SCK` | `AF6` | Output | `J303` pino 2 via `R313 33 Ω` |
| 53 | `PC11` | `SPI3_MISO` | `SPI3_MISO` | `AF6` | Input | `J303` pino 3 via `R314 33 Ω` |
| 54 | `PC12` | `SPI3_MOSI` | `SPI3_MOSI` | `AF6` | Output | `J303` pino 4 via `R315 33 Ω` |
| 55 | `PD2` | `SPI3_CS` | GPIO (`SPI3`) | — | Output | `J303` pino 5 (pull-up `R316 10 kΩ` → `+3V3_EXT`) |
| 56 | `PB3` | `CAN2_RX` | `FDCAN3_RX` | `AF11` | Input | `U502` pino 4 (`TCAN332D` → `J503`; desabilitar JTAG) |
| 57 | `PB4` | `CAN2_TX` | `FDCAN3_TX` | `AF11` | Output | `U502` pino 1 (requer `UCPD_DBDIS = 1` e JTAG desabilitado) |
| 58 | `PB5` | `CAN1_RX` | `FDCAN2_RX` | `AF9` | Input | `U501` pino 4 (`TCAN332D` → `J502` VESC) |
| 59 | `PB6` | `CAN1_TX` | `FDCAN2_TX` | `AF9` | Output | `U501` pino 1 (requer `UCPD_DBDIS = 1`) |
| 60 | `PB7` | `I2C1_SDA` | `I2C1_SDA` | `AF4` | Open-Drain | Onboard `U303` + `U304` (pull-up `R303 4,7 kΩ` → `+3.3VA`) |
| 61 | `PB8` | `BOOT0` | Bootloader | — | Input | `SW201` (via `R209 1 kΩ` → `+3.3V`) + pull-down `R210 10 kΩ` → `GND` |
| 62 | `PB9` | `NC` | Livre | — | — | Único pino não conectado |
| 63 | `VSS` | `GND` | Alimentação | — | Ground | Plano `GND` |
| 64 | `VDD` | `+3.3V` | Alimentação | — | Power | Desacoplamento local |

---

## 3. Pinagem dos Conectores (Guia para Crimpagem de Chicotes)

Nos 9 conectores JST-PH SMD da face inferior (`B.Cu`), `GND` fica sempre no último pino (pino 4 nos 4P; pino 6 em `J303`) e a alimentação (`+5V_EXT`, `+3V3_EXT` ou `NC`) no pino 1. As legendas estão impressas em `B.SilkS`.

### 3.1 Face Superior (`F.Cu`)

| Ref | Modelo / MPN | Função | Pinagem | Proteção / Limites | Observações |
| :---: | :--- | :--- | :--- | :--- | :--- |
| `J101` | `AMASS XT30PW-M` (Horizontal) | Entrada LiPo 2S–4S | Pad 1 (`-`): `GND`<br>Pad 2 (`+`): `VBAT_RAW` | `7,4–16,8 V`; TVS `D103` (`SMBJ18A`); P-MOSFET `Q101` + `D102` (`9,1 V`) | Não exceder LiPo 4S (`16,8 V`). Conferir `+`/`-` no corpo do XT30 antes de soldar. |
| `J201` | `GCT USB4105-GF-A` (USB-C 16P) | USB 2.0 FS (Shell, DFU, ponte *u-center*) | `A1/A12/B1/B12/SH`: `GND`<br>`A4/A9/B4/B9`: `VBUS`<br>`A5/B5`: `CC1`/`CC2` (`R204`/`R205 5,1 kΩ`)<br>`A6/B6`: `DP`, `A7/B7`: `DM` | OR-ing `D104` (`SS14`, `1 A`) + ESD `U202` (`USBLC6-2SC6`) | Pode permanecer conectado com bateria sem retorno de corrente para o PC. |
| `J202` | PinHeader `1×05` `2,54 mm` Vertical | Debug / Gravação SWD | 1: `+3.3V`, 2: `SWDIO`, 3: `SWCLK`, 4: `GND`, 5: `MCU_NRST` | `+3.3V` direto (sem PTC) | Serigrafia `F.SilkS`: `3V / IO / CK / G / R`. Usar pino 1 apenas como referência `VTref` se USB ou bateria já estiverem conectados. |
| `J401` | `Amphenol 132289` (SMA Edge-Mount) | Antena GNSS L1/L2 | 1 (Centro): `RF_IN_50R`<br>2 (Blindagem): `GND` | Bias-T `3,3 V` (`R401 10 Ω` + `L401 47 nH`), DC-block `C406` (`47 pF`), ESD `D401` (`PESD5V0X1BA`) | Usar antena ativa L1/L2 `3,3 V` (`50 Ω`). |

### 3.2 Face Inferior (`B.Cu`)

| Ref | Modelo / MPN | Função | Pino 1 | Pino 2 | Pino 3 | Pino 4 | Pino 5 | Pino 6 | Proteção | Cuidados de Chicote |
| :---: | :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- | :--- |
| `J301` | `JST S4B-PH-SM4-TB` | `I2C2` (`I2C_EXT1`) | `+3V3_EXT` | `I2C2_SCL` (`PC4`) | `I2C2_SDA` (`PA8`) | `GND` | — | — | `F102` (`250 mA`), `R309`/`R310` (`4,7 kΩ`) | Cabos curtos (`< 30 cm`), dispositivos `3,3 V`. |
| `J302` | `JST S4B-PH-SM4-TB` | `I2C3` (`I2C_EXT2`) | `+3V3_EXT` | `I2C3_SCL` (`PC8`) | `I2C3_SDA` (`PC9`) | `GND` | — | — | `F102` (`250 mA`), `R311`/`R312` (`4,7 kΩ`) | Barramento independente de `J301`. |
| `J303` | `JST S6B-PH-SM4-TB` | `SPI3` (`SPI_EXP`) | `+3V3_EXT` | `SPI3_SCK` (`PC10`) | `SPI3_MISO` (`PC11`) | `SPI3_MOSI` (`PC12`) | `SPI3_CS` (`PD2`) | `GND` | `F102` (`250 mA`), `R313–R315` (`33 Ω`), `R316` (`10 kΩ`) | Apenas dispositivos `3,3 V`, chicote curto. |
| `J402` | `JST S4B-PH-SM4-TB` | `RTCM` (`U401 UART2`) | `+3V3_EXT` | `RTCM_TX` (`U401` p.27) | `RTCM_RX` (`U401` p.26) | `GND` | — | — | `F102` (`250 mA`), `R408`/`R409` (`100 Ω`) | Nível **`3,3 V` estrito** (vai direto ao `ZED-F9P`). Cruzar `TX ↔ RX` com o rádio RTCM. |
| `J501` | `Hirose DM3AT-SF-PEJM5` | MicroSD (`SPI1`) | `NC` (DAT2) | `SD_CS` (`PA4`) | `SD_MOSI` (`PA7`) | `+3.3V` | `SD_CLK` (`PA5`) | `GND` | `R501`/`R505` (`10 kΩ`), `R502`/`R504` (`47 kΩ`), `C501`/`C502` | Pinos 7–10: `7: SD_MISO (PA6)`, `8: NC`, `9: SD_DET (PC5)`, `10/SH: GND`. |
| `J502` | `JST S4B-PH-SM4-TB` | `CAN1` (VESC / `FDCAN2`) | `NC` | `CAN1_L` | `CAN1_H` | `GND` | — | — | `D501` (`NUP2105L`), `JP501`/`JP502` | **Atenção:** pino 1 é `NC` para não colidir o `5 V` do VESC com o `+5V` da placa. Conferir a ordem `CANH`/`CANL` no VESC antes de crimpar (alguns modelos invertem pinos 2 e 3). Se DAS e VESC compartilharem a mesma bateria, avaliar omitir o `GND` no cabo para evitar *ground loop*. |
| `J503` | `JST S4B-PH-SM4-TB` | `CAN2` (Sensores / `FDCAN3`) | `+5V_EXT` | `CAN2_L` | `CAN2_H` | `GND` | — | — | `F101` (`750 mA`), `D502` (`NUP2105L`), `JP503`/`JP504` | Rede de nós CAN (Pitots, deflexão, estrutural). Respeitar limite total de `F101`. |
| `J504` | `JST S4B-PH-SM4-TB` | `RC_IN` (`USART3` / `TIM2_CH4`) | `+5V_EXT` | `RC_TX` (`PB10`) | `RC_RX` (`PB11`) | `GND` | — | — | `F101` (`750 mA`), `U503` (`USBLC6-2SC6` em **`+3.3V`**, `C507`), `R509`/`R510` (**`1 kΩ`**) | **Atenção:** lógica **`3,3 V` estrita** (`PB10`/`PB11` são `TT_a`, máx. `3,6 V`). Suporta `SBUS` (`RXINV`), `CRSF`/`ELRS` e `CPPM` `3,3 V`. Não recebe PWM paralelo por canal nem sinais lógicos `5 V` diretos. |
| `J505` | `JST S4B-PH-SM4-TB` | `TELEM_RF` (`USART2`) | `+5V_EXT` | `TELE_TX` (`PA2`) | `TELE_RX` (`PA3`) | `GND` | — | — | `F101` (`750 mA`), `R511`/`R512` (`100 Ω`), `FT_a` | XBee / SiK / LoRa (`TX ↔ RX` cruzado). Se usar XBee `3,3 V`, usar adaptador com regulador local. |
| `J506` | `JST S4B-PH-SM4-TB` | `UART_EXP` (`LPUART1`) | `+5V_EXT` | `EXP_TX` (`PC1`) | `EXP_RX` (`PC0`) | `GND` | — | — | `F101` (`750 mA`), `R513`/`R514` (`100 Ω`), `FT_a` | Expansão serial genérica (`TX ↔ RX` cruzado). |

---

## 4. Endereços I2C, Chip Selects SPI, Jumpers e UI

### 4.1 Barramentos I2C

| Barramento | Pinos MCU | Pull-ups | Dispositivos / Porta | Endereço 7-bit | Observações |
| :--- | :---: | :--- | :--- | :---: | :--- |
| `I2C1` (Onboard) | `PA15` (SCL) / `PB7` (SDA) | `R302`/`R303` (`4,7 kΩ` → `+3.3VA`) | `U303` `MS5611-01BA` | `0x77` | `CSB` (pinos 4/5) = `GND`, `PS` (pino 2) = `+3.3VA` |
| `I2C1` (Onboard) | `PA15` (SCL) / `PB7` (SDA) | `R302`/`R303` (`4,7 kΩ` → `+3.3VA`) | `U304` `IST8310` | `0x0C` | `CAD0`/`CAD1` (pinos 5/6) = `GND`; `MAG_RST`=`PB1`, `MAG_DRDY`=`PC3` |
| `I2C2` (Externo 1) | `PC4` (SCL) / `PA8` (SDA) | `R309`/`R310` (`4,7 kΩ` → `+3V3_EXT`) | `J301` | Livre | Sensores externos `3,3 V` |
| `I2C3` (Externo 2) | `PC8` (SCL) / `PC9` (SDA) | `R311`/`R312` (`4,7 kΩ` → `+3V3_EXT`) | `J302` | Livre | Sensores externos `3,3 V` |

### 4.2 Barramentos SPI

| Barramento | SCK / MISO / MOSI | Dispositivo | Pino CS | Pull-up CS | Sinais Auxiliares |
| :--- | :--- | :--- | :---: | :--- | :--- |
| `SPI1` | `PA5` / `PA6` / `PA7` | `J501` MicroSD | `PA4` (`SD_CS`) | `R501 10 kΩ` (`+3.3V`) | `PC5` (`SD_DET`, `R505 10 kΩ`) |
| `SPI2` | `PB13` / `PB14` / `PB15` | `U301` `ICM-42688-P` | `PB12` (`IMU1_CS`) | `R301 10 kΩ` (`+3.3VA`) | `PC14` (`IMU1_INT1`) |
| `SPI2` | `PB13` / `PB14` / `PB15` | `U302` `BMI088` (Accel) | `PC6` (`BMI_ACC_CS`) | `R305 10 kΩ` (`+3.3VA`) | `PC15` (`BMI_ACC_INT`), `SDO1` via `R307 22 Ω` |
| `SPI2` | `PB13` / `PB14` / `PB15` | `U302` `BMI088` (Gyro) | `PC7` (`BMI_GYR_CS`) | `R306 10 kΩ` (`+3.3VA`) | `PC2` (`BMI_GYR_INT`), `SDO2` via `R308 22 Ω` |
| `SPI3` | `PC10` / `PC11` / `PC12` | `J303` Expansão | `PD2` (`SPI3_CS`) | `R316 10 kΩ` (`+3V3_EXT`) | `R313–R315` (`33 Ω` série) |

### 4.3 Jumpers de Terminação CAN (`B.Cu`)

Cada barramento implementa terminação *split* de `120,8 Ω` (`2 × 60,4 Ω 1%`, MPN `RC0603FR-0760R4L`, rotulados `60R` no esquemático + capacitor `4,7 nF / 50 V` para `GND`), aberta por padrão:

| Barramento | Jumpers (`B.Cu`) | Componentes | Quando fechar com solda |
| :--- | :---: | :--- | :--- |
| `CAN1` (`J502`, VESC) | `JP501` (`TERM_H`) + `JP502` (`TERM_L`) | `R503` + `R506` + `C504` (`4,7 nF`) | Fechar ambos se o DAS for uma das extremidades físicas do barramento CAN1 (ex.: ligação ponto a ponto com o VESC). |
| `CAN2` (`J503`, Expansão) | `JP503` (`TERM_H`) + `JP504` (`TERM_L`) | `R507` + `R508` + `C509` (`4,7 nF`) | Fechar ambos se o DAS for a ponta raiz da rede CAN2 (o último nó na ponta da asa deve conter a segunda terminação de `120 Ω`). |

### 4.4 LEDs, Botões e Buzzer (`F.Cu`)

| Ref | Componente | Ligação | Comportamento |
| :---: | :--- | :--- | :--- |
| `D201` | LED Verde (`PWR_GRN`) | `+3.3V` → `D201` → `R201 1 kΩ` → `GND` | Aceso sempre que `+3.3V` está presente |
| `D202` | LED Azul (`MCU_BLU`) | `PC13` → `D202` → `R202 1 kΩ` → `GND` | Ativo em `HIGH` |
| `D203` | RGB `SK6812MINI` | `PB0` → `R203 220 Ω` → `DIN`; `VDD` via `D205` (`1N4148W`) + `C209 100 nF` | Endereçável 1-wire (`800 kHz`, ordem GRB); $V_{DD} \approx 4{,}30\text{ V}$ na bateria ($V_{IH} \approx 3{,}01\text{ V} < 3{,}3\text{ V}$) |
| `D402` | LED Verde (`RTK_GRN`) | `+3.3V` → `D402` → `R410 1 kΩ` → `U401` pino 20 (`RTK_STAT`) | Ativo em `LOW`: aceso fixo em *RTK Fixed*, piscando em *RTK Float*, apagado sem RTK |
| `D403` | LED Amarelo (`PPS_YEL`) | `U401` pino 53 (`GPS_PPS`) → `R407 1,5 kΩ` → `D403` → `GND` | Ativo em `HIGH`: pulsa a `1 Hz` com *time lock* |
| `BZ201` | Buzzer `SMT-0825` (`+3.3V`) | `PA1` → `R206 100 Ω` → `Q201` (`AO3400A`) + flyback `D204` (`1N4148W`) | Acionar via PWM `2,7–4,0 kHz` (não manter nível DC contínuo) |
| `SW201` | Botão `BOOT0` | `PB8` (`R209 1 kΩ` → `+3.3V`, `R210 10 kΩ` → `GND`) | Manter pressionado durante o reset (`SW202`) para entrar no bootloader ROM USB DFU |
| `SW202` | Botão `RESET` | `PG10` (`MCU_NRST` → `GND`) | Reset de hardware do MCU |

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

Valores abaixo são estimativas de datasheet (a validar na bancada após montagem):

| Trilho | Regulador / Proteção | Cargas | Típico (mA) | Pico Estimado (mA) | Observações |
| :--- | :--- | :--- | :---: | :---: | :--- |
| `+3.3VA` | `U103` (`AP2112K-3.3`, `600 mA`) | `U301` (`~1 mA`), `U302` (`~5 mA`), `U303` (`~1,4 mA`), `U304` (`~1 mA`), `VDDA` (`~2 mA`) | `~10` | `~20` | Dissipação `17–34 mW`; sem aquecimento relevante junto aos sensores. |
| `+3V3_EXT` | `F102` PTC (`250 mA`, de `+3.3V`) | `J301`, `J302`, `J303`, `J402` | Variável | `≤ 250` | Limitar consumo contínuo somado a `≤ 200 mA`. |
| `+3.3V` | `U102` (`AP7361C-33E`, `1000 mA`) | `U201` (`35–55 mA`), `U401` + antena ativa (`75–130 mA`), `J501` MicroSD (`20–150 mA` escrita), `U501`/`U502` (`10–80 mA`), `BZ201` (`~40 mA` PWM), LEDs (`~8 mA`), `+3V3_EXT` | `180–260` *(sem ext.)* | `450–650` *(com ext. + SD)* | A `5,0 V → 3,3 V` e `300 mA`, `U102` dissipa `~0,51 W`. Monitorar temperatura em bancada sob escrita contínua no SD + rádio em `J402`. |
| `+5V_EXT` | `F101` PTC (`750 mA`, de `+5V`) | `J503`, `J504`, `J505`, `J506` | Variável | `≤ 750` | Manter soma de rádio RF + receptor RC + nós CAN2 abaixo de `~600 mA` contínuos. |
| `+5V` | `U101` (`TPS54302`, `3 A`) / `D104` (`1 A` USB) | `U102` + `U103` + `D203` (`≤ 40 mA`) + `+5V_EXT` | `250–500` | `1100–1400` | Alimentando apenas via USB-C de PC (`500 mA`), não ligar rádios de alta potência em `+5V_EXT`. |
