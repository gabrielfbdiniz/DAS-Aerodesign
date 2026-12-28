# Firmware — DAS V2.1 (`Zephyr RTOS` + `STM32G474RET6`)

**Status Atual:** 🟢 **Compilando com 0 erros (`Zephyr v4.1.0` + `SDK 0.17.0`)** — `zephyr.bin` gerado para `das_v2_1` (`FLASH: 164,7 KB / 512 KB = 31,4%` | `RAM: 46,8 KB / 128 KB = 35,7%`), aguardando gravação e validação física na placa montada.

> **Fonte única de pinagem, conectores, endereços I2C/SPI e orçamento de corrente:** consulte **[docs/INTERFACES_AND_PINOUT.md](../docs/INTERFACES_AND_PINOUT.md)**.

---

## 1. Arquitetura em 2 Camadas (Pensada para a Equipe do ITA)

O firmware foi dividido intencionalmente em duas camadas para que **novos membros (1º/2º ano e Engenharia Aeronáutica)** possam escrever algoritmos em **C padrão** sem precisar lidar com registradores nem DeviceTree:

```text
firmware/
├── west.yml                         # Manifesto Zephyr v4.1.0 (baixa apenas cmsis, hal_stm32 e fatfs)
├── zephyr/module.yml                # Expõe boards/ita/das_v2_1/ automaticamente para o west
├── boards/ita/das_v2_1/             # [CAMADA 1 — INFRAESTRUTURA DE HARDWARE]
│   ├── board.yml                    # Metadados HWMv2 (nome: das_v2_1, SoC: stm32g474xx)
│   ├── Kconfig.das_v2_1             # Seleciona SOC_STM32G474XX
│   ├── das_v2_1_defconfig           # Defaults da placa + saída .bin/.hex automática
│   ├── board.cmake                  # Runners dfu-util (USB-C), STM32CubeProgrammer e OpenOCD
│   ├── board.c                      # SYS_INIT PRE_KERNEL_1: LL_PWR_DisableDeadBatteryPD() (PB4/PB6 CAN!)
│   └── das_v2_1.dts                 # DeviceTree completo: HSE 16MHz→170MHz, USB, SPI1-3, I2C1-3, UARTs, FDCAN2/3
└── app/                             # [CAMADA 2 — APLICAÇÃO E MÓDULOS EM C PURO]
    ├── CMakeLists.txt               # Lista de módulos compilados
    ├── prj.conf                     # Kconfig: USB-CDC, Shell, ICM42688, BMI088, MS5611, FatFs, FDCAN
    └── src/
        ├── main.c                   # Boot mínimo (USB-C Shell + heartbeat D202 em PC13)
        ├── das_common.h             # Cabeçalho compartilhado do menu raiz "das"
        └── modules/                 # Cada subsistema vive no seu próprio arquivo C isolado:
            ├── mod_dfu.c            # das info | das dfu (salto por software p/ ROM USB-C DFU)
            ├── mod_ui.c             # das ui   (LED D202, Buzzer BZ201, RGB D203 SK6812MINI)
            ├── mod_imu.c            # das imu  (U301 ICM-42688-P + U302 BMI088 via SPI2)
            ├── mod_baro_mag.c       # das baro (U303 MS5611) | das mag (U304 IST8310 0x0C)
            ├── mod_gnss.c           # das gnss (U401 ZED-F9P USART1 + ponte transparente u-center)
            ├── mod_sd.c             # das sd   (J501 MicroSD SPI1 + FatFs /SD:)
            ├── mod_can.c            # das can  (FDCAN2 CAN1 VESC + FDCAN3 CAN2 Expansão)
            └── mod_rc_serial.c      # das rc   (FrSky/Futaba SBUS RXINV em J504) | das uart (J505/J506)
```

### Por que o `main.c` não inicializa sensores automaticamente no boot?
Em uma placa soldada manualmente, manter o boot mínimo (apenas USB-C + Shell + heartbeat) garante que **um sensor com problema de solda nunca trava a placa** — você sempre consegue abrir o terminal `das> ` na USB-C e testar cada bloco um por um.

---

## 2. Instalação do Ambiente Zephyr (Escolha 1 Caminho)

### Opção A — Linux Nativo ou Windows + WSL2 (Ubuntu) *(Mais rápido para compilar)*
1. Instale as dependências do sistema (Ubuntu 22.04/24.04):
   ```bash
   sudo apt update && sudo apt install -y git cmake ninja-build gperf ccache dfu-util \
     device-tree-compiler wget python3-dev python3-pip python3-venv python3-tk xz-utils file
   ```
