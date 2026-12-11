---
name: mali-performance
description: Medir e otimizar desempenho real na Mali-G76 MC4, frametime, shaders, memória, largura de banda e temperatura.
---


Só otimize após estabelecer uma referência funcional. Compare driver original e candidato na mesma resolução, qualidade, cena, versão, duração e condição térmica. Registre FPS médio, percentis de frametime, 1% low (defina cálculo), memória, clocks, temperatura e utilização CPU/GPU quando mensuráveis. Separe cold/warm shader cache e use várias repetições; não invente métricas indisponíveis.

Investigue primeiro gargalos com evidências: custo CPU de submissão, compilação de shaders, pipeline cache, render passes/tile memory, barreiras, bandwidth, formatos, alocação e stutter. Mude um fator por vez; preserve correção visual e sincronização. Não desative proteção térmica nem reduza qualidade para alegar ganho. Testes de RDR e emuladores são úteis quando suportados, mas não substituem testes Vulkan pequenos e CTS. Registre regressões e mantenha rollback.
