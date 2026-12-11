#!/usr/bin/env pwsh
# adb_test_icd.ps1 — Testa carregamento do ICD Vulkan custom no device (PowerShell)
# Uso: pwsh scripts/adb_test_icd.ps1 [-LocalLib <path>] [-LocalIcdJson <path>] [-TestAppApk <path>]
# Requer: ADB Wi-Fi conectado, libvulkan_mali_custom.so + vk_icd.json gerados pelo CI

param(
    [Parameter(Mandatory=$false)]
    [string]$AdbPath = "adb",

    [Parameter(Mandatory=$false)]
    [string]$LocalLib = "build-output/arm64/libvulkan_mali_custom.so",

    [Parameter(Mandatory=$false)]
    [string]$LocalIcdJson = "build-output/arm64/vk_icd.json",

    [Parameter(Mandatory=$false)]
    [string]$TestAppApk = "build-output/test-app.apk",

    [Parameter(Mandatory=$false)]
    [string]$RemoteDir = "/data/local/tmp/malidriver-test",

    [Parameter(Mandatory=$false)]
    [string]$TestAppPkg = "com.malidriver.test"
)

$ErrorActionPreference = "Stop"

function Log   { Write-Host "[INFO] $($args[0])" -ForegroundColor Cyan }
function Warn  { Write-Host "[WARN] $($args[0])" -ForegroundColor Yellow }
function Err   { Write-Host "[ERR ] $($args[0])" -ForegroundColor Red }
function Ok    { Write-Host "[OK  ] $($args[0])" -ForegroundColor Green }

$remoteLib = "$RemoteDir/libvulkan_mali_custom.so"
$remoteIcd = "$RemoteDir/vk_icd.json"

# Verifica arquivos locais
if (-not (Test-Path $LocalLib)) {
    Err "Lib não encontrada: $LocalLib"
    Err "Rode o CI primeiro: gh workflow run build.yml"
    exit 1
}
if (-not (Test-Path $LocalIcdJson)) {
    Err "ICD JSON não encontrado: $LocalIcdJson"
    exit 1
}
Ok "Arquivos locais encontrados"

# Verifica device
$devices = & $AdbPath devices | Select-String "device$"
if (-not $devices) {
    Err "Nenhum device ADB conectado"
    exit 1
}
Ok "Device conectado"

# Cria diretório remoto
& $AdbPath shell "mkdir -p '$RemoteDir'" | Out-Null

# Push da lib e ICD
Log "Enviando lib e ICD para device..."
try {
    & $AdbPath push $LocalLib $remoteLib >$null
    Ok "Lib enviada"
}
catch {
    Err "Falha no push da lib"
    exit 1
}
try {
    & $AdbPath push $LocalIcdJson $remoteIcd >$null
    Ok "ICD JSON enviado"
}
catch {
    Err "Falha no push do ICD"
    exit 1
}

# Verifica se ICD JSON aponta para o caminho correto
Log "Verificando ICD JSON..."
& $AdbPath shell "cat '$remoteIcd'"

# Instala app de teste se fornecido
if (Test-Path $TestAppApk) {
    Log "Instalando app de teste..."
    try {
        & $AdbPath install -r $TestAppApk >$null
        Ok "App instalado"
    }
    catch {
        Warn "Falha ao instalar app (pode já estar instalado)"
    }
}
else {
    Warn "APK de teste não encontrado: $TestAppApk — pulando instalação"
}

# Testa enumeração via app de teste
Log "Testando enumeração Vulkan com ICD custom..."
$cmd = "VK_ICD_FILENAMES='$remoteIcd' VK_LOADER_DEBUG=all '$TestAppPkg'/com.malidriver.test.VulkanEnumTest 2>&1"
$result = & $AdbPath shell $cmd 2>&1
if ($LASTEXITCODE -ne 0) {
    Warn "Comando direto falhou — tentando via am start..."
    & $AdbPath shell "am start -n '$TestAppPkg/.VulkanEnumActivity' --es VK_ICD_FILENAMES '$remoteIcd' --es VK_LOADER_DEBUG all 2>&1"
}

# Tenta rodar vulkaninfo se disponível no device
Log "Tentando vulkaninfo com ICD custom..."
& $AdbPath shell "VK_ICD_FILENAMES='$remoteIcd' vulkaninfo --summary 2>&1 | head -30" 2>&1 | ForEach-Object { Write-Host $_ } || Warn "vulkaninfo não disponível no device"

Log "Teste ICD concluído. Verifique logs do app (logcat -s VulkanEnumTest) ou output acima."