2. Crie um ambiente Python isolado e instale o `west`:
   ```bash
   python3 -m venv ~/zephyr-venv
   source ~/zephyr-venv/bin/activate
   pip install west
   ```
3. Inicialize o workspace usando o manifesto enxuto do repositório (`firmware/west.yml`):
   ```bash
   mkdir -p ~/das_zephyr_ws && cd ~/das_zephyr_ws
   # Copie ou aponte para a pasta firmware/ deste repositório:
   west init -l /caminho/para/DAS_V2/firmware
   west update
   west zephyr-export
   pip install -r zephyr/scripts/requirements.txt
   ```
4. Instale o **Zephyr SDK** (apenas o compilador ARM, ~400 MB):
   ```bash
   west sdk install --toolchains arm-zephyr-eabi
   ```
*(Dica no WSL2: compile no WSL2 e grave o arquivo `build/zephyr/zephyr.bin` diretamente pelo Windows usando **STM32CubeProgrammer** ou `dfu-util.exe` — sem precisar configurar passthrough USB!)*

### Opção B — Windows Nativo (Testado e Validado pela Equipe — Sem WSL!)
> **Importante:** Crie o workspace em **`C:\zephyr_das`** (fora do OneDrive!) para evitar lentidão de sincronização e caminhos longos.

1. Instale as dependências pelo PowerShell via `winget`:
   ```powershell
   winget install Kitware.CMake Ninja-build.Ninja oss-winget.gperf Python.Python.3.12 Git.Git oss-winget.dtc wget 7zip.7zip
   ```
2. Crie o workspace em `C:\zephyr_das`, linke a pasta `firmware/` do repositório e crie o `venv`:
   ```powershell
   New-Item -ItemType Directory -Force -Path C:\zephyr_das\manifest | Out-Null
   New-Item -ItemType Junction -Path C:\zephyr_das\das-firmware -Target "C:\CAMINHO\DO\REPO\DAS V2\firmware"
   Copy-Item C:\zephyr_das\das-firmware\west.yml C:\zephyr_das\manifest\west.yml
   cd C:\zephyr_das
   py -3.12 -m venv C:\zephyr_das\.venv
   C:\zephyr_das\.venv\Scripts\Activate.ps1
   pip install west
   ```
3. Baixe o Zephyr `v4.1.0` enxuto (`cmsis`, `hal_stm32`, `fatfs`):
   ```powershell
   west init -l C:\zephyr_das\manifest
   west update
   west zephyr-export
   pip install -r C:\zephyr_das\zephyr\scripts\requirements.txt
   ```
4. Instale o **Zephyr SDK `0.17.0`** (apenas o compilador ARM):
   ```powershell
   curl.exe -L -o C:\zephyr_das\sdk_min.7z "https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.17.0/zephyr-sdk-0.17.0_windows-x86_64_minimal.7z"
   tar -xf C:\zephyr_das\sdk_min.7z -C C:\zephyr_das
   Remove-Item C:\zephyr_das\sdk_min.7z
   $env:Path += ";C:\Program Files\7-Zip"
   cmd /c "cd /d C:\zephyr_das\zephyr-sdk-0.17.0 && setup.cmd /t arm-zephyr-eabi /c"
   ```
5. Compile (em CMake 4.x no Windows, defina `ZEPHYR_TOOLCHAIN_VARIANT` e `ZEPHYR_SDK_INSTALL_DIR`):
   ```powershell
   $env:ZEPHYR_TOOLCHAIN_VARIANT = "zephyr"
   $env:ZEPHYR_SDK_INSTALL_DIR = "C:\zephyr_das\zephyr-sdk-0.17.0"
   west build -p always -b das_v2_1 C:\zephyr_das\das-firmware\app
   ```
   *(Nos builds seguintes após editar apenas arquivos `.c`, basta rodar `west build` — compila em ~2–5 segundos!)*

---

## 3. Como Compilar e Gravar via USB-C (Sem Precisar de ST-Link!)

### 3.1 Compilar para a placa `das_v2_1`
Dentro do workspace Zephyr (com o venv ativado):
```bash
west build -p auto -b das_v2_1 das-firmware/app
```
Os binários gerados ficam em:
- `build/zephyr/zephyr.bin` (para USB-C DFU)
- `build/zephyr/zephyr.hex` / `zephyr.elf` (para STM32CubeProgrammer / debug SWD)

