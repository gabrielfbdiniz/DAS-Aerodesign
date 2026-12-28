<#
.SYNOPSIS
    Compila rapidamente o firmware DAS V2.1 (Zephyr RTOS) no Windows.

.EXAMPLE
    .\firmware\tools\build.ps1          # Build incremental rapido (~3 s)
    .\firmware\tools\build.ps1 -Clean   # Build limpo (-p always), usar apos editar .dts ou prj.conf
#>

[CmdletBinding()]
param(
    [switch]$Clean,
    [string]$WorkspaceDir = "C:\zephyr_das"
)

$ErrorActionPreference = "Stop"

$VenvScripts = Join-Path $WorkspaceDir ".venv\Scripts"
$SdkDir      = Join-Path $WorkspaceDir "zephyr-sdk-0.17.0"
$AppDir      = Join-Path $WorkspaceDir "das-firmware\app"

if (-not (Test-Path (Join-Path $VenvScripts "west.exe"))) {
    throw "Workspace Zephyr nao encontrado em $WorkspaceDir. Execute primeiro .\firmware\tools\setup_windows.ps1"
}

$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
$machPath = [Environment]::GetEnvironmentVariable("Path", "Machine")
$env:Path = "$VenvScripts;$userPath;$machPath"
$env:ZEPHYR_TOOLCHAIN_VARIANT = "zephyr"
$env:ZEPHYR_SDK_INSTALL_DIR   = $SdkDir

Push-Location $WorkspaceDir
try {
    if ($Clean -or -not (Test-Path (Join-Path $WorkspaceDir "build\build.ninja"))) {
        west build -p always -b das_v2_1 $AppDir
    } else {
        west build
    }
} finally {
    Pop-Location
}

Write-Host "`nBinario pronto: $WorkspaceDir\build\zephyr\zephyr.bin" -ForegroundColor Green
