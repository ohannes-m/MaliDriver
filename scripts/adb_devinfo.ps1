#!/usr/bin/env pwsh
# adb_devinfo.ps1 — Diagnóstico somente leitura do device Redmi Note 10S (PowerShell)
# Uso: pwsh scripts/adb_devinfo.ps1
# Requer: ADB Wi-Fi conectado (adb connect IP:5555)

param(
    [Parameter(Mandatory=$false)]
    [string]$AdbPath = "adb",

    [Parameter(Mandatory=$false)]
    [string]$OutDir = "/data/local/tmp/malidriver-diag"
)

$ErrorActionPreference = "Stop"

function Log   { Write-Host "[INFO] $($args[0])" -ForegroundColor Cyan }
function Warn  { Write-Host "[WARN] $($args[0])" -ForegroundColor Yellow }
function Err   { Write-Host "[ERR ] $($args[0])" -ForegroundColor Red }
function Ok    { Write-Host "[OK  ] $($args[0])" -ForegroundColor Green }

$timestamp = Get-Date -Format "yyyyMMdd-HHmmss"
$logFile = "$OutDir/devinfo-$timestamp.log"

# Verifica ADB
if (-not (Get-Command $AdbPath -ErrorAction SilentlyContinue)) {
    Err "ADB não encontrado no PATH. Instale platform-tools."
    exit 1
}

# Verifica device conectado
$devices = & $AdbPath devices | Select-String "device$"
if (-not $devices) {
    Err "Nenhum device ADB conectado. Habilite ADB Wi-Fi no celular e rode: adb connect <IP>:5555"
    exit 1
}
Ok "Device ADB conectado ($($devices.Count) device(s))"

# Cria diretório de saída no device
& $AdbPath shell "mkdir -p '$OutDir'" | Out-Null

# Função para executar comando no device e logar
function Run-Cmd {
    param([string]$Cmd, [string]$Label)
    Log "=== $Label ==="
    "CMD: $Cmd" | Out-File -FilePath $logFile -Encoding utf8 -Append
    & $AdbPath shell $Cmd 2>&1 | ForEach-Object {
        $_ | Out-File -FilePath $logFile -Encoding utf8 -Append
        Write-Host $_
    }
    "" | Out-File -FilePath $logFile -Encoding utf8 -Append
}

# ===== INFORMAÇÕES BÁSICAS =====
Run-Cmd "getprop ro.build.version.release" "Android Version"
Run-Cmd "getprop ro.build.version.sdk" "API Level"
Run-Cmd "getprop ro.product.model" "Model"
Run-Cmd "getprop ro.product.device" "Device Codename"
Run-Cmd "getprop ro.build.id" "Build ID"
Run-Cmd "getprop ro.build.display.id" "Display ID"
Run-Cmd "getprop ro.miui.ui.version.name" "MIUI Version"
Run-Cmd "uname -r" "Kernel Version"
Run-Cmd "cat /proc/version" "Kernel Version (full)"

# ===== GPU E KBASE =====
Run-Cmd "ls -la /dev/mali* /dev/dri/ 2>/dev/null || true" "GPU Device Nodes"
Run-Cmd "cat /sys/class/misc/mali0/device/of_node/compatible 2>/dev/null || echo 'N/A'" "GPU Compatible String"
Run-Cmd "cat /sys/class/misc/mali0/device/of_node/status 2>/dev/null || echo 'N/A'" "GPU Status"
Run-Cmd "cat /sys/class/misc/mali0/device/vendor 2>/dev/null || echo 'N/A'" "GPU Vendor"
Run-Cmd "cat /sys/class/misc/mali0/device/device 2>/dev/null || echo 'N/A'" "GPU Device ID"

# Memory pools
Run-Cmd "ls -la /sys/class/misc/mali0/device/mem_pool* 2>/dev/null || echo 'N/A'" "GPU Memory Pools"
$pools = & $AdbPath shell "ls /sys/class/misc/mali0/device/mem_pool* 2>/dev/null | ForEach-Object { Split-Path $_ -Leaf }"
foreach ($pool in $pools) {
    if ($pool) {
        Run-Cmd "cat /sys/class/misc/mali0/device/$pool/size 2>/dev/null || echo 'N/A'" "Pool $pool size"
        Run-Cmd "cat /sys/class/misc/mali0/device/$pool/used 2>/dev/null || echo 'N/A'" "Pool $pool used"
    }
}

# ===== KBASE ABI (tentativa de query via ioctl) =====
Run-Cmd "cat /sys/class/misc/mali0/device/kbase_version 2>/dev/null || echo 'N/A'" "KBase Version (sysfs)"
Run-Cmd "cat /sys/class/misc/mali0/device/gpu_id 2>/dev/null || echo 'N/A'" "GPU ID (sysfs)"
Run-Cmd "cat /sys/class/misc/mali0/device/gpu_revision 2>/dev/null || echo 'N/A'" "GPU Revision (sysfs)"

# ===== DRIVER VULKAN ORIGINAL =====
Run-Cmd "ls -la /vendor/lib64/hw/vulkan*.so 2>/dev/null || echo 'N/A'" "Vulkan ICDs (vendor)"
Run-Cmd "ls -la /vendor/lib64/egl/libGLES*.so 2>/dev/null || echo 'N/A'" "GLES/EGL Libs (vendor)"
Run-Cmd "dumpsys graphics 2>/dev/null | head -100" "Graphics Service Info (dumpsys)"

# ===== PROPRIEDADES VULKAN DO DRIVER ORIGINAL =====
Run-Cmd "which vulkaninfo 2>/dev/null || echo 'vulkaninfo não instalado'" "vulkaninfo path"
& $AdbPath shell "VK_ICD_FILENAMES=/vendor/lib64/hw/vulkan.mt6785.so vulkaninfo --summary 2>/dev/null | head -50" 2>&1 | ForEach-Object {
    $_ | Out-File -FilePath $logFile -Encoding utf8 -Append
    Write-Host $_
} || $true

# ===== SELINUX E PERMISSÕES =====
Run-Cmd "getenforce" "SELinux Mode"
Run-Cmd "ls -Z /dev/mali0 2>/dev/null || echo 'N/A'" "SELinux Context /dev/mali0"
Run-Cmd "cat /proc/self/attr/current 2>/dev/null || echo 'N/A'" "Current SELinux Context"

# ===== ARQUITETURA E ABI =====
Run-Cmd "getprop ro.product.cpu.abi" "Primary ABI"
Run-Cmd "getprop ro.product.cpu.abilist" "ABI List"
Run-Cmd "uname -m" "Kernel Arch"

# ===== FINALIZAÇÃO =====
Log "=== DIAGNÓSTICO CONCLUÍDO ==="
Log "Log salvo em: $logFile (no device)"
Log "Para puxar para o PC: adb pull '$logFile' ."

# Tenta puxar automaticamente se estiver rodando localmente
if ($Host.UI.RawUI.WindowTitle -ne "") {
    $localLog = "logs/devinfo-$timestamp.log"
    if (-not (Test-Path "logs")) { New-Item -ItemType Directory -Path "logs" | Out-Null }
    Log "Puxando log para $localLog..."
    try {
        & $AdbPath pull "$logFile" "$localLog" 2>$null
        Ok "Log salvo localmente em $localLog"
    }
    catch {
        Warn "Não foi possível puxar automaticamente (rode manualmente: adb pull $logFile .)"
    }
}