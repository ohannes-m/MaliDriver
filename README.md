# MaliDriver — Driver Vulkan para Redmi Note 10S (Mali-G76 MC4)

## Visão Geral

Este projeto implementa um driver Vulkan funcional para **Redmi Note 10S** (SoC MediaTek Helio G95 / MT6785, GPU ARM Mali-G76 MC4 Bifrost) rodando **Android 13 / API 33 (MIUI Global 14.0.11 TKLMIXM)**.

**Meta mínima:** Vulkan 1.2 funcional com conformidade real (não apenas versão reportada).  
**Meta estendida:** Vulkan 1.3+ onde implementado e comprovado.

---

## Estrutura do Projeto

```
MaliDriver/
├── docs/
│   ├── STATUS.md          # Status de marcos e tarefas
│   ├── DECISIONS.md       # Registro de decisões técnicas
│   └── TEST_MATRIX.md     # Matriz de testes Vulkan por requisito
├── scripts/
│   ├── adb_devinfo.sh     # Diagnóstico de kernel, GPU, kbase
│   ├── adb_test_icd.sh    # Teste de carregamento ICD custom
│   └── adb_pull_logs.sh   # Coleta logs do device
├── src/
│   ├── kbase/             # Adaptação kbase (wrapper ioctls)
│   ├── panvk/             # PanVK Mesa (submódulo/shallow clone no CI)
│   └── icd/               # ICD Vulkan + manifest vk_icd.json
├── .github/workflows/
│   └── build.yml          # CI GitHub Actions (manual, runner Linux)
├── CLAUDE.md              # Regras permanentes do projeto
└── INICIAR.txt            # Prompt inicial
```

---

## Pré-requisitos

### No Windows (esta máquina)
- Git 2.x (`git --version`)
- GitHub CLI (`gh --version`, `gh auth status` autenticado)
- **Não** instale NDK, Mesa, LLVM, CMake, Ninja localmente — builds pesados só no CI

### No Device (Redmi Note 10S)
- Android 13 / API 33
- **ADB Wi-Fi habilitado**: Configurações → Opções do Desenvolvedor → Depuração USB → Depuração sem fio
- `adb connect <IP_DO_CELULAR>:5555` funcionando
- **Sem root** — não desbloqueie bootloader, não altere partições, não modifique SELinux

---

## Como Executar

### 1. Inicializar repositório local (já feito)
```bash
cd C:\Users\migue\Downloads\MaliDriver
git init
git add .
git commit -m "Initial commit: docs, scripts, project structure"
```

### 2. Criar/conectar repositório privado no GitHub
```bash
# Se já existe ohannes-m/MaliDriver:
gh repo clone ohannes-m/MaliDriver . --ssh  # ou --https

# Se não existe (precisa autorização):
gh repo create MaliDriver --private --source=. --push
```

### 3. Verificar franquia GitHub Actions (antes de buildar)
```bash
gh api /user/settings/billing/actions
# Verificar: included_minutes, remaining_minutes, spending_limit
```

### 4. Disparar build no CI (manual)
```bash
gh workflow run build.yml -f mesa_tag=mesa-24.2.0
# Acompanhar:
gh run watch
# Baixar artefatos:
gh run download --name libvulkan_mali_custom-arm64
```

### 5. Testar no device (comandos ADB)
```bash
# Diagnóstico de kernel/GPU/kbase
bash scripts/adb_devinfo.sh

# Instalar app de teste (após build CI gerar APK)
adb install -r build-output/test-app.apk

# Testar ICD custom
bash scripts/adb_test_icd.sh

# Coletar logs
bash scripts/adb_pull_logs.sh
```

---

## Scripts de Diagnóstico ADB (somente leitura)

### `scripts/adb_devinfo.sh`
Coleta informações críticas do device sem modificá-lo:
- Kernel version (`uname -r`, `/proc/version`)
- GPU compatível (`/sys/class/misc/mali0/device/of_node/compatible`)
- Dispositivo kbase (`ls -la /dev/mali*`)
- ABI kbase (tenta `ioctl` básicos via app de teste)
- Memória GPU (`/sys/class/misc/mali0/device/mem_pool*`)
- Propriedades Vulkan do driver original (`dumpsys graphics`)

### `scripts/adb_test_icd.sh`
Testa carregamento do ICD custom via `VK_ICD_FILENAMES`:
- Push `libvulkan_mali_custom.so` + `vk_icd.json` para `/data/local/tmp/`
- Roda app de teste com `VK_ICD_FILENAMES=/data/local/tmp/vk_icd.json`
- Captura `vkEnumeratePhysicalDevices` e propriedades

### `scripts/adb_pull_logs.sh`
Puxa logs relevantes:
- `logcat -d -v brief *:V` (Vulkan tags)
- `dmesg` (kernel messages, requer root — pula se não tiver)
- App logs de `/data/local/tmp/malidriver-test/`

---

## Fluxo de Desenvolvimento

1. **Planejar** → Atualizar `docs/STATUS.md`, `docs/DECISIONS.md`
2. **Implementar** → Editar `src/` (kbase adapter, ICD, app teste)
3. **Buildar** → `gh workflow run build.yml` (runner Linux)
4. **Testar** → Rodar scripts ADB no device físico
5. **Registrar** → Atualizar `docs/TEST_MATRIX.md` com 🟢/🟡/🔴/⚫
6. **Commit** → `git add -A && git commit -m "msg" && git push`

---

## Limites e Segurança

| Item | Regra |
|------|-------|
| Build local | **Proibido** — clone Mesa, LLVM, NDK só no CI |
| Repositório | **Único** — `ohannes-m/MaliDriver` (privado) |
| Credenciais | **Nunca** commit, log, export — `gh auth status` só confirma |
| Device | **Sem root** — só APIs documentadas, app próprio |
| Driver original | **Preservado** — ICD custom isolado via namespace/linker |
| CI custo | **Controlado** — `timeout-minutes: 60`, concorrência 1, retenção 3 dias |
| Franquia | **Verificada antes** de cada build pesado |

---

## Referências

- [Mesa Panfrost/PanVK](https://docs.mesa3d.org/drivers/panfrost.html)
- [Android Vulkan Implementation](https://source.android.com/docs/core/graphics/implement-vulkan)
- [Vulkan CTS/dEQP](https://github.com/KhronosGroup/Vulkan-CTS)
- [GitHub Actions Billing](https://docs.github.com/en/billing/concepts/product-billing/github-actions)
- [Khronos Vulkan Spec](https://registry.khronos.org/vulkan/specs/1.3-extensions/html/vkspec.html)

---

## Próximos Passos (Marco 1 → 2)

1. ✅ Repositório, docs, scripts base
2. ⬜ Rodar `scripts/adb_devinfo.sh` no device → preencher STATUS.md Marco 2
3. ⬜ Auditar kbase ABI com app de teste mínimo
4. ⬜ Escolher revisão Mesa/PanVK exata (tag commit) e criar `.github/workflows/build.yml`
5. ⬜ Implementar wrapper kbase (`src/kbase/kbase_adapter.c/.h`)
6. ⬜ Build CI → gerar `libvulkan_mali_custom.so`
7. ⬜ Testar ICD no device → primeiro 🟢 na TEST_MATRIX.md (E04: enumeração GPU)