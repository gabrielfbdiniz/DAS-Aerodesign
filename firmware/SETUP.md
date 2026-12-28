# Guia de Instalação do Ambiente Zephyr RTOS — DAS V2.1 (AeroDesign ITA)

Este guia documenta o passo a passo **testado em campo** para qualquer membro da equipe configurar o ambiente de compilação do **Zephyr RTOS (`v4.1.0` + `SDK 0.17.0`)** no próprio computador e gerar o binário (`zephyr.bin`) da placa **`das_v2_1`**.

---

## Quem Precisa Fazer Este Setup?

- **Precisa fazer (1 única vez por computador):** qualquer membro que for **editar e compilar** o firmware em C / Zephyr.
- **NÃO precisa fazer:** membros que vão mexer apenas no **KiCad** (`hardware/`), documentação (`docs/`) ou apenas gravar um `zephyr.bin` já compilado (basta instalar o **STM32CubeProgrammer** ou `dfu-util`).

> **Você NÃO precisa instalar VS Code nem a extensão Zephyr Workbench.** Todo o fluxo funciona em qualquer editor (Antigravity, VS Code, Neovim, etc.) + terminal.

---

## Por que o Workspace Fica em `C:\zephyr_das` (Fora do Repositório)?

O código da equipe em `firmware/` é leve e versionado no Git. Já o sistema operacional Zephyr, a biblioteca HAL da ST (`hal_stm32`), o `venv` Python e o compilador ARM (`~1,2 GB` no total) **não entram no Git** e devem ficar fora do OneDrive/Google Drive:
1. Evita que o OneDrive tente sincronizar milhares de arquivos `.o` de compilação;
2. Mantém o caminho curto (`C:\zephyr_das`), evitando limites de comprimento de caminho do Windows no CMake/Ninja;
3. Um link (*Junction*) em `C:\zephyr_das\das-firmware` aponta ao vivo para a pasta `firmware/` onde você clonou o repositório — tudo o que você editar no repositório compila imediatamente!

---

## Parte 1 — Windows Nativo (Sem WSL — Testado no Windows 10/11)

### Jeito Rápido (Script Automático)
Abra o **PowerShell** na raiz do repositório clonado (`DAS V2/`) e execute:
```powershell
Set-ExecutionPolicy -Scope CurrentUser RemoteSigned
.\firmware\tools\setup_windows.ps1
```
O script executa automaticamente todos os passos abaixo, detectando sozinho onde você clonou o repositório. Depois, para compilar no dia a dia, basta rodar `.\firmware\tools\build.ps1`.

---

### Jeito Manual (Passo a Passo Didático — Recomendado para Aprender)

#### Passo 1 — Instalar ferramentas base via `winget`
Abra o **PowerShell** e instale todas as dependências de uma vez:
```powershell
winget install Kitware.CMake Ninja-build.Ninja oss-winget.gperf Python.Python.3.12 Git.Git oss-winget.dtc wget 7zip.7zip
```
> **Importante:** Feche e abra novamente o terminal (ou o editor) após o `winget` concluir para que os programas entrem no `PATH`.

#### Passo 2 — Criar `C:\zephyr_das` e conectar sua pasta `firmware/`
Substitua `"C:\CAMINHO\DO\SEU\REPO\firmware"` pelo caminho real onde você clonou o repositório:
```powershell
New-Item -ItemType Directory -Force -Path C:\zephyr_das\manifest | Out-Null
New-Item -ItemType Junction -Path C:\zephyr_das\das-firmware -Target "C:\CAMINHO\DO\SEU\REPO\firmware"
Copy-Item C:\zephyr_das\das-firmware\west.yml C:\zephyr_das\manifest\west.yml
cd C:\zephyr_das
```
*(Por que copiamos `west.yml` para `C:\zephyr_das\manifest`? Porque o `west init -l` segue links simbólicos até o alvo real; usando a cópia local garantimos que `.west` fique em `C:\zephyr_das` e nunca dentro do repositório/OneDrive!)*

