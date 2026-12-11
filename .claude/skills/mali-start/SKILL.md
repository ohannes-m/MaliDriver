---
name: mali-start
description: Iniciar ou retomar o projeto MaliDriver, selecionar uma base verificável e implementar o próximo marco sem duplicar trabalho.
---


Leia CLAUDE.md e documentos de estado, se existirem. Inspecione somente a pasta do projeto; confirme Git e gh sem revelar credenciais. Verifique documentação oficial e repositórios públicos com referências a commits/tags e licenças; compare Mesa PanVK, backend DRM e opções kbase Android. Registre requisitos e incógnitas do kernel, versão Android e ABI. Não confunda biblioteca Vulkan loader com ICD.

Crie ou atualize docs/STATUS.md, docs/DECISIONS.md e docs/TEST_MATRIX.md, um README de execução, scripts pequenos de diagnóstico ADB somente leitura e scripts de build reproduzível para runner remoto. Use /mali-kbase, /mali-vulkan, /mali-ci e /mali-android conforme necessário. Priorize um primeiro marco executável: carregar driver próprio, enumerar GPU, criar dispositivo e validar uma submissão real com resultado verificável. Se build e teste físico não forem possíveis, entregue as partes implementadas e o próximo comando, sem marcar o marco como aprovado. Não faça clone ou build pesado no Windows. Não crie repositório duplicado; confirme existência e limites de cobrança antes de executar CI.
