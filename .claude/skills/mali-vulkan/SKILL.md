---
name: mali-vulkan
description: Implementar e verificar funcionalidades Vulkan 1.2/1.3/1.4 em PanVK para Mali-G76, shaders, sincronização, memória, pipelines e conformidade.
---


Use especificação Khronos vigente para a versão alvo e o código real da revisão escolhida. Crie matriz por requisito obrigatório, opcional e extensão: implementação, teste, resultado, evidência, dependência do hardware. Consulte Vulkan-Docs, Vulkan-CTS e dEQP. Não deduza conformidade pela versão de VkPhysicalDeviceProperties.

Teste incremental: enumeração, propriedades/features/limits; dispositivo; buffers/imagens e tipos de memória; transferências com readback conhecido; compute com comparação CPU; render offscreen e comparação de imagem; descritores; semáforos/fences/barreiras; pipeline cache; WSI Android e AHB quando aplicável; stress e regressões. Teste erros e ciclo de vida, não apenas VK_SUCCESS. Use validation layers quando disponíveis e anote cobertura CTS e falhas. Não anuncie versão ou extensão além do que a implementação e testes sustentam. Separe capacidade do hardware, suporte de kernel, implementação do driver e exigência do aplicativo.
