# MaliDriver — Registro de Decisões

**Atualizado:** 2026-12-10

---

## DEC-001: Inicialização do repositório local
**Data:** 2026-12-10  
**Decisão:** Inicializar `git` na pasta `C:\Users\migue\Downloads\MaliDriver` e usar repositório privado existente no GitHub (`ohannes-m/MaliDriver`) ou criar novo se autorizado.  
**Justificativa:** CLAUDE.md proíbe repositórios duplicados; `gh auth status` confirma acesso autenticado.  
**Ação:** `git init`, primeiro commit com docs iniciais.

---

## DEC-002: Escolha da base PanVK
**Data:** 2026-12-10  
**Decisão:** Usar **Mesa 24.2.8** (tag `mesa-24.2.8`) como base estável para PanVK Bifrost.  
**Justificativa:**
- Mesa 24.2.8 é a última tag estável da série 24.x com suporte Bifrost maduro (PanVK r10+)
- Tag específica evita breaking changes da branch `main` e fornece revisão reproduzível
- Licença MIT compatível com nosso wrapper kbase
- PanVK upstream usa DRM/Panfrost; precisamos adaptar para kbase Android
- Versão testada e usada por zenithblue-oss/panvk-kbase-android (panvk-kbase-v26.3.1 baseado em Mesa 26.3-devel, mas a base Bifrost é a mesma)
- Evitar main branch que pode ter changing API/ABI entre commits

**Alternativas consideradas:**
- Mesa main (muito volátil, changing between commits)
- panvk-r10 tag antiga (pode faltar fixes de segurança e performance recentes)
- Mesa 23.x (suporte Bifrost menos completo, missing features for G76)

---

## DEC-003: Estratégia de adaptação kbase vs DRM
**Data:** 2026-12-10  
**Decisão:** Implementar **camada de adaptação kbase** (`src/kbase/`) que traduz chamadas PanVK DRM para `kbase_ioctl_*` nativo Android, em vez de tentar fazer Panfrost DRM funcionar no Android.  
**Justificativa:**
- Kernel Android (MT6785) usa kbase proprietário, não DRM/Panfrost upstream
- `/dev/mali0` expõe ioctls kbase, não DRM
- Tentar carregar `panfrost.ko` no Android violaria isolamento e SELinux
- Camada fina de tradução mantém PanVK core intacto

**Riscos:**
- ABI kbase não documentada publicamente — requer engenharia reversa cuidadosa
- Versão kbase pode variar entre builds MIUI
- Sincronização (fences, sync_file) semântica diferente do DRM

---

## DEC-004: ICD Vulkan independente (não substitui driver do sistema)
**Data:** 2026-12-10  
**Decisão:** Construir `libvulkan_mali_custom.so` + `vk_icd.json` carregado via `VK_ICD_FILENAMES` ou namespace linker do app de teste, **sem tocar** em `/vendor/lib64/hw/vulkan.mt6785.so`.  
**Justificativa:**
- CLAUDE.md: "Preserve driver original", "Comece por driver Vulkan independente para aplicativo próprio"
- Dispositivo sem root — não podemos escrever em `/vendor`
- Loader Android respeita `VK_ICD_FILENAMES` em namespace isolado
- Permite fallback imediato para driver original

---

## DEC-005: Build apenas em GitHub Actions (runner Linux hospedado)
**Data:** 2026-12-10  
**Decisão:** Zero build pesado no Windows local. Todo clone Mesa, compilação NDK, linkagem feita em runner `ubuntu-latest` via workflow manual `workflow_dispatch`.  
**Justificativa:**
- Windows local: ~10 GB livre, sem LLVM/Clang/Mesa toolchain
- GitHub Actions: 2000 min/mês grátis em repo privado (verificar franquia antes)
- Runner Linux tem NDK, CMake, Ninja, Python pré-instalados
- Artefatos (`.so`, logs, SHA-256) baixados via `gh run download`

**Controle de custo:**
- `timeout-minutes: 60` por job
- `concurrency: group: malidriver-build` cancela runs anteriores
- Retenção artefatos: 3 dias
- Sem matriz ampla — só `arm64` + `api33`

---

## DEC-006: Testes físicos só via comandos ADB fornecidos ao usuário
**Data:** 2026-12-10  
**Decisão:** Não executar ADB remotamente. Entregar scripts/comandos prontos (`scripts/adb_*.sh`) para o usuário rodar no device conectado via Wi-Fi.  
**Justificativa:**
- Dispositivo físico não acessível deste ambiente
- CLAUDE.md: "Não invente resultados nem afirme execução física remota"
- ADB Wi-Fi: `adb connect <IP>:5555` (usuário habilita em Opções do Desenvolvedor)
- App de teste próprio assinado com debug key — não modifica APKs terceiros

---

## DEC-007: Matriz de testes rastreada em TEST_MATRIX.md
**Data:** 2026-12-10  
**Decisão:** Cada requisito Vulkan 1.2 obrigatório tem linha na matriz: implementação, teste, resultado, evidência, dependência HW/kernel.  
**Justificativa:**
- CLAUDE.md: "Registre separadamente compilado, executado, aprovado, falhou, bloqueado e não testado"
- Vulkan 1.2 ≠ apenas `apiVersion = 1.2` — conformidade real exige CTS/dEQP
- Separa capacidade HW, suporte kernel, implementação driver, exigência app

---

## DEC-008: Licença e atribuição
**Data:** 2026-12-10  
**Decisão:** Código próprio sob MIT (compatível com Mesa). Artefatos PanVK mantêm headers de licença original.  
**Justificativa:** Mesa = MIT; nosso wrapper kbase = MIT; permite uso em app proprietário de teste.