#### Passo 3 — Criar ambiente Python (`venv`) e instalar o `west`
```powershell
Set-ExecutionPolicy -Scope CurrentUser RemoteSigned
py -3.12 -m venv C:\zephyr_das\.venv
C:\zephyr_das\.venv\Scripts\Activate.ps1
pip install west
```
*(Se `py -3.12` não for encontrado, use o caminho direto `& "$env:LOCALAPPDATA\Programs\Python\Python312\python.exe" -m venv C:\zephyr_das\.venv`.)*

#### Passo 4 — Baixar o Zephyr `v4.1.0` enxuto (`cmsis`, `hal_stm32`, `fatfs`)
```powershell
west init -l C:\zephyr_das\manifest
west update
west zephyr-export
pip install -r C:\zephyr_das\zephyr\scripts\requirements.txt
```
*(Confirme que `west init -l` imprimiu `Creating C:\zephyr_das\.west`.)*

#### Passo 5 — Instalar o Zephyr SDK `0.17.0` (Apenas compilador ARM)
```powershell
curl.exe -L -o C:\zephyr_das\sdk_min.7z "https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.17.0/zephyr-sdk-0.17.0_windows-x86_64_minimal.7z"
tar -xf C:\zephyr_das\sdk_min.7z -C C:\zephyr_das
Remove-Item C:\zephyr_das\sdk_min.7z
$env:Path += ";C:\Program Files\7-Zip"
cmd /c "cd /d C:\zephyr_das\zephyr-sdk-0.17.0 && setup.cmd /t arm-zephyr-eabi /c"
```
*(No Windows, o `setup.cmd` exige `7z` no PATH e usa barras `/t` e `/c` em vez de hífen.)*

#### Passo 6 — Salvar variáveis de ambiente do SDK (Uma única vez!)
Para nunca mais precisar digitar essas variáveis em novos terminais (especialmente necessário com CMake 4.x):
```powershell
[Environment]::SetEnvironmentVariable("ZEPHYR_TOOLCHAIN_VARIANT", "zephyr", "User")
[Environment]::SetEnvironmentVariable("ZEPHYR_SDK_INSTALL_DIR", "C:\zephyr_das\zephyr-sdk-0.17.0", "User")
$env:ZEPHYR_TOOLCHAIN_VARIANT = "zephyr"
$env:ZEPHYR_SDK_INSTALL_DIR = "C:\zephyr_das\zephyr-sdk-0.17.0"
```

#### Passo 7 — Primeiro build de validação da placa `das_v2_1`
```powershell
west build -p always -b das_v2_1 C:\zephyr_das\das-firmware\app
```
Resultado esperado ao final:
```text
[240/240] Linking C executable zephyr\zephyr.elf
Memory region         Used Size  Region Size  %age Used
           FLASH:      ~165 KB       512 KB      ~31%
             RAM:       ~47 KB       128 KB      ~36%
```
Os binários estarão em **`C:\zephyr_das\build\zephyr\zephyr.bin`** (e `.hex` / `.elf`).

---

## Parte 2 — Linux Nativo (Ubuntu 22.04/24.04) ou Windows + WSL2

```bash
# 1. Dependências do sistema
sudo apt update && sudo apt install -y git cmake ninja-build gperf ccache dfu-util \
  device-tree-compiler wget python3-dev python3-pip python3-venv xz-utils file

# 2. Workspace em ~/zephyr_das (fora do OneDrive)
mkdir -p ~/zephyr_das/manifest
ln -s /caminho/para/DAS_V2/firmware ~/zephyr_das/das-firmware
cp ~/zephyr_das/das-firmware/west.yml ~/zephyr_das/manifest/west.yml
cd ~/zephyr_das

# 3. venv + west + Zephyr v4.1.0 enxuto
python3 -m venv ~/zephyr_das/.venv
source ~/zephyr_das/.venv/bin/activate
pip install west
west init -l ~/zephyr_das/manifest
west update
west zephyr-export
pip install -r ~/zephyr_das/zephyr/scripts/requirements.txt

# 4. Zephyr SDK 0.17.0 (apenas ARM)
west sdk install --toolchains arm-zephyr-eabi

# 5. Primeiro build
west build -p always -b das_v2_1 ~/zephyr_das/das-firmware/app
```
*(No WSL2, após compilar, você pode gravar o arquivo `\\wsl$\Ubuntu\home\<usuario>\zephyr_das\build\zephyr\zephyr.bin` direto pelo **STM32CubeProgrammer** no Windows, sem precisar configurar passthrough USB!)*

