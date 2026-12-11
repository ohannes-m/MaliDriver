#!/usr/bin/env pwsh
# adb_pull_logs.ps1 — Coleta logs do device para análise local (PowerShell)
# Uso: pwsh scripts/adb_pull_logs.ps1 [-DestDir <path>]

param(
    [Parameter(Mandatory=$false)]
    [string]$AdbPath = "adb",

    [Parameter(Mandatory=$false)]
    [string]$DestDir = "logs/device-$(Get-Date -Format 'yyyyMMdd-HHmmss')",

    [Parameter(Mandatory=$false)]
    [string]$RemoteTestDir = "/data/local/tmp/malidriver-test"
)

$ErrorActionPreference = "Continue"

function Log   { Write-Host "[INFO] $($args[0])" -ForegroundColor Cyan }
function Warn  { Write-Host "[WARN] $($args[0])" -ForegroundColor Yellow }
function Err   { Write-Host "[ERR ] $($args[0])" -ForegroundColor Red }
function Ok    { Write-Host "[OK  ] $($args[0])" -ForegroundColor Green }

# Verifica device
$devices = & $AdbPath devices | Select-String "device$"
if (-not $devices) {
    Err "Nenhum device ADB conectado"
    exit 1
}

if (-not (Test-Path $DestDir)) { New-Item -ItemType Directory -Path $DestDir | Out-Null }
Ok "Diretório de destino: $DestDir"

# Logcat Vulkan tags
Log "Coletando logcat (tags Vulkan)..."
try {
    & $AdbPath logcat -d -v brief -s "Vulkan*","vulkan*","loader*","Layer*","Mali*","kbase*","panvk*","panfrost*" 2>$null | Out-File -FilePath "$DestDir/logcat-vulkan.log" -Encoding utf8
    $lines = (Get-Content "$DestDir/logcat-vulkan.log").Count
    Ok "logcat-vulkan.log salvo ($lines linhas)"
}
catch {
    Warn "logcat falhou"
}

# Logcat geral (últimas 2000 linhas)
Log "Coletando logcat geral (últimas 2000 linhas)..."
try {
    & $AdbPath logcat -d -v brief -t 2000 2>$null | Out-File -FilePath "$DestDir/logcat-general.log" -Encoding utf8
    $lines = (Get-Content "$DestDir/logcat-general.log").Count
    Ok "logcat-general.log salvo ($lines linhas)"
}
catch {
    Warn "logcat geral falhou"
}

# Logs do app de teste
Log "Coletando logs do app de teste..."
try {
    & $AdbPath shell "ls -la '$RemoteTestDir' 2>/dev/null" | Out-File -FilePath "$DestDir/remote-test-dir-ls.log" -Encoding utf8
}
catch { }
try {
    & $AdbPath pull "$RemoteTestDir" "$DestDir/malidriver-test/" 2>$null
    Ok "Diretório de teste puxado"
}
catch {
    Warn "Diretório de teste não existe ou vazio"
}

# Dmesg (requer root, tenta mesmo assim)
Log "Tentando dmesg (requer root)..."
try {
    & $AdbPath shell "dmesg 2>/dev/null | tail -500" | Out-File -FilePath "$DestDir/dmesg.log" -Encoding utf8
    if ((Get-Item "$DestDir/dmesg.log").Length -gt 0) {
        $lines = (Get-Content "$DestDir/dmesg.log").Count
        Ok "dmesg.log salvo ($lines linhas)"
    }
    else {
        Remove-Item "$DestDir/dmesg.log" -ErrorAction SilentlyContinue
    }
}
catch {
    Warn "dmesg falhou (precisa root)"
}

# Propriedades do sistema
Log "Coletando propriedades do sistema..."
try {
    & $AdbPath shell getprop | Out-File -FilePath "$DestDir/getprop.log" -Encoding utf8
    Ok "getprop.log salvo"
}
catch {
    Warn "getprop falhou"
}

# Informações de memória
Log "Coletando info de memória..."
try {
    & $AdbPath shell "cat /proc/meminfo" | Out-File -FilePath "$DestDir/meminfo.log" -Encoding utf8
    & $AdbPath shell "cat /proc/buddyinfo" | Out-File -FilePath "$DestDir/buddyinfo.log" -Encoding utf8
    Ok "meminfo, buddyinfo salvos"
}
catch {
    Warn "meminfo falhou"
}

# GPU kbase stats
Log "Coletando stats kbase..."
try {
    & $AdbPath shell "cat /sys/class/misc/mali0/device/gpu_utilization 2>/dev/null || echo 'N/A'" | Out-File -FilePath "$DestDir/gpu-util.log" -Encoding utf8
    & $AdbPath shell "cat /sys/class/misc/mali0/device/gpu_freq_cur 2>/dev/null || echo 'N/A'" | Out-File -FilePath "$DestDir/gpu-freq.log" -Encoding utf8
    & $AdbPath shell "cat /sys/class/misc/mali0/device/gpu_freq_max 2>/dev/null || echo 'N/A'" | Out-File -FilePath "$DestDir/gpu-freq.log" -Encoding utf8 -Append
    $pools = & $AdbPath shell "ls /sys/class/misc/mali0/device/mem_pool* 2>/dev/null | ForEach-Object { Split-Path $_ -Leaf }"
    foreach ($pool in $pools) {
        if ($pool) {
            & $AdbPath shell "cat /sys/class/misc/mali0/device/$pool/size 2>/dev/null" | Out-File -FilePath "$DestDir/${pool}-size.log" -Encoding utf8
            & $AdbPath shell "cat /sys/class/misc/mali0/device/$pool/used 2>/dev/null" | Out-File -FilePath "$DestDir/${pool}-used.log" -Encoding utf8
        }
    }
    Ok "GPU stats salvos"
}
catch {
    Warn "GPU stats falhou"
}

# Resumo
Log "=== COLETA CONCLUÍDA ==="
Log "Arquivos em: $DestDir"
Get-ChildItem $DestDir | ForEach-Object { Write-Host "  $($_.Name) - $($_.Length) bytes" }