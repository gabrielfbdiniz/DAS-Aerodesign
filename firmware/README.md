# Firmware — DAS V2.1 (Zephyr RTOS + `STM32G474RET6`)

**Status:** Esqueleto inicial (*scaffold*) de *bring-up* em **Zephyr RTOS v4.1.0** (`SDK 0.17.0`). A compilação para a placa `das_v2_1` conclui com `0` erros (`~165 KB` / `31,4%` Flash, `~47 KB` / `35,7%` RAM), mas o código **ainda não foi gravado nem validado em hardware** (a PCB V2.1 aguarda fabricação).

Pinagem, conectores, endereços I2C/SPI e requisitos de hardware: [docs/INTERFACES_AND_PINOUT.md](../docs/INTERFACES_AND_PINOUT.md).

---

## 1. Estrutura do Diretório

A definição de placa (`boards/ita/das_v2_1/`) fica separada dos módulos de aplicação (`app/src/modules/`) para isolar DeviceTree e inicialização de baixo nível do código C dos subsistemas:

```text
firmware/
├── west.yml                         # Manifesto Zephyr v4.1.0 (import restrito: cmsis, hal_stm32, fatfs)
├── zephyr/module.yml                # Expõe boards/ita/das_v2_1/ para o west
├── tools/                           # Scripts PowerShell de setup e build no Windows
├── boards/ita/das_v2_1/             # Definição de placa (HWMv2)
│   ├── board.yml                    # Nome: das_v2_1, SoC: stm32g474xx
│   ├── Kconfig.das_v2_1             # Seleciona SOC_STM32G474XX
│   ├── das_v2_1_defconfig           # Defaults da placa + saída .bin/.hex
│   ├── board.cmake                  # Runners dfu-util, STM32CubeProgrammer e OpenOCD
│   ├── board.c                      # PRE_KERNEL_1: LL_PWR_DisableDeadBatteryPD() (PB4/PB6 CAN)
│   └── das_v2_1.dts                 # HSE 16 MHz → 170 MHz, USB-CDC, SPI1–3, I2C1–3, UARTs, FDCAN2/3
└── app/                             # Aplicação de bring-up (Shell USB-C)
    ├── CMakeLists.txt
    ├── prj.conf                     # Kconfig: USB-CDC, Shell, ICM42688, BMI088, FatFs, FDCAN
    └── src/
        ├── main.c                   # Console USB-C ("das> ") + heartbeat D202 (PC13)
        ├── das_common.h             # Versão e macros do menu raiz "das"
        ├── das_protocol.h           # Especificação de structs do protocolo binário (ainda não incluída nos módulos)
        └── modules/
            ├── mod_dfu.c            # das info | das dfu (salto para ROM USB-C DFU)
            ├── mod_ui.c             # das ui   (D202, BZ201 PWM, D203 SK6812MINI bit-bang DWT)
            ├── mod_imu.c            # das imu  (U301 ICM-42688-P + U302 BMI088 em SPI2)
            ├── mod_baro_mag.c       # das baro (U303 MS5611 0x77) | das mag (U304 IST8310 0x0C)
            ├── mod_gnss.c           # das gnss (U401 ZED-F9P USART1 + ponte u-center)
            ├── mod_sd.c             # das sd   (J501 MicroSD SPI1 + FatFs /SD:)
            ├── mod_can.c            # das can  (FDCAN2 CAN1 VESC + FDCAN3 CAN2 Expansão)
            └── mod_rc_serial.c      # das rc   (SBUS RXINV em J504) | das uart (J505/J506)
```

**Comportamento no boot:** os drivers habilitados em `das_v2_1.dts` executam sua rotina de inicialização durante o boot do kernel; se um sensor não responder por ausência ou falha de solda, o Zephyr marca o dispositivo como não pronto (`device_is_ready() == false`) sem travar o sistema. O `main()` sobe apenas o console USB-C (`das> `) e o *heartbeat* em `D202`, deixando os testes de leitura sob demanda no shell.

**O que ainda NÃO existe neste firmware:** gravação contínua de voo em `.bin` no MicroSD, telemetria binária via `das_protocol.h`, EKF/estimação de atitude, decodificação de telemetria VESC e leitura de nós CAN2.

---

## 2. Instalação e Build

Instruções detalhadas de instalação (Windows, Linux/WSL2 e solução de problemas com CMake 4.x / Zephyr SDK): [firmware/SETUP.md](SETUP.md).

Comandos rápidos no Windows (a partir da raiz do repositório):

```powershell
# Setup inicial (cria C:\zephyr_das, venv, Zephyr v4.1.0 e SDK ARM)
.\firmware\tools\setup_windows.ps1

# Build incremental
.\firmware\tools\build.ps1

# Build limpo (necessário após editar .dts, prj.conf ou CMakeLists.txt)
.\firmware\tools\build.ps1 -Clean
```

No Linux/WSL2 (dentro de `~/zephyr_das` com `.venv` ativado):

```bash
west build -p auto -b das_v2_1 das-firmware/app
```

Saídas geradas em `build/zephyr/`: `zephyr.bin` (USB DFU), `zephyr.hex` e `zephyr.elf`.

