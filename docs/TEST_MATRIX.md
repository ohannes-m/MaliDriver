# MaliDriver — Matriz de Testes Vulkan 1.2+

**Atualizado:** 2026-12-10  
**Objetivo:** Vulkan 1.2 funcional (mínimo), 1.3+ se comprovado  
**Device:** Mali-G76 MC4 (Bifrost), MT6785, Android 13/API 33

---

## Legenda de Status

| Código | Significado |
|--------|-------------|
| 🟢 **PASS** | Implementado, testado no device, resultado verificado (readback/log) |
| 🟡 **BUILD** | Compila no CI, não testado no device |
| 🔴 **FAIL** | Testado, falhou (documentar erro) |
| ⚫ **BLOCK** | Bloqueado por kernel/HW/ABI (documentar impedimento) |
| ⚪ **TODO** | Não implementado |
| ❓ **UNK** | Dependência incógnita (kernel version, kbase ABI, etc.) |

---

## 1. Enumeração e Propriedades Básicas (Vulkan 1.0 Core)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| E01 | `vkEnumerateInstanceExtensionProperties` | Core | ⚪ TODO | PanVK instance | App enumera extensões | Log stdout | Loader Android |
| E02 | `vkEnumerateInstanceLayerProperties` | Core | ⚪ TODO | PanVK instance | App enumera layers | Log stdout | Loader Android |
| E03 | `vkCreateInstance` | Core | ⚪ TODO | PanVK instance | Cria instância sem crash | `VkInstance` válido | ICD carregado |
| E04 | `vkEnumeratePhysicalDevices` | Core | ⚪ TODO | PanVK kbase adapter | Retorna 1+ GPU | `VkPhysicalDevice` count | `/dev/mali0` acessível |
| E05 | `vkGetPhysicalDeviceProperties` | Core | ⚪ TODO | PanVK kbase adapter | `deviceName="Mali-G76"`, `apiVersion>=1.2` | Log props | kbase GPU ID |
| E06 | `vkGetPhysicalDeviceFeatures` | Core | ⚪ TODO | PanVK kbase adapter | Features Bifrost básicas | Log features | kbase query |
| E07 | `vkGetPhysicalDeviceMemoryProperties` | Core | ⚪ TODO | PanVK kbase adapter | Heaps/types corretos | Log memory props | kbase mem query |
| E08 | `vkGetPhysicalDeviceQueueFamilyProperties` | Core | ⚪ TODO | PanVK kbase adapter | Compute+Graphics queues | Log queue families | kbase queue caps |

---

## 2. Criação de Dispositivo e Filas (Vulkan 1.0 Core)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| D01 | `vkCreateDevice` | Core | ⚪ TODO | PanVK kbase adapter | Device + queues criados | `VkDevice` válido | kbase ctx create |
| D02 | `vkGetDeviceQueue` | Core | ⚪ TODO | PanVK kbase adapter | Queue handles válidos | Queue submit | kbase queue alloc |
| D03 | `vkDeviceWaitIdle` | Core | ⚪ TODO | PanVK kbase adapter | Retorna `VK_SUCCESS` | Sync point | kbase drain |

---

## 3. Memória e Buffers (Vulkan 1.0 Core)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| M01 | `vkAllocateMemory` (DEVICE_LOCAL) | Core | ⚪ TODO | kbase mem alloc | Alloc succeeds | `VkDeviceMemory` | kbase mem alloc ioctl |
| M02 | `vkBindBufferMemory` | Core | ⚪ TODO | PanVK buffer | Bind succeeds | — | kbase BO map |
| M03 | `vkMapMemory` / `vkUnmapMemory` | Core | ⚪ TODO | kbase CPU map | Map/unmap works | Pointer válido | kbase mmap |
| M04 | `vkCmdCopyBuffer` (GPU→GPU) | Core | ⚪ TODO | PanVK copy | Copy + fence | Readback match | kbase job submit |
| M05 | `vkCmdCopyBufferToImage` | Core | ⚪ TODO | PanVK copy | Image layout transition | Readback match | kbase image support |