### 3.2 Gravar pela USB-C (`J201`) usando a ROM DFU nativa do STM32G474
O `STM32G474RET6` possui **bootloader USB-C DFU permanente na ROM de fábrica** (`0x1FFF0000`, impossível de corromper):

1. **Coloque a placa em modo DFU** de uma de duas formas:
   - **Primeira gravação (ou placa travada):** segure **`SW201` (`BOOT0`)** → pressione e solte **`SW202` (`RESET`)** → solte `SW201`;
   - **Com este firmware já rodando:** abra o terminal USB-C e digite **`das dfu`** (não precisa apertar botão físico!).
2. **Grave o firmware:**
   - Via CLI (`dfu-util`):
     ```bash
     west flash --runner dfu-util
     # ou diretamente:
     dfu-util -a 0 -s 0x08000000:leave -D build/zephyr/zephyr.bin
     ```
   - Via interface gráfica (Windows): abra o **STM32CubeProgrammer**, selecione **USB** no canto superior direito, clique em **Connect**, escolha `build/zephyr/zephyr.bin` no endereço `0x08000000` e clique em **Start Programming**.
   - *(Para debug passo a passo com breakpoints via ST-Link em `J202`: `west flash --runner stm32cubeprogrammer` ou `west debug --runner openocd`.)*

---

## 4. Manual de Comandos do Console USB-C (`das> `)

Após gravar e resetar a placa, conecte um terminal serial (VS Code Serial Monitor, PuTTY, TeraTerm ou `minicom`) na porta COM virtual **`DAS V2.1 AeroDesign ITA`** (qualquer baud rate, ex.: `115200` — certifique-se de que **DTR** está habilitado no terminal). Pressione `Enter` para ver o prompt `das> `.

| Comando | Subsistema / Hardware | O que Faz |
| :--- | :--- | :--- |
| `das info` | Sistema / Clock `Y201` | Mostra versão do firmware, placa, `SYSCLK` (`170 MHz`) e *uptime* |
| `das dfu` | Bootloader ROM USB-C | Reinicia a placa em modo `STM32 BOOTLOADER` para gravação via USB-C |
| `das ui test` | `D202`, `D203`, `BZ201` | Testa sequência RGB (Vermelho → Verde → Azul) + bip no buzzer |
| `das ui led <on\|off\|toggle>` | `D202` (`PC13`) | Liga/desliga o LED azul de status |
| `das ui buzzer <freq> <ms>` | `BZ201` (`PA1` PWM) | Aciona o buzzer (ex.: `das ui buzzer 2700 200`) |
| `das ui rgb <r> <g> <b>` | `D203` (`PB0` SK6812) | Define cor do LED RGB (`0..255`, ex.: `das ui rgb 0 50 0`) |
| `das imu status` | `SPI2` (`U301` + `U302`) | Verifica se `ICM-42688-P`, `BMI088 Accel` e `BMI088 Gyro` responderam |
| `das imu read` | `SPI2` (`U301` + `U302`) | Lê 1 amostra de aceleração (`m/s²` + `|g|`) e giroscópio (`rad/s`) das 2 IMUs |
| `das imu stream [n]` | `SPI2` (`U301` + `U302`) | Exibe `n` amostras contínuas a `10 Hz` (padrão `20`) |
| `das baro` | `I2C1` (`U303` `0x77`) | Lê pressão (`hPa`), temperatura (`°C`) e altitude barométrica ISA (`m`) |
| `das mag` | `I2C1` (`U304` `0x0C`) | Pulsa `MAG_RST` (`PB1`), valida `WAI = 0x10` e lê campo magnético (`µT`) |
| `i2c scan i2c@40005400` | `I2C1` *(nativo Zephyr)* | Varre todos os endereços no `I2C1` (esperado encontrar `0x0C` e `0x77`) |
| `das gnss reset` | `U401` (`PB2`) | Pulsa reset de hardware (`GPS_NRST`) no `ZED-F9P` |
| `das gnss pps [seg]` | `U401` (`PA0`) | Conta pulsos `TIMEPULSE` (`1 Hz`) e mede intervalo em `ms` |
| `das gnss dump [seg]` | `U401` (`USART1`) | Mostra linhas NMEA / contagem de bytes recebidos do `ZED-F9P` |
| **`das gnss bridge`** | `J201` ↔ `USART1` | **Ativa ponte transparente USB-C ↔ `ZED-F9P`** para abrir no *u-center* (`38400 bps`) |
| `das sd detect` | `J501` (`PC5`) | Verifica se o cartão MicroSD está fisicamente inserido |
| `das sd test` | `J501` (`SPI1` + FatFs) | Monta `/SD:`, grava `16 KB` em `/SD:/das_test.bin` e verifica byte a byte |
| `das sd ls` | `J501` (`SPI1` + FatFs) | Lista arquivos na raiz do cartão MicroSD |
| `das can status` | `FDCAN2` + `FDCAN3` | Verifica inicialização de `CAN1` (`J502` VESC) e `CAN2` (`J503` Expansão) |
| `das can send <1\|2> <id>` | `J502` / `J503` | Envia quadro CAN de teste (`500 kbps`) |
| `das can monitor <1\|2> [s]` | `J502` / `J503` | Monitora tráfego no barramento (ex.: `das can monitor 1 10` para ver pacotes do VESC) |
| `das can loopback` | `J502` ↔ `J503` | Teste físico ponta a ponta `CAN1 → CAN2` (com cabo `H-H / L-L` + terminação `120 Ω`) |
| **`das rc sbus [seg]`** | `J504` (`USART3` `RXINV`) | Decodifica **16 canais `SBUS` (FrSky / Futaba)** em tempo real + *failsafe* |
| `das uart loopback <telem\|exp>` | `J505` / `J506` | Testa `TX ↔ RX` em `USART2` (`J505`) ou `LPUART1` (`J506`) com jumper local |

