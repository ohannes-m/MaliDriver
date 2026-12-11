# MaliDriver — Status do Projeto

**Atualizado:** 2026-12-10  
**Dispositivo alvo:** Redmi Note 10S (Mali-G76 MC4, Bifrost, Helio G95/MT6785)  
**Android:** 13 / API 33 (MIUI Global 14.0.11 TKLMIXM)  
**Arquitetura:** arm64 (aarch64)

---

## Marco 1: Base verificável e infraestrutura

| Item | Status | Evidência / Notas |
|------|--------|-------------------|
| Repositório Git inicializado | ✅ Concluído | `git init` executado |
| GitHub CLI autenticado | ✅ Concluído | `gh auth status` OK (conta ohannes-m) |
| Diretórios do projeto criados | ✅ Concluído | `docs/`, `scripts/`, `.github/workflows/` |
| CLAUDE.md lido e compreendido | ✅ Concluído | Regras permanentes aplicadas |
| Skills carregadas e inspecionadas | ✅ Concluído | mali-start, mali-kbase, mali-vulkan, mali-android, mali-ci, mali-performance |
| Documentação base criada | ✅ Concluído | STATUS.md, DECISIONS.md, TEST_MATRIX.md, README.md |

---

## Marco 2: Auditoria de kernel e kbase (mali-kbase)

| Item | Status | Evidência / Notas |
|------|--------|-------------------|
| Versão do kernel no dispositivo | ⬜ Pendente | Requer ADB: `uname -r`, `cat /proc/version` |
| GPU identificada via sysfs | ⬜ Pendente | `/sys/class/misc/mali0/device/of_node/compatible` |
| ABI kbase detectada | 🟡 Em andamento | IOCTLs JM confirmados via pesquisa (DEC-009) |
| Compatibilidade Panfrost vs kbase | ✅ Concluído | PanVK upstream DRM ≠ Android kbase; adaptação necessária |
| Interfaces acessíveis em app sem root | ⬜ Pendente | Testar open/ioctl em `/dev/mali0` |
| IOCTLs kbase JM documentados | ✅ Concluído | 15 IOCTLs verificados em 3 implementações (DEC-009) |
| Estrutura átomo JM (48/56/64/72 bytes) | ✅ Concluído | Stride variants documentados; 48 bytes baseline |
| Problemas Bifrost v7 identificados | ✅ Concluído | Variant non-zero, JIT_INIT ENOMEM, driver gate, atom stride |

---

## Marco 3: Base PanVK selecionada e adaptada (mali-vulkan)

| Item | Status | Evidência / Notas |
|------|--------|-------------------|
| Revisão Mesa/PanVK escolhida | ✅ Concluído | Mesa 24.2.8 (tag `mesa-24.2.8`) selecionada como base estável (DEC-002) |
| Licença verificada (MIT) | ⬜ Pendente | Mesa = MIT, compatível |
| Backend DRM vs kbase | ⬜ Pendente | PanVK upstream usa DRM; Android usa kbase — adaptar |
| Submissão de jobs kbase | ⬜ Pendente | Implementar `kbase_ioctl_job_submit` wrapper |
| Sincronização kbase (fences) | ⬜ Pendente | `kbase_ioctl_fence_*` / sync_file |
| Memória: import/export AHardwareBuffer | ⬜ Pendente | Requer `VK_ANDROID_external_memory_android_hardware_buffer` |

---

## Marco 4: Integração Android (mali-android)

| Item | Status | Evidência / Notas |
|------|--------|-------------------|
| ICD Vulkan (libvulkan_mali.so) | ⬜ Pendente | Manifest `vk_icd.json` para loader Android |
| Namespace do linker (ld.config.txt) | ⬜ Pendente | Isolar driver próprio do sistema |
| Aplicativo de teste mínimo | ⬜ Pendente | Enumera GPU, cria device, submit vazio, readback |
| WSI / Swapchain / AHB | ⬜ Pendente | `VK_KHR_android_surface`, `VK_ANDROID_external_memory_android_hardware_buffer` |
| Fallback para driver original | ⬜ Pendente | Não substituir `/vendor/lib64/hw/vulkan.mt6785.so` |

---

## Marco 5: CI remoto reproduzível (mali-ci)

| Item | Status | Evidência / Notas |
|------|--------|-------------------|
| Repositório privado no GitHub | ⬜ Pendente | Criar/confirmar `ohannes-m/MaliDriver` (ou similar) |
| Franquia Actions verificada | ⬜ Pendente | `gh api /user/settings/billing/actions` |
| Workflow manual `build.yml` | ⬜ Pendente | `workflow_dispatch`, timeout, concorrência |
| Build NDK arm64 no runner Linux | ⬜ Pendente | Clonar Mesa shallow, compilar PanVK + adaptador kbase |
| Publicar artefatos (SHA-256, logs) | ⬜ Pendente | Retenção 3 dias, sem segredos |

---

## Marco 6: Testes físicos e validação (mali-performance)

| Item | Status | Evidência / Notas |
|------|--------|-------------------|
| ADB Wi-Fi configurado | ⬜ Pendente | `adb connect IP:5555` |
| App de teste instalado no device | ⬜ Pendente | `adb install test.apk` |
| Enumeração VkPhysicalDevice | ⬜ Pendente | Deve reportar Mali-G76, Vulkan 1.2+ |
| Criação VkDevice + queue submit | ⬜ Pendente | Submissão real, não stub |
| Readback de buffer/imagem | ⬜ Pendente | Comparar com CPU reference |
| Métricas de desempenho | ⬜ Pendente | Frametime, memoria, temperatura |

---

## Legenda

- ✅ Concluído — implementado e verificado
- 🟡 Em andamento — implementação iniciada
- ⬜ Pendente — não iniciado
- 🔴 Bloqueado — impedimento documentado
- ❓ Incógnita — requer investigação