---

## 4. Imagens e Samplers (Vulkan 1.0 Core)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| I01 | `vkCreateImage` (2D, R8G8B8A8_UNORM) | Core | ⚪ TODO | PanVK image | Create succeeds | `VkImage` | kbase image create |
| I02 | `vkGetImageMemoryRequirements` | Core | ⚪ TODO | PanVK image | Reqs válidos | Alinhamento/tamanho | kbase query |
| I03 | `vkBindImageMemory` | Core | ⚪ TODO | PanVK image | Bind succeeds | — | kbase BO bind |
| I04 | `vkCmdCopyImageToBuffer` (readback) | Core | ⚪ TODO | PanVK copy | CPU compara pixels | Pixel match | kbase readback |
| I05 | `vkCreateSampler` | Core | ⚪ TODO | PanVK sampler | Create succeeds | `VkSampler` | HW sampler caps |

---

## 5. Shaders e Pipelines (Vulkan 1.0 Core)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| S01 | SPIR-V vertex shader (passthrough) | Core | ⚪ TODO | PanVK NIR | Compile + link | Pipeline create | NIR Bifrost backend |
| S02 | SPIR-V fragment shader (solid color) | Core | ⚪ TODO | PanVK NIR | Compile + link | Pipeline create | NIR Bifrost backend |
| S03 | `vkCreateGraphicsPipelines` | Core | ⚪ TODO | PanVK pipeline | Create succeeds | `VkPipeline` | kbase shader upload |
| S04 | `vkCreateComputePipelines` | Core | ⚪ TODO | PanVK pipeline | Create succeeds | `VkPipeline` | kbase CS upload |
| S05 | Pipeline cache create/save/load | Core | ⚪ TODO | PanVK cache | Round-trip works | Cache hit log | FS persistência |

---

## 6. Descritores e Push Constants (Vulkan 1.0 Core)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| DS01 | `vkCreateDescriptorSetLayout` | Core | ⚪ TODO | PanVK desc | Layout created | — | kbase desc tables |
| DS02 | `vkAllocateDescriptorSets` | Core | ⚪ TODO | PanVK desc | Alloc succeeds | Sets válidos | kbase heap |
| DS03 | `vkUpdateDescriptorSets` (UBO/SSBO) | Core | ⚪ TODO | PanVK desc | Update + draw | Shader reads UBO | kbase BO bind |
| DS04 | Push constants (vert+frag) | Core | ⚪ TODO | PanVK push | Draw com push | Shader receives | HW push const |

---

## 7. Render Pass e Framebuffer (Vulkan 1.0 Core)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| RP01 | `vkCreateRenderPass` (offscreen) | Core | ⚪ TODO | PanVK RP | Create succeeds | `VkRenderPass` | Tile memory Bifrost |
| RP02 | `vkCreateFramebuffer` | Core | ⚪ TODO | PanVK FB | Create succeeds | `VkFramebuffer` | Image views bound |
| RP03 | `vkCmdBegin/EndRenderPass` | Core | ⚪ TODO | PanVK draw | Render + readback | Pixel match | kbase tile ops |
| RP04 | Subpasses + input attachments | Core | ⚪ TODO | PanVK subpass | Multi-subpass works | Readback match | Bifrost LDS |

---

## 8. Sincronização (Vulkan 1.0 Core + 1.1/1.2)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| SY01 | `vkCreateFence` / `vkWaitForFences` | Core | ⚪ TODO | kbase fence | Fence signals | Timeout/success | kbase fence ioctl |
| SY02 | `vkCreateSemaphore` | Core | ⚪ TODO | kbase sem | Semaphore works | Submit wait/signal | kbase syncobj |
| SY03 | Binary semaphore wait/signal (submit) | Core | ⚪ TODO | kbase sem | GPU→GPU sync | Ordering correct | kbase job deps |
| SY04 | `vkCmdPipelineBarrier` (buffer/image) | Core | ⚪ TODO | PanVK barrier | Barrier honors | Readback correct | Bifrost cache flush |
| SY05 | Timeline semaphores | VK_KHR_timeline_semaphore | ⚪ TODO | kbase timeline | Monotonic signal/wait | Value check | kbase timeline support |
| SY06 | `VK_KHR_synchronization2` barriers | VK_KHR_synchronization2 | ⚪ TODO | PanVK sync2 | Stage/access masks | Correct ordering | NIR + kbase |