---

## 3. Gravação via USB-C DFU ou SWD

O `STM32G474RET6` possui bootloader USB DFU em ROM (`0x1FFF0000`).

1. **Entrar em modo DFU:**
   - Primeira gravação ou recuperação: segurar `SW201` (`BOOT0`), pressionar/soltar `SW202` (`RESET`) e soltar `SW201`;
   - Com o firmware já em execução: executar `das dfu` no console USB-C.
2. **Gravar:**
   - CLI: `west flash --runner dfu-util` (ou `dfu-util -a 0 -s 0x08000000:leave -D build/zephyr/zephyr.bin`);
   - GUI: STM32CubeProgrammer em modo **USB**, gravando `zephyr.bin` em `0x08000000`;
   - Debug SWD (`J202` + ST-Link): `west flash --runner stm32cubeprogrammer` ou `west debug --runner openocd`.

---

## 4. Comandos do Shell (`das> `)

Conectar um terminal serial na porta COM virtual **`DAS V2.1 AeroDesign ITA`** com **DTR habilitado** e pressionar `Enter`.

| Comando | Subsistema | Função |
| :--- | :--- | :--- |
| `das info` | Sistema / HSE `Y201` | Versão do firmware, placa, `SYSCLK` (`170 MHz`) e *uptime* |
| `das dfu` | ROM USB-C DFU | Salto por software para `0x1FFF0000` (`STM32 BOOTLOADER`) |
| `das ui test` | `D202`, `D203`, `BZ201` | Sequência RGB (R → G → B → Off) + bip a `2,7 kHz` |
| `das ui led <on\|off\|toggle>` | `D202` (`PC13`) | Controle direto do LED azul |
| `das ui buzzer <freq> <ms>` | `BZ201` (`PA1`) | Aciona buzzer em PWM (`200..10000 Hz`, `≤ 3000 ms`) |
| `das ui rgb <r> <g> <b>` | `D203` (`PB0`) | Define cor RGB (`0..255`) |
| `das imu status` | `SPI2` (`U301`, `U302`) | Verifica `device_is_ready()` de `ICM-42688-P`, `BMI088 Accel` e `Gyro` |
| `das imu read` | `SPI2` (`U301`, `U302`) | Lê 1 amostra de aceleração (`m/s²`, `|g|`) e giroscópio (`rad/s`) |
| `das imu stream [n]` | `SPI2` (`U301`, `U302`) | Imprime `n` amostras a `10 Hz` (padrão `20`, máx. `200`) |
| `das baro` | `I2C1` (`U303` `0x77`) | Reset, leitura PROM, pressão (`hPa`), temperatura (`°C`) e altitude ISA |
| `das mag` | `I2C1` (`U304` `0x0C`) | Pulso `PB1` (`MAG_RST`), valida `WAI = 0x10` e lê campo (`µT`) |
| `i2c scan i2c@40005400` | `I2C1` *(nativo Zephyr)* | Varredura de endereços (esperados `0x0C` e `0x77`) |
| `das gnss reset` | `U401` (`PB2`) | Pulsa `GPS_NRST` |
| `das gnss pps [seg]` | `U401` (`PA0`) | Conta pulsos `TIMEPULSE` (`1 Hz`) |
| `das gnss dump [seg]` | `U401` (`USART1`) | Imprime texto NMEA e total de bytes recebidos (`38400 bps`) |
| `das gnss bridge` | `J201` ↔ `USART1` | Ponte transparente USB-CDC ↔ `ZED-F9P` para *u-center* (sair via `SW202`) |
| `das sd detect` | `J501` (`PC5`) | Lê `SD_DET` |
| `das sd mount` / `unmount` / `ls` | `J501` (`SPI1` + FatFs) | Monta/desmonta `/SD:` e lista arquivos |
| `das sd test` | `J501` (`SPI1` + FatFs) | Grava e verifica byte a byte `16 KB` em `/SD:/das_test.bin` |
| `das can status` | `FDCAN2`, `FDCAN3` | Verifica prontidão de `CAN1` (`J502`) e `CAN2` (`J503`) |
| `das can send <1\|2> <id_hex>` | `J502` / `J503` | Transmite quadro de teste (`500 kbps`) |
| `das can monitor <1\|2> [seg]` | `J502` / `J503` | Monitora quadros STD/EXT recebidos |
| `das can loopback` | `J502` ↔ `J503` | Teste físico `CAN1 → CAN2` (requer cabo `H-H`/`L-L` e `120 Ω`) |
| `das rc sbus [seg]` | `J504` (`USART3` `RXINV`) | Decodifica 16 canais `SBUS` (`100k 8E2` invertido) e flags *failsafe* |
| `das uart loopback <telem\|exp>` | `J505` / `J506` | Teste `TX ↔ RX` em `USART2` ou `LPUART1` |

---

## 5. Adicionando Novos Módulos

1. Criar `firmware/app/src/modules/mod_<nome>.c` incluindo `"das_common.h"`.
2. Registrar subcomandos com `SHELL_SUBCMD_ADD((das), <nome>, ...)`.
3. Adicionar o `.c` em `firmware/app/CMakeLists.txt` e recompilar.
