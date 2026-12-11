---
name: mali-kbase
description: Auditar compatibilidade do kernel MediaTek MT6785, Mali Bifrost e ABI kbase para um driver Vulkan Android autorizado.
---


Comece com evidências somente leitura: versão/build do kernel, ABI Android, identificação da GPU, bibliotecas e interfaces acessíveis pelo aplicativo de teste. Não assuma uma versão kbase a partir do SoC. Compare UAPI legítima, estruturas, alinhamentos, semântica de memória, job submission, sincronização e gerenciamento de vida útil com a base escolhida. Diferencie DRM Panfrost de kbase proprietário; documente incompatibilidades.

Priorize interface suportada e aplicação de teste própria. Não altere permissões de /dev, SELinux ou kernel, não explore falhas ou tente superar isolamento. Se o kernel impedir acesso em app comum, registre como bloqueio; considere suporte oficial ou kernel de desenvolvimento separado somente com autorização futura. Teste incremental com timeout, checagem de erros, limpeza e resultados determinísticos. Não force acesso a um caminho que o sistema negue.