---

## 9. WSI Android (Vulkan 1.1+)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| W01 | `VK_KHR_android_surface` | VK_KHR_android_surface | ⚪ TODO | ICD entrypoint | `vkCreateAndroidSurfaceKHR` | `VkSurfaceKHR` | ANativeWindow |
| W02 | `VK_KHR_swapchain` | VK_KHR_swapchain | ⚪ TODO | PanVK WSI | Create swapchain | `VkSwapchainKHR` | gralloc/minigbm |
| W03 | `vkAcquireNextImageKHR` + `vkQueuePresentKHR` | VK_KHR_swapchain | ⚪ TODO | PanVK WSI | Acquire/present loop | Frame displayed | Native fences |
| W04 | `VK_ANDROID_external_memory_android_hardware_buffer` | VK_ANDROID_external_memory_android_hardware_buffer | ⚪ TODO | PanVK AHB | Import AHB as VkImage | Readback works | gralloc AHB alloc |

---

## 10. Vulkan 1.1 Core (Subconjunto Crítico)

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| V11_01 | `vkEnumerateInstanceVersion` | Core 1.1 | ⚪ TODO | Loader/ICD | Returns 1.1+ | Version log | Loader |
| V11_02 | `vkGetPhysicalDeviceFeatures2` | Core 1.1 | ⚪ TODO | PanVK features2 | Extended features | Struct chain | kbase query |
| V11_03 | `vkGetPhysicalDeviceProperties2` | Core 1.1 | ⚪ TODO | PanVK props2 | Extended props | Struct chain | kbase query |
| V11_04 | `vkGetPhysicalDeviceMemoryProperties2` | Core 1.1 | ⚪ TODO | PanVK memprops2 | Extended heaps | Struct chain | kbase query |
| V11_05 | Protected memory (opcional) | Core 1.1 | ❓ UNK | — | — | — | TEE/kbase |
| V11_06 | Subgroup operations (shader) | Core 1.1 | ⚪ TODO | NIR Bifrost | Shader subgroup ops | Compute test | Bifrost ISA |

---

## 11. Vulkan 1.2 Core (Subconjunto Mínimo para "Funcional")

| ID | Requisito | Extensão | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|----------|--------|---------------|-------|-----------|----------------|
| V12_01 | `vkGetPhysicalDeviceVulkan12Features` | Core 1.2 | ⚪ TODO | PanVK 1.2 feat | samplerMirrorClamp, etc. | Feature struct | kbase query |
| V12_02 | `vkGetPhysicalDeviceVulkan12Properties` | Core 1.2 | ⚪ TODO | PanVK 1.2 props | driverID, conformance | Props struct | kbase query |
| V12_03 | Timeline semaphores (core 1.2) | Core 1.2 | ⚪ TODO | Ver SY05 | — | — | kbase timeline |
| V12_04 | Buffer device address | VK_KHR_buffer_device_address | ⚪ TODO | PanVK BDA | Shader ptr access | Compute test | kbase BO VA |
| V12_05 | Vulkan memory model | Core 1.2 | ⚪ TODO | NIR + barriers | Acquire/release | Litmus tests | Bifrost memory |
| V12_06 | `vkCmdDrawIndirectCount` | Core 1.2 | ⚪ TODO | PanVK indirect | Indirect draw count | Draw count log | kbase indirect |
| V12_07 | Sampler Y'CbCr conversion | VK_KHR_sampler_ycbcr_conversion | ⚪ TODO | PanVK YCbCr | Planar formats | Image compare | kbase format |
| V12_08 | Uniform buffer standard layout | Core 1.2 | ⚪ TODO | NIR | std140/std430 | UBO match | NIR layout |