---

## 5. Como Adicionar um Novo Módulo (Ex.: EKF, Pitot CAN ou Log de Voo)

Para qualquer membro da equipe adicionar funcionalidade sem mexer em DeviceTree:
1. Crie um arquivo C em `firmware/app/src/modules/mod_meu_modulo.c`;
2. Inclua `#include "das_common.h"` e registre seus comandos com `SHELL_SUBCMD_ADD((das), meu_cmd, ...)`;
3. Adicione 1 linha em `firmware/app/CMakeLists.txt` dentro de `target_sources(app PRIVATE ...)`;
4. Recompile (`west build`) e grave via USB-C (`das dfu` → `west flash --runner dfu-util`).

---

## 6. Glossário Rápido de Zephyr (Guia de Estudo)

| Conceito | Arquivo no Projeto | O que Significa na Prática |
| :--- | :--- | :--- |
| **DeviceTree (`.dts`)** | `boards/ita/das_v2_1/das_v2_1.dts` | Mapa declarativo do hardware (quais pinos, clocks e chips existem na placa). Substitui dezenas de `#define` espalhados. |
| **Kconfig (`prj.conf`)** | `app/prj.conf` | Chave liga/desliga de recursos e drivers do sistema operacional (ex.: `CONFIG_ICM42688=y`, `CONFIG_SHELL=y`). |
| **`west`** | `firmware/west.yml` | Ferramenta de linha de comando do Zephyr que baixa dependências (`west update`), compila (`west build`) e grava (`west flash`). |
| **`SYS_INIT`** | `boards/ita/das_v2_1/board.c` | Registra uma função para rodar automaticamente em uma fase exata do boot (usamos em `PRE_KERNEL_1` para `UCPD_DBDIS` antes do FDCAN). |
| **Driver `sensor_*`** | `app/src/modules/mod_imu.c` | API unificada do Zephyr (`sensor_sample_fetch` + `sensor_channel_get`) que entrega aceleração, giroscópio e pressão já em unidades SI. |
| **Zephyr Shell** | `app/src/modules/*.c` | Terminal interativo com histórico e autocompletar (`Tab`) rodando em thread própria na porta USB-C. |

---

## 7. Documentos Relacionados
- **Pinout Completo e Requisitos de Hardware:** [docs/INTERFACES_AND_PINOUT.md](../docs/INTERFACES_AND_PINOUT.md)
- **Roteiro de Bancada e Errata:** [docs/BRINGUP_AND_VALIDATION.md](../docs/BRINGUP_AND_VALIDATION.md)
- **Operação GNSS RTK / PPK:** [docs/GUIA_OPERACAO_RTK_PPK.md](../docs/GUIA_OPERACAO_RTK_PPK.md)
