#!/bin/bash
# adb_devinfo.sh — Diagnóstico somente leitura do device Redmi Note 10S
# Uso: bash scripts/adb_devinfo.sh
# Requer: ADB Wi-Fi conectado (adb connect IP:5555)

set -euo pipefail

ADB="${ADB:-adb}"
OUTDIR="${OUTDIR:-/data/local/tmp/malidriver-diag}"
TIMESTAMP="$(date +%Y%m%d-%H%M%S)"
LOGFILE="${OUTDIR}/devinfo-${TIMESTAMP}.log"

# Cores para output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

log() { echo -e "${BLUE}[INFO]${NC} $*" | tee -a "$LOGFILE"; }
warn() { echo -e "${YELLOW}[WARN]${NC} $*" | tee -a "$LOGFILE"; }
err() { echo -e "${RED}[ERR ]${NC} $*" | tee -a "$LOGFILE"; }
ok() { echo -e "${GREEN}[OK  ]${NC} $*" | tee -a "$LOGFILE"; }

# Verifica ADB
if ! command -v "$ADB" &>/dev/null; then
    err "ADB não encontrado no PATH. Instale platform-tools."
    exit 1
fi

# Verifica device conectado
DEVICES="$($ADB devices | grep -v "List" | grep -v "^$" | wc -l)"
if [ "$DEVICES" -eq 0 ]; then
    err "Nenhum device ADB conectado. Habilite ADB Wi-Fi no celular e rode: adb connect <IP>:5555"
    exit 1
fi
ok "Device ADB conectado ($DEVICES device(s))"

# Cria diretório de saída no device
$ADB shell "mkdir -p '$OUTDIR'"

# Função para executar comando no device e logar
run_cmd() {
    local cmd="$1"
    local label="$2"
    log "=== $label ==="
    echo "CMD: $cmd" >> "$LOGFILE"
    $ADB shell "$cmd" 2>&1 | tee -a "$LOGFILE"
    echo "" >> "$LOGFILE"
}

# ===== INFORMAÇÕES BÁSICAS =====
run_cmd "getprop ro.build.version.release" "Android Version"
run_cmd "getprop ro.build.version.sdk" "API Level"
run_cmd "getprop ro.product.model" "Model"
run_cmd "getprop ro.product.device" "Device Codename"
run_cmd "getprop ro.build.id" "Build ID"
run_cmd "getprop ro.build.display.id" "Display ID"
run_cmd "getprop ro.miui.ui.version.name" "MIUI Version"
run_cmd "uname -r" "Kernel Version"
run_cmd "cat /proc/version" "Kernel Version (full)"

# ===== GPU E KBASE =====
run_cmd "ls -la /dev/mali* /dev/dri/ 2>/dev/null || true" "GPU Device Nodes"
run_cmd "cat /sys/class/misc/mali0/device/of_node/compatible 2>/dev/null || echo 'N/A'" "GPU Compatible String"
run_cmd "cat /sys/class/misc/mali0/device/of_node/status 2>/dev/null || echo 'N/A'" "GPU Status"
run_cmd "cat /sys/class/misc/mali0/device/vendor 2>/dev/null || echo 'N/A'" "GPU Vendor"
run_cmd "cat /sys/class/misc/mali0/device/device 2>/dev/null || echo 'N/A'" "GPU Device ID"

# Memory pools
run_cmd "ls -la /sys/class/misc/mali0/device/mem_pool* 2>/dev/null || echo 'N/A'" "GPU Memory Pools"
for pool in $($ADB shell "ls /sys/class/misc/mali0/device/mem_pool* 2>/dev/null | xargs -n1 basename"); do
    run_cmd "cat /sys/class/misc/mali0/device/${pool}/size 2>/dev/null || echo 'N/A'" "Pool ${pool} size"
    run_cmd "cat /sys/class/misc/mali0/device/${pool}/used 2>/dev/null || echo 'N/A'" "Pool ${pool} used"
done

# ===== KBASE ABI (tentativa de query via ioctl) =====
# Nota: ioctls precisam de app nativo; aqui só listamos o que é acessível via sysfs
run_cmd "cat /sys/class/misc/mali0/device/kbase_version 2>/dev/null || echo 'N/A'" "KBase Version (sysfs)"
run_cmd "cat /sys/class/misc/mali0/device/gpu_id 2>/dev/null || echo 'N/A'" "GPU ID (sysfs)"
run_cmd "cat /sys/class/misc/mali0/device/gpu_revision 2>/dev/null || echo 'N/A'" "GPU Revision (sysfs)"

# ===== DRIVER VULKAN ORIGINAL =====
run_cmd "ls -la /vendor/lib64/hw/vulkan*.so 2>/dev/null || echo 'N/A'" "Vulkan ICDs (vendor)"
run_cmd "ls -la /vendor/lib64/egl/libGLES*.so 2>/dev/null || echo 'N/A'" "GLES/EGL Libs (vendor)"
run_cmd "dumpsys graphics 2>/dev/null | head -100" "Graphics Service Info (dumpsys)"

# ===== PROPRIEDADES VULKAN DO DRIVER ORIGINAL (via vulkaninfo se disponível) =====
run_cmd "which vulkaninfo 2>/dev/null || echo 'vulkaninfo não instalado'" "vulkaninfo path"
# Tenta rodar vulkaninfo do sistema se existir
$ADB shell "VK_ICD_FILENAMES=/vendor/lib64/hw/vulkan.mt6785.so vulkaninfo --summary 2>/dev/null | head -50" 2>&1 | tee -a "$LOGFILE" || true

# ===== SELINUX E PERMISSÕES =====
run_cmd "getenforce" "SELinux Mode"
run_cmd "ls -Z /dev/mali0 2>/dev/null || echo 'N/A'" "SELinux Context /dev/mali0"
run_cmd "cat /proc/self/attr/current 2>/dev/null || echo 'N/A'" "Current SELinux Context"

# ===== ARQUITETURA E ABI =====
run_cmd "getprop ro.product.cpu.abi" "Primary ABI"
run_cmd "getprop ro.product.cpu.abilist" "ABI List"
run_cmd "uname -m" "Kernel Arch"

# ===== FINALIZAÇÃO =====
log "=== DIAGNÓSTICO CONCLUÍDO ==="
log "Log salvo em: $LOGFILE (no device)"
log "Para puxar para o PC: adb pull '$LOGFILE' ."

# Tenta puxar automaticamente se estiver rodando localmente
if [ -t 1 ]; then
    LOCAL_LOG="logs/devinfo-${TIMESTAMP}.log"
    mkdir -p logs
    log "Puxando log para $LOCAL_LOG..."
    $ADB pull "$LOGFILE" "$LOCAL_LOG" 2>/dev/null && ok "Log salvo localmente em $LOCAL_LOG" || warn "Não foi possível puxar automaticamente (rode manualmente: adb pull $LOGFILE .)"
fi