---
## 15. Dependências kbase (Adaptação JM PanVK)

| ID | Requisito | Status | Implementação | Teste | Evidência | Dep. HW/Kernel |
|----|-----------|--------|---------------|-------|-----------|----------------|
| KB01 | `kbase_ioctl_version_check_jm` handshake | ⚪ TODO | kbase adapter init | Retorna versão kbase | Log version | /dev/mali0 open |
| KB02 | `kbase_ioctl_set_flags` context create | ⚪ TODO | kbase ctx flags | Context created | Flags log | kbase ctx ABI |
| KB03 | `kbase_ioctl_job_submit` átomos JM | ⚪ TODO | kbase submit wrapper | Submit succeeds | Atom count | JM atom layout |
| KB04 | `kbase_ioctl_get_gpuprops` query GPU | ⚪ TODO | kbase gpu props | GPU ID 0x72110000 | Props log | sysfs /dev/mali0 |
| KB05 | `kbase_ioctl_mem_alloc` device memory | ⚪ TODO | kbase alloc | Alloc succeeds | VA/base/size | mem_pool sysfs |
| KB06 | `kbase_ioctl_mem_free` release memory | ⚪ TODO | kbase free | Free succeeds | — | kbase refcount |
| KB07 | `kbase_ioctl_mem_sync` cache maint | ⚪ TODO | kbase sync | CPU↔GPU coherent | Readback match | CACHED_CPU flag |
| KB07 | `kbase_ioctl_mem_commit` grow-on-gpf | ⚪ TODO | GROW_ON_GPF | Heap grows on fault | Page fault log | Bifrost tiler heap |
| KB08 | `kbase_ioctl_mem_jit_init` skip Bifrost | ⚪ TODO | No-op JIT init | Não chamar | — | ENOMEM conhecido |
| KB09 | `kbase_ioctl_mem_import` AHB import | ⚪ TODO | AHB → kbase BO | Import succeeds | VA bound | gralloc AHB |
| KB10 | `kbase_ioctl_get_cpu_gpu_timeinfo` | ⚪ TODO | Time correlation | Timestamp valid | Monotonic check | kbase timeinfo |
| KB11 | Evento JM DONE (poll/fence) | ⚪ TODO | kbase fence wait | Fence signals | Timeout/success | sync_file/kbase |
| KB12 | Variant GPU 0x2 → zero workaround | ⚪ TODO | GPU ID masking | deviceName=Mali-G76 | Props struct | G76 variant 2 |
| KB13 | Atom stride runtime probe (48/56/64/72) | ⚪ TODO | Stride detection | Submit works | Stride log | MediaTek frame_nr |
| KB14 | PAN_I_WANT_A_BROKEN_VULKAN_DRIVER | ⚪ TODO | Driver gate bypass | Warn + continue | Log warning | arch=7 Bifrost |

---

## 12. Extensões Importantes para Android/Gaming

| ID | Extensão | Prioridade | Status | Notas |
|----|----------|------------|--------|-------|
| EXT01 | `VK_KHR_dynamic_rendering` | Alta | ⚪ TODO | Substitui render pass legacy |
| EXT02 | `VK_KHR_shader_terminate_invocation` | Média | ⚪ TODO | Shader kill |
| EXT03 | `VK_KHR_zero_initialize_workgroup_memory` | Média | ⚪ TODO | Compute init |
| EXT04 | `VK_EXT_host_query_reset` | Baixa | ⚪ TODO | Query reset CPU |
| EXT05 | `VK_KHR_performance_query` | Baixa | ⚪ TODO | Métricas HW |
| EXT06 | `VK_ANDROID_native_buffer` | Alta | ⚪ TODO | Legacy AHB (pre-1.1) |
| EXT07 | `VK_GOOGLE_display_timing` | Média | ⚪ TODO | Frame timing |
| EXT08 | `VK_KHR_fragment_shading_rate` | Baixa | ❓ UNK | Bifrost support? |

