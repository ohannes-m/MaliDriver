#!/bin/bash
# adb_pull_logs.sh — Coleta logs do device para análise local
# Uso: bash scripts/adb_pull_logs.sh [diretorio_destino]

set -euo pipefail

ADB="${ADB:-adb}"
DEST_DIR="${1:-logs/device-$(date +%Y%m%d-%H%M%S)}"
REMOTE_TEST_DIR="/data/local/tmp/malidriver-test"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

log() { echo -e "${BLUE}[INFO]${NC} $*"; }
warn() { echo -e "${YELLOW}[WARN]${NC} $*"; }
err() { echo -e "${RED}[ERR ]${NC} $*"; }
ok() { echo -e "${GREEN}[OK  ]${NC} $*"; }

if ! $ADB devices | grep -q "device$"; then
    err "Nenhum device ADB conectado"
    exit 1
fi

mkdir -p "$DEST_DIR"
ok "Diretório de destino: $DEST_DIR"

# Logcat Vulkan tags
log "Coletando logcat (tags Vulkan)..."
$ADB logcat -d -v brief -s "Vulkan*" "vulkan*" "loader*" "Layer*" "Mali*" "kbase*" "panvk*" "panfrost*" 2>/dev/null > "${DEST_DIR}/logcat-vulkan.log" || warn "logcat falhou"
ok "logcat-vulkan.log salvo ($(wc -l < "${DEST_DIR}/logcat-vulkan.log") linhas)"

# Logcat geral (últimas 2000 linhas)
log "Coletando logcat geral (últimas 2000 linhas)..."
$ADB logcat -d -v brief -t 2000 2>/dev/null > "${DEST_DIR}/logcat-general.log" || warn "logcat geral falhou"
ok "logcat-general.log salvo ($(wc -l < "${DEST_DIR}/logcat-general.log") linhas)"

# Logs do app de teste
log "Coletando logs do app de teste..."
$ADB shell "ls -la '$REMOTE_TEST_DIR' 2>/dev/null" > "${DEST_DIR}/remote-test-dir-ls.log" 2>&1 || true
$ADB pull "$REMOTE_TEST_DIR" "${DEST_DIR}/malidriver-test/" 2>/dev/null && ok "Diretório de teste puxado" || warn "Diretório de teste não existe ou vazio"

# Dmesg (requer root, tenta mesmo assim)
log "Tentando dmesg (requer root)..."
$ADB shell "dmesg 2>/dev/null | tail -500" > "${DEST_DIR}/dmesg.log" 2>&1 || warn "dmesg falhou (precisa root)"
[ -s "${DEST_DIR}/dmesg.log" ] && ok "dmesg.log salvo ($(wc -l < "${DEST_DIR}/dmesg.log") linhas)" || rm -f "${DEST_DIR}/dmesg.log"

# Propriedades do sistema
log "Coletando propriedades do sistema..."
$ADB shell getprop > "${DEST_DIR}/getprop.log" 2>&1
ok "getprop.log salvo"

# Informações de memória
log "Coletando info de memória..."
$ADB shell "cat /proc/meminfo" > "${DEST_DIR}/meminfo.log" 2>&1
$ADB shell "cat /proc/buddyinfo" > "${DEST_DIR}/buddyinfo.log" 2>&1
ok "meminfo, buddyinfo salvos"

# GPU kbase stats
log "Coletando stats kbase..."
$ADB shell "cat /sys/class/misc/mali0/device/gpu_utilization 2>/dev/null || echo 'N/A'" > "${DEST_DIR}/gpu-util.log" 2>&1
$ADB shell "cat /sys/class/misc/mali0/device/gpu_freq_cur 2>/dev/null || echo 'N/A'" > "${DEST_DIR}/gpu-freq.log" 2>&1
$ADB shell "cat /sys/class/misc/mali0/device/gpu_freq_max 2>/dev/null || echo 'N/A'" >> "${DEST_DIR}/gpu-freq.log" 2>&1
for pool in $($ADB shell "ls /sys/class/misc/mali0/device/mem_pool* 2>/dev/null | xargs -n1 basename"); do
    $ADB shell "cat /sys/class/misc/mali0/device/${pool}/size 2>/dev/null" > "${DEST_DIR}/${pool}-size.log" 2>&1
    $ADB shell "cat /sys/class/misc/mali0/device/${pool}/used 2>/dev/null" > "${DEST_DIR}/${pool}-used.log" 2>&1
done
ok "GPU stats salvos"

# Resumo
log "=== COLETA CONCLUÍDA ==="
log "Arquivos em: $DEST_DIR"
ls -la "$DEST_DIR"