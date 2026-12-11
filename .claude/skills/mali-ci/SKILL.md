---
name: mali-ci
description: Criar infraestrutura de compilação remota gratuita e reproduzível com GitHub Actions, sem build pesado no Windows.
---


Valide Git e gh por status, sem imprimir tokens. Use um repositório privado existente ou crie um único se necessário e autorizado pelo pedido inicial. Confira franquia, uso de Actions e controle de cobrança; não dispare build pesado se não conseguir garantir que não haverá cobrança. Não altere visibilidade, billing ou credenciais. Use runners Linux padrão hospedados pelo GitHub, não self-hosted local. Documentação: https://docs.github.com/en/billing/concepts/product-billing/github-actions

Use workflow inicialmente manual (workflow_dispatch), permissões mínimas, timeout-minutes, concorrência limitada, sem matriz ampla nem gatilho automático para cada commit. Fixe revisões verificadas de fontes e dependências; verifique licença e integridade. Compile no runner com NDK/SDK necessários, registre toolchain, commit, flags e logs. Não clone Mesa/LLVM ou baixe toolchains pesadas localmente. Publique apenas binários próprios autorizados, hashes SHA-256, manifest e logs pequenos; retenção curta, por exemplo 3 dias. Não armazene chaves, arquivos pessoais, blobs sem autorização ou artefatos de terceiros protegidos. Separe build estático de testes em GPU real: runner padrão não representa Mali-G76. Use o telefone para estes testes mediante comando fornecido ao usuário. Limite gastos, evite retries cegos, explique como baixar artefatos.
