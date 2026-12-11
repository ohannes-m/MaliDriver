#!/bin/bash
# adb_test_icd.sh — Testa carregamento do ICD Vulkan custom no device
# Uso: bash scripts/adb_test_icd.sh [caminho_da_lib_no_pc]
# Requer: ADB Wi-Fi conectado, libvulkan_mali_custom.so + vk_icd.json gerados pelo CI

set -euo pipefail

ADB="${ADB:-adb}"
LOCAL_LIB="${1:-build-output/arm64/libvulkan_mali_custom.so}"
LOCAL_ICD_JSON="${2:-build-output/arm64/vk_icd.json}"
REMOTE_DIR="/data/local/tmp/malidriver-test"
REMOTE_LIB="${REMOTE_DIR}/libvulkan_mali_custom.so"
REMOTE_ICD="${REMOTE_DIR}/vk_icd.json"
TEST_APP_PKG="com.malidriver.test"
TEST_APP_APK="${3:-build-output/test-app.apk}"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

log() { echo -e "${BLUE}[INFO]${NC} $*"; }
warn() { echo -e "${YELLOW}[WARN]${NC} $*"; }
err() { echo -e "${RED}[ERR ]${NC} $*"; }
ok() { echo -e "${GREEN}[OK  ]${NC} $*"; }

# Verifica arquivos locais
if [ ! -f "$LOCAL_LIB" ]; then
    err "Lib não encontrada: $LOCAL_LIB"
    err "Rode o CI primeiro: gh workflow run build.yml"
    exit 1
fi
if [ ! -f "$LOCAL_ICD_JSON" ]; then
    err "ICD JSON não encontrado: $LOCAL_ICD_JSON"
    exit 1
fi
ok "Arquivos locais encontrados"

# Verifica device
if ! $ADB devices | grep -q "device$"; then
    err "Nenhum device ADB conectado"
    exit 1
fi
ok "Device conectado"

# Cria diretório remoto
$ADB shell "mkdir -p '$REMOTE_DIR'"

# Push da lib e ICD
log "Enviando lib e ICD para device..."
$ADB push "$LOCAL_LIB" "$REMOTE_LIB" >/dev/null && ok "Lib enviada" || { err "Falha no push da lib"; exit 1; }
$ADB push "$LOCAL_ICD_JSON" "$REMOTE_ICD" >/dev/null && ok "ICD JSON enviado" || { err "Falha no push do ICD"; exit 1; }

# Verifica se ICD JSON aponta para o caminho correto
log "Verificando ICD JSON..."
$ADB shell "cat '$REMOTE_ICD'"

# Instala app de teste se fornecido
if [ -f "$TEST_APP_APK" ]; then
    log "Instalando app de teste..."
    $ADB install -r "$TEST_APP_APK" >/dev/null && ok "App instalado" || warn "Falha ao instalar app (pode já estar instalado)"
else
    warn "APK de teste não encontrado: $TEST_APP_APK — pulando instalação"
fi

# Testa enumeração via app de teste (assume activity com intent filter ou comando direto)
log "Testando enumeração Vulkan com ICD custom..."
$ADB shell "VK_ICD_FILENAMES='$REMOTE_ICD' VK_LOADER_DEBUG=all '$TEST_APP_PKG'/com.malidriver.test.VulkanEnumTest 2>&1" || {
    warn "Comando direto falhou — tentando via am start..."
    $ADB shell "am start -n '$TEST_APP_PKG/.VulkanEnumActivity' --es VK_ICD_FILENAMES '$REMOTE_ICD' --es VK_LOADER_DEBUG all 2>&1"
}

# Tenta rodar vulkaninfo se disponível no device (pode não ter)
log "Tentando vulkaninfo com ICD custom..."
$ADB shell "VK_ICD_FILENAMES='$REMOTE_ICD' vulkaninfo --summary 2>&1 | head -30" || warn "vulkaninfo não disponível no device"

log "Teste ICD concluído. Verifique logs do app (logcat -s VulkanEnumTest) ou output acima."