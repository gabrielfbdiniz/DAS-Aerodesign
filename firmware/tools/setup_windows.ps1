<#
.SYNOPSIS
    Configura automaticamente o workspace Zephyr RTOS (v4.1.0 + SDK 0.17.0) no Windows
    para o firmware da placa DAS V2.1 (AeroDesign ITA).

.DESCRIPTION
    Cria o workspace em C:\zephyr_das (fora do OneDrive), linka a pasta firmware/ deste
    repositorio via NTFS Junction, instala o venv Python + west, baixa o Zephyr enxuto
    (cmsis, hal_stm32, fatfs) e instala apenas o toolchain arm-zephyr-eabi.

.EXAMPLE
    .\firmware\tools\setup_windows.ps1
#>

[CmdletBinding()]
param(
    [string]$WorkspaceDir = "C:\zephyr_das"
)

$ErrorActionPreference = "Stop"

# Detecta automaticamente a pasta firmware/ deste repositorio
$FirmwareDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$ManifestDir = Join-Path $WorkspaceDir "manifest"
$JunctionDir = Join-Path $WorkspaceDir "das-firmware"
$VenvDir     = Join-Path $WorkspaceDir ".venv"
$SdkDir      = Join-Path $WorkspaceDir "zephyr-sdk-0.17.0"

Write-Host "=== Setup Zephyr RTOS — DAS V2.1 (AeroDesign ITA) ===" -ForegroundColor Cyan
Write-Host "Repositorio firmware : $FirmwareDir"
Write-Host "Workspace local      : $WorkspaceDir"

# 1. Atualiza PATH da sessao com pacotes do winget e 7-Zip
$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
$machPath = [Environment]::GetEnvironmentVariable("Path", "Machine")
$env:Path = "$userPath;$machPath;C:\Program Files\7-Zip"

# Verifica Python 3.12
$pyExe = "$env:LOCALAPPDATA\Programs\Python\Python312\python.exe"
if (-not (Test-Path $pyExe)) {
    Write-Host "[1/6] Instalando dependencias via winget..." -ForegroundColor Yellow
    winget install --accept-package-agreements --accept-source-agreements `
        Kitware.CMake Ninja-build.Ninja oss-winget.gperf Python.Python.3.12 Git.Git oss-winget.dtc wget 7zip.7zip
    $userPath = [Environment]::GetEnvironmentVariable("Path", "User")
    $machPath = [Environment]::GetEnvironmentVariable("Path", "Machine")
    $env:Path = "$userPath;$machPath;C:\Program Files\7-Zip"
}
if (-not (Test-Path $pyExe)) {
    throw "Python 3.12 nao encontrado em $pyExe. Instale via winget e reabra o PowerShell."
}
if (-not (Get-Command 7z -ErrorAction SilentlyContinue)) {
    throw "7-Zip (7z) nao encontrado no PATH. Instale 'winget install 7zip.7zip' e rode novamente."
}

# 2. Cria workspace e Junction para firmware/
Write-Host "[2/6] Criando workspace em $WorkspaceDir..." -ForegroundColor Yellow
New-Item -ItemType Directory -Force -Path $ManifestDir | Out-Null
if (-not (Test-Path $JunctionDir)) {
    New-Item -ItemType Junction -Path $JunctionDir -Target $FirmwareDir | Out-Null
}
Copy-Item -Force (Join-Path $FirmwareDir "west.yml") (Join-Path $ManifestDir "west.yml")

# 3. Cria venv e instala west
Write-Host "[3/6] Configurando ambiente Python (.venv) e west..." -ForegroundColor Yellow
if (-not (Test-Path (Join-Path $VenvDir "Scripts\python.exe"))) {
    & $pyExe -m venv $VenvDir
}
$env:Path = "$(Join-Path $VenvDir 'Scripts');$env:Path"
pip install --upgrade pip west

# 4. Inicializa west e baixa Zephyr v4.1.0 enxuto
Write-Host "[4/6] Baixando Zephyr v4.1.0 + cmsis + hal_stm32 + fatfs..." -ForegroundColor Yellow
Push-Location $WorkspaceDir
try {
    if (-not (Test-Path (Join-Path $WorkspaceDir ".west"))) {
        west init -l $ManifestDir
    }
    west update
    west zephyr-export
    pip install -r (Join-Path $WorkspaceDir "zephyr\scripts\requirements.txt")

    # 5. Instala Zephyr SDK 0.17.0 (apenas arm-zephyr-eabi)
    if (-not (Test-Path (Join-Path $SdkDir "arm-zephyr-eabi\bin\arm-zephyr-eabi-gcc.exe"))) {
        Write-Host "[5/6] Baixando e instalando Zephyr SDK 0.17.0 (arm-zephyr-eabi)..." -ForegroundColor Yellow
        $sdkArc = Join-Path $WorkspaceDir "sdk_min.7z"
        curl.exe -L -o $sdkArc "https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v0.17.0/zephyr-sdk-0.17.0_windows-x86_64_minimal.7z"
        tar -xf $sdkArc -C $WorkspaceDir
        Remove-Item -Force $sdkArc
        cmd /c "cd /d $SdkDir && setup.cmd /t arm-zephyr-eabi /c"
    } else {
        Write-Host "[5/6] Zephyr SDK 0.17.0 (arm-zephyr-eabi) ja instalado." -ForegroundColor Green
    }

    # 6. Salva variaveis de ambiente (necessario para CMake 4.x + Zephyr 4.1.0)
    Write-Host "[6/6] Registrando variaveis ZEPHYR_TOOLCHAIN_VARIANT e ZEPHYR_SDK_INSTALL_DIR..." -ForegroundColor Yellow
    [Environment]::SetEnvironmentVariable("ZEPHYR_TOOLCHAIN_VARIANT", "zephyr", "User")
    [Environment]::SetEnvironmentVariable("ZEPHYR_SDK_INSTALL_DIR", $SdkDir, "User")
    $env:ZEPHYR_TOOLCHAIN_VARIANT = "zephyr"
    $env:ZEPHYR_SDK_INSTALL_DIR   = $SdkDir

    Write-Host "`nExecutando primeiro build de validacao (das_v2_1)..." -ForegroundColor Cyan
    west build -p always -b das_v2_1 (Join-Path $JunctionDir "app")
} finally {
    Pop-Location
}

Write-Host "`n=== Setup concluido com sucesso! ===" -ForegroundColor Green
Write-Host "Binario gerado: $WorkspaceDir\build\zephyr\zephyr.bin"
Write-Host "Para recompilar no dia a dia, execute: .\firmware\tools\build.ps1"
