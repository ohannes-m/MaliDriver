---
name: mali-android
description: Integrar driver Vulkan com Android 13, loader, WSI, swapchain, AHardwareBuffer e aplicativo de teste sem substituir o driver original.
---


Separe ICD/HAL Vulkan, loader, EGL/GLES, SurfaceFlinger, gralloc e HWC. Documente a ABI arm64 e necessidade eventual de arm32, namespace de linker, seleção de driver e restrições do sistema. Use mecanismo oficialmente suportado pelo aplicativo ou teste próprio. Não prometa seleção universal por Shizuku ou ADB sem demonstrar suporte real. Preserve driver original; não altere APK de terceiros, partições ou segurança do sistema.

Valide lifecycle da Activity/Surface, ANativeWindow, swapchain, acquire/present, native fences, AHardwareBuffer e sincronização conforme extensões realmente expostas. Teste rotação, background/foreground, resize, perda de superfície, recuperação e ausência de vazamentos. Se houver híbrido, cada VkDevice possui seus objetos; compartilhamento apenas com interoperabilidade válida e testada. Compare com driver original e mantenha fallback explícito. Integração global é etapa separada; não declare concluída com teste de um único app.
