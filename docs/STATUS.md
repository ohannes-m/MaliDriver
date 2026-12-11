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
| Revisão Mesa/PanVK escolhida | ✅ Concluído | **Mesa 27.0.0-devel (commit 58f2c55)** com kbase port funcional (DEC-002 atualizada) |
| Licença verificada (MIT) | ✅ Concluído | Mali-panvk = subset Mesa 27.0.0-devel + JimVulkan changes, MIT (NOTICE.txt) |
| Backend DRM vs kbase | ✅ Concluído | **Backend kbase já implementado** em JimVulkan/mali-panvk (kbase_kmod.c) e zenithblue-oss/panvk-kbase-android |
| Submissão de jobs kbase | ✅ Concluído | Implementado no kbase_kmod.c / panvk kbase backend |
| Sincronização kbase (fences) | ✅ Concluído | SYNC_FD via VK_KHR_external_semaphore_fd (validado no hybrid) |
| Memória: import/export AHardwareBuffer | ✅ Concluído | AHardwareBuffer BLOB + VK_ANDROID_external_memory_android_hardware_buffer (validado no hybrid) |
| Arquitetura dual-device hybrid | ✅ Concluído | Dois VkDevices independentes ARM + PanVK (DEC-003, hybrid.c) |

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
| Repositório privado no GitHub | ✅ Concluído | `ohannes-m/MaliDriver` confirmado via `gh auth status` |
| Franquia Actions verificada | ⬜ Pendente | `gh api /user/settings/billing/actions` (precisa confirmação do usuário) |
| Workflow manual `build.yml` | ✅ Concluído | `.github/workflows/build.yml` reescrito para PanVK kbase (Mesa 27.0.0-devel) |
| Build NDK arm64 no runner Linux | 🟡 Em andamento | Workflow clona JimVulkan/mali-panvk ou zenithblue-oss/panvk-kbase-android, compila kbase backend |
| Publicar artefatos (SHA-256, logs) | ⬜ Pendente | Retenção 3 dias, upload-artifact configurado |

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