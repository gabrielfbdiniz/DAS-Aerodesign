# Firmware — DAS V2.1 (`STM32G474RET6`)

**Status Atual:** 🟡 **Em planejamento / Pré-bring-up** (aguardando fabricação e montagem física da revisão V2.1).

Diretório destinado ao firmware embarcado da placa **DAS V2.1**, baseada no **`STM32G474RET6`** (ARM Cortex-M4F @ `170 MHz`, `512 KB` Flash, `128 KB` SRAM, FPU + CORDIC + FMAC, LQFP-64).

> **Fonte única de pinagem, Alternate Functions, endereços I2C/SPI e conectores:** consulte **[docs/INTERFACES_AND_PINOUT.md](../docs/INTERFACES_AND_PINOUT.md)**. Não duplique tabelas de pinout neste diretório.

---

## 1. Requisitos Obrigatórios de Hardware no Boot

Antes de inicializar periféricos no `STM32G474RET6`, garanta estes 4 pontos (detalhados em [docs/INTERFACES_AND_PINOUT.md](../docs/INTERFACES_AND_PINOUT.md#1-requisitos-críticos-de-inicialização-firmware)):

1. **Desabilitar pull-downs *Dead-Battery* UCPD (`PB4` e `PB6`):** chamar `HAL_PWREx_DisableUCPDDeadBattery()` (`PWR->CR3 |= PWR_CR3_UCPD_DBDIS`) imediatamente após o reset; caso contrário `PB6` (`CAN1_TX`) e `PB4` (`CAN2_TX`) travam os transceptores `TCAN332D` em estado dominante.
2. **Debug em modo `SWD` apenas (sem JTAG):** libera `PA15` (`I2C1_SCL`), `PB3` (`CAN2_RX`) e `PB4` (`CAN2_TX`).
3. **Buffers DMA em `SRAM1 + SRAM2` (`0x2000 0000`, `96 KB`):** reservar a `CCM SRAM` (`0x1000 0000`, `32 KB`) para *stacks* e matrizes do EKF.
4. **Inicialização SPI do Acelerômetro `BMI088` (`U302`):** gerar uma transição *dummy* de subida em `PC6` (`BMI_ACC_CS`) no boot para chavear o acelerômetro de I2C para SPI antes da primeira leitura.

---

## 2. Estratégia de Desenvolvimento: Testes Modulares de *Bring-up*

Para isolar falhas de soldagem manual de bugs de software durante a validação da placa (ver [docs/BRINGUP_AND_VALIDATION.md](../docs/BRINGUP_AND_VALIDATION.md)), o desenvolvimento seguirá duas etapas:

### Etapa 1 — Suíte de Códigos de Teste Isolados (`bringup_tests/`)
Cada subsistema é validado por um executável mínimo e independente, gravado via ST-Link (`J202`) e acompanhado via terminal USB-CDC (`J201`):

| Módulo de Teste | Periféricos Envolvidos | Objetivo de Validação | Status |
| :--- | :--- | :--- | :---: |
| `01_clock_usb_ui` | HSE `Y201` (`16 MHz` → `170 MHz`), `USB` (`J201`), `D202`, `D203`, `BZ201` | Validar oscilação HSE sem osciloscópio (via enumeração USB-CDC estável), LED status, RGB `SK6812MINI` e buzzer PWM | ⬜ Pendente |
| `02_imu_spi` | `SPI2` (`U301 ICM-42688-P` + `U302 BMI088`) + EXTIs | Ler `WHO_AM_I` (`0x47`, `0x1E`, `0x0F`), conferir leitura `1 g` e taxa de interrupção | ⬜ Pendente |
| `03_baro_mag_i2c` | `I2C1` (`U303 MS5611` `0x77` + `U304 IST8310` `0x0C`) | Validar barômetro, PROM/CRC, reset `PB1`, `DRDY` `PC3` e leitura magnética | ⬜ Pendente |
| `04_gnss_bridge` | `USART1` (`U401 ZED-F9P`) ↔ `USB-CDC`, `PA0` PPS, `PB2` NRST | Ponte serial transparente para *u-center*, validação de antena RF e pulso `1 Hz` | ⬜ Pendente |
| `05_microsd_spi` | `SPI1` + DMA (`J501`), `PC5` (`SD_DET`) | Detectar cartão, montar FAT32 e gravar/verificar arquivo binário de `1 MB` | ⬜ Pendente |
| `06_dual_can` | `FDCAN2` (`J502 CAN1`) + `FDCAN3` (`J503 CAN2`) | Validar `UCPD_DBDIS`, loopback entre `CAN1`/`CAN2` e leitura de quadros VESC | ⬜ Pendente |
| `07_rc_telem_ext` | `USART3` (`J504 RC_IN`), `USART2` (`J505`), `LPUART1` (`J506`), `I2C2/3`, `SPI3` | Validar decodificação RC (`SBUS`/`CRSF`/`CPPM`), rádio de telemetria e portas de expansão | ⬜ Pendente |

### Etapa 2 — Firmware de Voo Integrado (Stack em Avaliação)
A equipe ainda está avaliando entre duas opções de *stack* para o firmware principal (ambas suportadas confortavelmente pelos `512 KB` Flash / `128 KB` SRAM do `STM32G474RET6`):

| Opção | Vantagens para a Equipe | Pontos de Atenção |
| :--- | :--- | :--- |
| **STM32CubeIDE / HAL (+ FreeRTOS opcional)** | Curva de aprendizado menor para novos membros; geração visual de pinout/clock no `.ioc`; ideal para subir rapidamente os testes `01..07` | Drivers de sensores (`ICM-42688-P`, `BMI088`, `MS5611`, `IST8310`, FatFs) precisam ser integrados/mantidos manualmente |
| **Zephyr RTOS** | Drivers prontos e mantidos *upstream* para `STM32G474`, `ICM-42688-P`, `BMI088`, `MS5611`, `FDCAN`, `SDHC/FatFs` e `USB-CDC`; excelente portabilidade via DeviceTree | Curva inicial maior (CMake, Kconfig, West, overlay de *board* customizada) |

> **Recomendação prática:** Iniciar os testes `01` a `04` em **STM32CubeIDE/HAL** (ou já estruturar o *board overlay* no Zephyr caso alguém da equipe tenha familiaridade) para destravar o *bring-up* elétrico rapidamente sem bloquear a validação do hardware.

---

## 3. Documentos Relacionados
- **Pinout Completo e Endereços:** [docs/INTERFACES_AND_PINOUT.md](../docs/INTERFACES_AND_PINOUT.md)
- **Roteiro de Bancada e Errata:** [docs/BRINGUP_AND_VALIDATION.md](../docs/BRINGUP_AND_VALIDATION.md)
- **Operação GNSS RTK / PPK:** [docs/GUIA_OPERACAO_RTK_PPK.md](../docs/GUIA_OPERACAO_RTK_PPK.md)
