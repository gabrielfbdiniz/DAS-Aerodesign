# Configuração do Ambiente Zephyr RTOS — DAS V2.1

Passos para instalar o ambiente de compilação do **Zephyr RTOS (`v4.1.0` + `SDK 0.17.0`)** e gerar `zephyr.bin` para a placa `das_v2_1`. Necessário apenas para quem vai editar e compilar o firmware (quem apenas grava um `.bin` pronto precisa somente do STM32CubeProgrammer ou `dfu-util`).

O workspace do Zephyr (`~1,2 GB` com `hal_stm32`, `.venv` e compilador ARM) fica fora do repositório (ex.: `C:\zephyr_das` no Windows ou `~/zephyr_das` no Linux) para evitar sincronização pelo OneDrive e limites de comprimento de caminho no Windows. Uma *Junction* / *symlink* em `das-firmware` aponta diretamente para `firmware/` no clone local.

---

## 1. Windows Nativo (Windows 10/11)

### Opção A — Script Automático
No PowerShell, a partir da raiz do repositório:

```powershell
Set-ExecutionPolicy -Scope CurrentUser RemoteSigned
.\firmware\tools\setup_windows.ps1
```

Para compilar depois do setup: `.\firmware\tools\build.ps1` (ou `.\firmware\tools\build.ps1 -Clean` após alterar `.dts`/`prj.conf`).

### Opção B — Instalação Manual

1. **Dependências via `winget`** (reabrir o terminal após concluir):
   ```powershell
   winget install Kitware.CMake Ninja-build.Ninja oss-winget.gperf Python.Python.3.12 Git.Git oss-winget.dtc wget 7zip.7zip
   ```
2. **Criar workspace e conectar `firmware/`** (substituir pelo caminho real do clone):
   ```powershell
   New-Item -ItemType Directory -Force -Path C:\zephyr_das\manifest | Out-Null
   New-Item -ItemType Junction -Path C:\zephyr_das\das-firmware -Target "C:\CAMINHO\DO\REPO\firmware"
   Copy-Item C:\zephyr_das\das-firmware\west.yml C:\zephyr_das\manifest\west.yml
   cd C:\zephyr_das
   ```
   *Nota:* copiar `west.yml` para `C:\zephyr_das\manifest\` impede que `west init -l` siga a *Junction* e crie `.west` dentro do repositório.
3. **Criar `.venv` e instalar `west`:**
   ```powershell
   Set-ExecutionPolicy -Scope CurrentUser RemoteSigned
   py -3.12 -m venv C:\zephyr_das\.venv
   C:\zephyr_das\.venv\Scripts\Activate.ps1
   pip install west
   ```
   *(Se `py -3.12` não existir, usar `& "$env:LOCALAPPDATA\Programs\Python\Python312\python.exe" -m venv C:\zephyr_das\.venv`.)*
4. **Baixar Zephyr `v4.1.0` (`cmsis`, `hal_stm32`, `fatfs`):**
   ```powershell
   west init -l C:\zephyr_das\manifest
   west update
   west zephyr-export
   pip install -r C:\zephyr_das\zephyr\scripts\requirements.txt
   ```
5. **Instalar Zephyr SDK `0.17.0` (`arm-zephyr-eabi`):**
   ```powershell
   curl.exe -L -o C:\zephyr_das\sdk_min.7z "https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.17.0/zephyr-sdk-0.17.0_windows-x86_64_minimal.7z"
   tar -xf C:\zephyr_das\sdk_min.7z -C C:\zephyr_das
   Remove-Item C:\zephyr_das\sdk_min.7z
   $env:Path += ";C:\Program Files\7-Zip"
   cmd /c "cd /d C:\zephyr_das\zephyr-sdk-0.17.0 && setup.cmd /t arm-zephyr-eabi /c"
   ```
6. **Registrar variáveis de ambiente do SDK (necessário com CMake 4.x):**
   ```powershell
   [Environment]::SetEnvironmentVariable("ZEPHYR_TOOLCHAIN_VARIANT", "zephyr", "User")
   [Environment]::SetEnvironmentVariable("ZEPHYR_SDK_INSTALL_DIR", "C:\zephyr_das\zephyr-sdk-0.17.0", "User")
   $env:ZEPHYR_TOOLCHAIN_VARIANT = "zephyr"
   $env:ZEPHYR_SDK_INSTALL_DIR = "C:\zephyr_das\zephyr-sdk-0.17.0"
   ```
7. **Build inicial:**
   ```powershell
   west build -p always -b das_v2_1 C:\zephyr_das\das-firmware\app
   ```
   Os binários são gerados em `C:\zephyr_das\build\zephyr\zephyr.bin` (`.hex` e `.elf`).

---

## 2. Linux (Ubuntu 22.04/24.04) ou WSL2

```bash
sudo apt update && sudo apt install -y git cmake ninja-build gperf ccache dfu-util \
  device-tree-compiler wget python3-dev python3-pip python3-venv xz-utils file