---

## Parte 3 — Fluxo Diário (Depois de Instalado)

Toda vez que abrir um novo terminal para programar:

**No Windows (PowerShell):**
```powershell
# Opção 1: script rápido a partir da raiz do repositório
.\firmware\tools\build.ps1

# Opção 2: comando direto no workspace
cd C:\zephyr_das
.\.venv\Scripts\Activate.ps1
west build
```

**No Linux / WSL2:**
```bash
cd ~/zephyr_das && source .venv/bin/activate && west build
```

> **Quando usar `-p always` (build limpo)?**
> - Editou apenas arquivos **`.c` ou `.h`**: rode apenas **`west build`** (`~2–5 segundos`!).
> - Editou **`.dts`, `prj.conf`, `CMakeLists.txt` ou `Kconfig`**: rode **`west build -p always -b das_v2_1 C:\zephyr_das\das-firmware\app`** (ou `.\firmware\tools\build.ps1 -Clean`).

---

## Parte 4 — Solução Rápida de Problemas Reais (Troubleshooting)

| Erro Encontrado | Causa | Solução |
| :--- | :--- | :--- |
| `FindZephyr-sdk.cmake:57: "(" "zephyr" "STREQUAL" ")"` | CMake `4.x` + Zephyr `4.1.0` com `ZEPHYR_TOOLCHAIN_VARIANT` indefinida | Rodar o **Passo 6** (`ZEPHYR_TOOLCHAIN_VARIANT=zephyr` e `ZEPHYR_SDK_INSTALL_DIR=C:\zephyr_das\zephyr-sdk-0.17.0`). |
| `west sdk install` falha em `listsdk.cmake` | Mesmo bug do CMake `4.x` quando ainda não há SDK registrado | Usar o download direto do `sdk_min.7z` + `setup.cmd /t arm-zephyr-eabi /c` (**Passo 5**). |
| `Zephyr SDK setup requires '7z'` | `7-Zip` não está no PATH da sessão atual | Instalar `winget install 7zip.7zip` e rodar `$env:Path += ";C:\Program Files\7-Zip"`. |
| `setup.cmd` só imprime a ajuda e não instala | Usou `-t` / `-c` (sintaxe Linux) em vez de `/t` / `/c` (Windows) | Usar **`setup.cmd /t arm-zephyr-eabi /c`**. |
| `west init -l` cria `.west` dentro da pasta do repositório/OneDrive | `west` seguiu a *Junction* até o caminho físico real | Deletar o `.west` de dentro do repositório, copiar `west.yml` para `C:\zephyr_das\manifest\` e rodar `west init -l C:\zephyr_das\manifest`. |
| `Activate.ps1` bloqueado por política de execução | Restrição padrão de scripts no PowerShell do Windows | Rodar uma única vez: `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned`. |
| `New-Item: Falta um argumento para o parâmetro 'Value'` | Quebra de linha ao copiar o comando entre `-Target` e o caminho | Garantir que `New-Item -ItemType Junction -Path ... -Target "..."` fique em uma única linha. |
| Porta COM USB-C abre mas não mostra `das> ` | Terminal serial sem **DTR** habilitado | Ativar **DTR** nas configurações do terminal (PuTTY/TeraTerm/VS Code Serial Monitor) e pressionar `Enter`. |

---

## Próximo Passo
Com o `zephyr.bin` gerado, siga [firmware/README.md](README.md#32-gravar-pela-usb-c-j201-usando-a-rom-dfu-nativa-do-stm32g474) para gravar via USB-C DFU e testar todos os comandos do console (`das info`, `das ui`, `das imu`, `das baro`, `das mag`, `das gnss`, `das sd`, `das can`, `das rc`).