---

## DEC-009: kbase JM IOCTLs e estrutura de átomo verificados
**Data:** 2026-12-10  
**Decisão:** Usar IOCTLs kbase JM (Job Manager) confirmados em implementações existentes (zenithblue-oss/panvk-kbase-android, JimVulkan/mali-panvk, LukeValen/panvk-mali-g52) para Mali-G76 (Bifrost v7, JM).  
**Justificativa:** PanVK upstream usa DRM/Panfrost; Android usa kbase proprietário. A adaptação deve traduzir chamadas PanVK DRM para kbase_ioctl_* nativo. Pesquisa confirmou IOCTLs reais, não inventados.  

**IOCTLs JM confirmados (base KBASE_IOCTL_TYPE = 0x80):**
| IOCTL | Nr | Propósito | Struct |
|-------|-----|-----------|--------|
| KBASE_IOCTL_VERSION_CHECK_JM | 0 | Handshake versão JM | kbase_ioctl_version_check |
| KBASE_IOCTL_SET_FLAGS | 1 | Flags criação contexto | kbase_ioctl_set_flags |
| KBASE_IOCTL_JOB_SUBMIT | 2 | Submissão átomos | kbase_ioctl_job_submit |
| KBASE_IOCTL_GET_GPUPROPS | 3 | Propriedades GPU | kbase_ioctl_get_gpuprops |
| KBASE_IOCTL_MEM_ALLOC | 5 | Alocar memória GPU | kbase_ioctl_mem_alloc |
| KBASE_IOCTL_MEM_QUERY | 6 | Consultar memória | kbase_ioctl_mem_query |
| KBASE_IOCTL_MEM_FREE | 7 | Liberar memória | kbase_ioctl_mem_free |
| KBASE_IOCTL_MEM_JIT_INIT | 14 | Inicializar JIT (falha em Bifrost) | kbase_ioctl_mem_jit_init |
| KBASE_IOCTL_MEM_SYNC | 15 | Cache maintenance | kbase_ioctl_mem_sync |
| KBASE_IOCTL_MEM_COMMIT | 20 | Alterar backing físico | kbase_ioctl_mem_commit |
| KBASE_IOCTL_MEM_ALIAS | 21 | Criar alias memória | kbase_ioctl_mem_alias |
| KBASE_IOCTL_MEM_IMPORT | 22 | Importar memória externa | kbase_ioctl_mem_import |
| KBASE_IOCTL_MEM_EXEC_INIT | 38 | Inicializar zona executável | kbase_ioctl_mem_exec_init |
| KBASE_IOCTL_GET_CPU_GPU_TIMEINFO | 50 | Correlação tempo CPU/GPU | kbase_ioctl_get_cpu_gpu_timeinfo |
| KBASE_IOCTL_VERSION_CHECK | 52 | Handshake CSF (não JM) | kbase_ioctl_version_check |

**Estrutura de átomo JM (48 bytes, stride 48):**
```c
// Layout em panvk-mali-g52 (LukeValen)
uint8_t atom_bytes[48];
memset(atom_bytes, 0, sizeof(atom_bytes));
memcpy(atom_bytes + 0, &jc, 8);        // job_chain pointer
atom_bytes[40] = 1;                     // flag/tipo
memcpy(atom_bytes + 44, &core_req, 4);  // core requirements

struct kbase_ioctl_job_submit submit = {
    .addr = (uint64_t)(uintptr_t)atom_bytes,
    .nr_atoms = 1,
    .stride = 48,
};
ioctl(fd, KBASE_IOCTL_JOB_SUBMIT, &submit)
```

**Evento de conclusão (24 bytes):**
```c
struct panvk_kbase_event_v2 {
    uint32_t event_code;
    uint8_t atom_number;
    uint8_t padding[3];
    uint64_t udata[2];
};
#define KBASE_JD_EVENT_DONE 1
```

**Problemas conhecidos Bifrost v7 (G76/G52):**
1. **Variant não-zero**: GPU reporta variant 0x2 → driver falha "Unknown gpu_id". Fix: zerar variant antes de lookup modelo.
2. **MEM_JIT_INIT ENOMEM**: Falha em Bifrost. Fix: não chamar JIT_INIT; usar GROW_ON_GPF (grow-on-page-fault) para tiler/varying/tess heaps (256 páginas inicial, crescimento 512 páginas).
3. **Gate driver**: Mesa rejeita arch < 9 com VK_ERROR_INCOMPATIBLE_DRIVER. Fix: warn e continuar (PAN_I_WANT_A_BROKEN_VULKAN_DRIVER=1).
4. **Atom stride**: Probar 48, 56, 64, 72 bytes em runtime; 56 bytes (v2 stock), 64 bytes (JimVulkan com seq_nr), 72 bytes (MediaTek frame_nr).

**Fontes verificadas:**
- [zenithblue-oss/panvk-kbase-android BIFROST_V6_V7_RESEARCH.md](https://github.com/zenithblue-oss/panvk-kbase-android/blob/main/worklogs/g615-dxvk/BIFROST_V6_V7_RESEARCH.md)
- [zenithblue-oss/panvk-kbase-android PROGRESS.md](https://github.com/zenithblue-oss/panvk-kbase-android/blob/main/worklogs/g615-dxvk/PROGRESS.md)
- [LukeValen/panvk-mali-g52 gpu_queue_kbase.patch](https://raw.githubusercontent.com/LukeValen/panvk-mali-g52/master/panvk-driver-patch/gpu_queue_kbase.patch)
- [JimVulkan/mali-panvk kbase_kmod.c](https://github.com/JimVulkan/mali-panvk/blob/main/src/panfrost/lib/kmod/kbase_kmod.c)