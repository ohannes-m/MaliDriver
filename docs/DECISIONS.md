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
**Decisão:** Usar **Mesa 24.2** (tag `mesa-24.2.0` ou branch `24.2`) como base para PanVK Bifrost.  
**Justificativa:**
- Mesa 24.2 tem suporte Bifrost maduro (PanVK r10+)
- Tag estável, não main branch mutável
- Licença MIT compatível
- PanVK upstream usa DRM/Panfrost; precisamos adaptar para kbase Android
- Evitar main branch que pode ter breaking changes

**Alternativas consideradas:**
- Mesa main (muito volátil)
- panvk-r10 tag antiga (pode faltar fixes recentes)
- Mesa 23.x (suporte Bifrost menos completo)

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