---

## 13. Testes de Conformidade (CTS/dEQP)

| Suite | Status | Cobertura Alvo | Notas |
|-------|--------|----------------|-------|
| dEQP-VK.api.* | ⚪ TODO | 100% core | Básico |
| dEQP-VK.memory.* | ⚪ TODO | 100% core | Alloc/bind/map |
| dEQP-VK.pipeline.* | ⚪ TODO | 100% core | Graphics+compute |
| dEQP-VK.synchronization.* | ⚪ TODO | 100% core | Fence/sem/barrier |
| dEQP-VK.wsi.* | ⚪ TODO | Android surface/swap | Requer device |
| dEQP-VK.renderpass.* | ⚪ TODO | Offscreen + subpass | Tile memory |
| dEQP-VK.descriptor.* | ⚪ TODO | UBO/SSBO/push | Binding model |
| dEQP-VK.image.* | ⚪ TODO | Copy/readback/format | YCbCr opcional |
| dEQP-VK.shader.* | ⚪ TODO | SPIR-V + NIR | Subgroup ops |

---

## 14. Testes de Stress e Regressão

| Teste | Status | Critério de Passo |
|-------|--------|-------------------|
| 1000 frames submit vazio | ⚪ TODO | Sem leak, sem crash |
| 1000 frames triangle offscreen | ⚪ TODO | Pixel stable, sem leak |
| Compute shader 10k dispatches | ⚪ TODO | Resultado correto, sem hang |
| Rotate/resize surface 100x | ⚪ TODO | Sem leak, reconfigure OK |
| Background/foreground 50x | ⚪ TODO | Device loss/recreate OK |
| Thermal throttle (30 min) | ⚪ TODO | Sem crash, freq drop OK |

---

## Resumo de Progresso

| Categoria | Total | 🟢 PASS | 🟡 BUILD | 🔴 FAIL | ⚫ BLOCK | ⚪ TODO | ❓ UNK |
|-----------|-------|---------|----------|---------|----------|---------|--------|
| Enum/Props | 8 | 0 | 0 | 0 | 0 | 8 | 0 |
| Device/Queue | 3 | 0 | 0 | 0 | 0 | 3 | 0 |
| Memory/Buffer | 5 | 0 | 0 | 0 | 0 | 5 | 0 |
| Image/Sampler | 5 | 0 | 0 | 0 | 0 | 5 | 0 |
| Shader/Pipeline | 5 | 0 | 0 | 0 | 0 | 5 | 0 |
| Descriptors | 4 | 0 | 0 | 0 | 0 | 4 | 0 |
| RenderPass/FB | 4 | 0 | 0 | 0 | 0 | 4 | 0 |
| Sync | 6 | 0 | 0 | 0 | 0 | 6 | 0 |
| WSI Android | 4 | 0 | 0 | 0 | 0 | 4 | 0 |
| Vulkan 1.1 | 6 | 0 | 0 | 0 | 0 | 5 | 1 |
| Vulkan 1.2 | 8 | 0 | 0 | 0 | 0 | 8 | 0 |
| Extensões | 8 | 0 | 0 | 0 | 0 | 7 | 1 |
| CTS/dEQP | 9 | 0 | 0 | 0 | 0 | 9 | 0 |
| Stress/Regress | 6 | 0 | 0 | 0 | 0 | 6 | 0 |
| kbase Deps | 14 | 0 | 0 | 0 | 0 | 14 | 0 |
| **TOTAL** | **105** | **0** | **0** | **0** | **0** | **103** | **2** |

> **Nota:** "Funcional" = 🟢 PASS em todos itens Core 1.0 + 1.1 + 1.2 mínimo + WSI Android + readback verificado. Não confundir com `apiVersion` reportado.