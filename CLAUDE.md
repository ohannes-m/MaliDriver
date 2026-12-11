# MaliDriver — regras permanentes do projeto

## Missão
Construir e validar um driver Vulkan Android real para Redmi Note 10S, ARM Mali-G76 MC4 (Bifrost), Helio G95/MT6785, MIUI Global 14.0.11 TKLMIXM, Android 13/API 33, arm64. Vulkan 1.2 funcional é a meta mínima, 1.3+ se implementado e comprovado. Não confundir versão reportada com conformidade. O usuário quer um driver de uso geral, não um patch que apenas inicia um jogo.

## Limites de execução
- Windows local, pouco espaço livre (~10 GB). Não clone Mesa integralmente, não compile Mesa/LLVM/PanVK localmente, não instale dependências grandes nem duplique SDK/NDK. Faça builds pesados somente em runners Linux padrão do GitHub Actions, com repositório privado e dentro da franquia gratuita. Se não puder verificar a franquia e o bloqueio de cobrança, não dispare builds pesados; informe o bloqueio. Sem cartão, compra, runner pago ou mudança de visibilidade sem autorização.
- Git/GH CLI podem estar instalados e autenticados; confirme com `git --version`, `gh --version`, `gh auth status` sem imprimir tokens. Não crie repositórios duplicados. Não capture, leia, exporte ou versione segredos/chaves de API. Não altere arquivos fora do projeto nem configurações globais.
- Dispositivo sem root; ADB Wi-Fi preferido. Não desbloqueie, faça root, altere partições, permissões críticas, SELinux ou proteções térmicas. Não tente contornar isolamento do Android. Use APIs documentadas e ambientes de teste autorizados. Não modifique APKs de terceiros como condição de teste; use aplicativo próprio e jogos que suportam seleção de driver.
- Preserve driver original e OpenGL ES/EGL/SurfaceFlinger/HWC/gralloc. Comece por driver Vulkan independente para aplicativo próprio; integração global é um objetivo separado, condicionado à viabilidade e autorização.

## Método e evidências
- Use código aberto existente (Mesa/PanVK e adaptação kbase verificável); compare upstream, licenças, revisões e compatibilidade com kernel antes de escolher base. Não presuma que PanVK upstream DRM funciona diretamente sobre kbase Android.
- Progresso anterior relatado, não reproduzido nesta pasta: PanVK r10 reportou Vulkan 1.4.363; inicialização e submissões vazias funcionaram; um teste de RDR abriu com adaptação anterior, desempenho não comprovado. Não trate estes relatos como CTS aprovado. Aproveite arquivos anteriores somente se o usuário os fornecer; não os procure fora da pasta sem autorização.
- Não anuncie features/limites/extensões falsas; não use stubs de sucesso, nem CPU fallback silencioso, nem desative checagens para alegar suporte. Verifique requisitos Vulkan e resultados reais, inclusive imagem/readback e sincronização. Registre separadamente compilado, executado, aprovado, falhou, bloqueado e não testado.
- Mantenha `docs/STATUS.md`, `docs/DECISIONS.md`, `docs/TEST_MATRIX.md` e instruções reproduzíveis. Preserve trabalho existente, não recomece por conveniência. Não faça alterações não solicitadas. Faça commits pequenos quando a configuração Git estiver pronta, sem segredos.
- Quando uma ação local ou teste físico for indispensável, entregue comando curto/roteiro e peça somente a informação necessária. Não invente resultados nem afirme execução física remota. Trabalhe autonomamente dentro dos limites; pare se houver bloqueio real.

## Skills
Use as skills de projeto conforme a etapa: /mali-start, /mali-vulkan, /mali-kbase, /mali-android, /mali-ci, /mali-performance. Não carregue todas indiscriminadamente. O prompt inicial é INICIAR.txt.
