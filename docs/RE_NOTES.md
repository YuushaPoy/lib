# Reverse-engineering notes: CustomBuffers 1.1.1 / MB Loader 2.12

These notes record observations from the two user-supplied binaries. They are evidence for implementation work, not claims that the replacement is complete.

## Artifacts inspected

- `CustomBuffers-1.1.1.levipack`: contains `CustomBuffers.so`, `manifest.json`, and `icon.png`.
- `MB+Loader_2.12+-+cf5ba32+-+play_APKPure.xapk`: contains the ARM64 split APK; extracted native library `libmods.so` is ELF64 AArch64.

## CustomBuffers.so observations

- ELF64, little-endian AArch64 Android shared library.
- Imports `pl::memory::hook(void*, void*, void**, HookPriority)` and `pl::memory::unhook(void*, void*)`.
- Imports `dlopen` and `dlsym`.
- The hook setup resolves `eglGetProcAddress` and `eglSwapBuffers` through `dlsym(RTLD_DEFAULT, ...)`, then calls Preloader's memory hook with normal priority (enum value 200).
- The hook setup stores original function pointers and has a paired unhook path.
- The `eglGetProcAddress` detour compares requested names against a list of GLES entry points and substitutes internal wrappers. Relevant exported-name strings include:
  - `glDrawElements`, `glDrawArrays`, `glDrawElementsInstanced`
  - `glGetIntegerv`, `glTexImage2D`, `glClearDepthf`
  - `glGetFramebufferAttachmentParameteriv`, `glRenderbufferStorageMultisample`
  - `glDeleteProgram`, `glDeleteFramebuffers`, `glGenFramebuffers`
  - `glProgramBinary`, `glFramebufferTexture2D`, `glReadBuffer`, `glColorMask`
  - `glDepthFunc`, `glDisable`, `glPolygonOffset`, `glRenderbufferStorage`
  - `glIsEnabled`, `glUniform4f`, `glClearColor`, `glGetUniformiv`
  - `glFramebufferRenderbuffer`, `glDrawBuffers`, `glDepthMask`, `glUseProgram`
  - `glClear`, `glGenTextures`, `glBindTexture`, `glTexParameteri`
  - `glCheckFramebufferStatus`, `glTexStorage2D`, `glDeleteRenderbuffers`
  - `glBindFramebuffer`, `glBlitFramebuffer`, `glGetBooleanv`, `glViewport`
  - `glDrawArraysInstanced`, `glDeleteTextures`, `glActiveTexture`
  - `glGetUniformfv`, `glGetError`, `glLinkProgram`, `glGetUniformLocation`
  - `glEnable`, `glFramebufferTextureLayer`, `glGetRenderbufferParameteriv`
  - `eglGetCurrentSurface`, `eglGetCurrentContext`, `eglGetProcAddress`
- Buffer/shadow-related uniform names include `s_ScreenBuffer`, `s_SceneDepthBuffer`, `s_ShadowMap`, `s_ShadowColor`, `s_ShadowAll`, `ShadowPass`, `ShadowTransparentPass`, `ShadowRes`, and `ShadowCull`.

## MB Loader 2.12 observations

- `libmods.so` exports `buffers::installGlHooks()` and `shadow::installGlHooks()` as separate routines.
- It also exports `Java_io_bambosan_mbloader_launcherUtils_NativeMods_customBuffers`.
- The buffer hook routine opens/resolves GLES symbols dynamically (via `dlopen`/`dlsym`) and resolves a broad GLES entry-point set.
- This is a distinct implementation path from CustomBuffers.so's Preloader hook calls. The two must not be conflated or copied as if they used the same hook backend.

## Implementation constraints / next work

1. Reconstruct the full `eglGetProcAddress` wrapper dispatch and wrapper signatures from CustomBuffers.so before implementing GLES interception.
2. Verify the actual RenderDragon EGL/GLES library and symbol availability on Minecraft 1.26.70.
3. Preserve original GL calls and exact signatures; an incorrect function prototype can corrupt registers/stack or crash rendering.
4. Trace framebuffer binding, attachment, viewport, and blit timing before changing screen-buffer coordinates.
5. Trace shadow pass uniforms and framebuffer lifecycle separately from screen-buffer reflection.
6. Test hook install/uninstall and check every hook result before reporting success.

## Important

The original CustomBuffers.so is stripped and its original C++ source is not present in the supplied package. The notes above are static-binary observations only. They do not establish the exact runtime render-pass order on Minecraft 1.26.70, and they do not yet provide a working fix for the purple surface, displaced screen buffer, or missing shadow map.