mkdir -p ~/zephyr_das/manifest
ln -s /caminho/para/DAS_V2/firmware ~/zephyr_das/das-firmware
cp ~/zephyr_das/das-firmware/west.yml ~/zephyr_das/manifest/west.yml
cd ~/zephyr_das

python3 -m venv ~/zephyr_das/.venv
source ~/zephyr_das/.venv/bin/activate
pip install west
west init -l ~/zephyr_das/manifest
west update
west zephyr-export
pip install -r ~/zephyr_das/zephyr/scripts/requirements.txt

west sdk install --toolchains arm-zephyr-eabi
west build -p always -b das_v2_1 ~/zephyr_das/das-firmware/app
```

No WSL2, o arquivo `\\wsl$\Ubuntu\home\<usuario>\zephyr_das\build\zephyr\zephyr.bin` pode ser gravado diretamente pelo STM32CubeProgrammer no Windows.

---

## 3. Fluxo Diário

- Alterações apenas em `.c` / `.h`: `west build` (ou `.\firmware\tools\build.ps1`).
- Alterações em `.dts`, `prj.conf`, `CMakeLists.txt` ou `Kconfig`: `west build -p always -b das_v2_1 <app>` (ou `.\firmware\tools\build.ps1 -Clean`).

---

## 4. Problemas Comuns

| Sintoma | Causa | Correção |
| :--- | :--- | :--- |
| `FindZephyr-sdk.cmake:57: "(" "zephyr" "STREQUAL" ")"` | CMake `4.x` + Zephyr `4.1.0` sem `ZEPHYR_TOOLCHAIN_VARIANT` definida | Executar o Passo 6 (`ZEPHYR_TOOLCHAIN_VARIANT=zephyr` e `ZEPHYR_SDK_INSTALL_DIR`). |
| `west sdk install` falha em `listsdk.cmake` | Incompatibilidade do mesmo script com CMake `4.x` | Baixar `sdk_min.7z` e rodar `setup.cmd /t arm-zephyr-eabi /c` (Passo 5). |
| `Zephyr SDK setup requires '7z'` | `7z` ausente do `PATH` | Instalar `7zip.7zip` e adicionar `C:\Program Files\7-Zip` ao `PATH`. |
| `setup.cmd` só imprime ajuda | Uso de `-t`/`-c` em vez de `/t`/`/c` no Windows | Executar `setup.cmd /t arm-zephyr-eabi /c`. |
| `.west` criado dentro do repositório | `west init -l` seguiu a *Junction* | Remover `.west` do repo, copiar `west.yml` para `C:\zephyr_das\manifest\` e rodar `west init -l C:\zephyr_das\manifest`. |
| `Activate.ps1` bloqueado no PowerShell | Política de execução padrão do Windows | `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned`. |
| Porta COM abre sem exibir `das> ` | DTR desabilitado no terminal serial | Habilitar DTR no cliente serial e pressionar `Enter`. |
