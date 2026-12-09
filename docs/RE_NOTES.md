# Reverse-engineering notes: CustomBuffers 1.1.1 / MB Loader 2.12

These notes record observations from static analysis of the user-supplied binaries. They are not proof of runtime behavior on Minecraft 1.26.70.

## Artifacts inspected

- `CustomBuffers-1.1.1.levipack`: contains `CustomBuffers.so`, `manifest.json`, and `icon.png`.
- `MB+Loader_2.12+-+cf5ba32+-+play_APKPure.xapk`: contains the ARM64 split APK and `libmods.so`.

## CustomBuffers.so

- ELF64 little-endian AArch64 Android shared library.
- Imports Preloader's `pl::memory::hook(void*, void*, void**, HookPriority)` and `pl::memory::unhook(void*, void*)`.
- Imports `dlopen` and `dlsym`.
- The initialization routine opens `libGLESv3.so`, falling back to `libGLESv2.so`, with `RTLD_NOW` (2).
- It resolves a large GLES entry-point set from that handle and stores the original function pointers in a global dispatch table. The resolved names include:
  - `glGetFloatv`, `glGetIntegerv`, `glGetBooleanv`
  - `glTexImage2D`, `glTexStorage2D`, `glRenderbufferStorage`, `glRenderbufferStorageMultisample`
  - `glGenTextures`, `glBindTexture`, `glDeleteTextures`, `glActiveTexture`, `glTexParameteri`
  - `glGenFramebuffers`, `glBindFramebuffer`, `glDeleteFramebuffers`, `glFramebufferTexture2D`, `glFramebufferTextureLayer`, `glFramebufferRenderbuffer`, `glCheckFramebufferStatus`, `glBlitFramebuffer`, `glReadBuffer`, `glDrawBuffers`
  - `glGenRenderbuffers`, `glBindRenderbuffer`, `glDeleteRenderbuffers`, `glGetRenderbufferParameteriv`, `glGetFramebufferAttachmentParameteriv`
  - `glDrawElements`, `glDrawArrays`, `glDrawElementsInstanced`, `glDrawArraysInstanced`
  - `glUseProgram`, `glLinkProgram`, `glDeleteProgram`, `glProgramBinary`, `glGetUniformLocation`, `glGetUniformiv`, `glGetUniformfv`, `glUniform4f`
  - `glClear`, `glClearColor`, `glClearDepthf`, `glDepthMask`, `glDepthFunc`, `glColorMask`, `glEnable`, `glDisable`, `glIsEnabled`, `glPolygonOffset`, `glViewport`, `glGetError`
  - EGL names also appear in the dispatch data: `eglGetCurrentContext`, `eglGetCurrentSurface`, `eglSwapBuffers`, `eglGetProcAddress`.
- It checks that required GLES entry points resolved before proceeding.
- It resolves `eglGetProcAddress` and `eglSwapBuffers` through `dlsym(RTLD_DEFAULT, ...)`.
- It reads `/proc/self/maps`, parses mapping records, and looks for the `libminecraftpe.so` mapping. It then uses the discovered module base in its hook setup.
- It calls Preloader `pl::memory::hook` with priority value 200 (Normal) and stores original-function pointers. The two EGL hook paths are set up separately and have matching original-pointer storage.
- The EGL proc-address detour compares requested symbol names and returns the mod's wrappers for selected GLES calls, otherwise delegates to the original proc-address function.
- Related shader uniform names in the binary include `s_ScreenBuffer`, `s_SceneDepthBuffer`, `s_ShadowMap`, `s_ShadowColor`, `s_ShadowAll`, `ShadowPass`, `ShadowTransparentPass`, `ShadowRes`, and `ShadowCull`.

## MB Loader 2.12 / libmods.so

- ELF64 AArch64 library.
- Exports `buffers::installGlHooks()` and `shadow::installGlHooks()` as distinct routines, plus JNI entry point `Java_io_bambosan_mbloader_launcherUtils_NativeMods_customBuffers`.
- `buffers::installGlHooks()` opens `libGLESv3.so`, falling back to `libGLESv2.so`, and resolves a broad GLES entry-point table using `dlsym`.
- It also scans `/proc/self/maps` and installs hooks through a helper that accepts a target address, detour address, and original-function storage. This is a separate implementation from the Preloader hook calls imported by CustomBuffers.so.
- Shadow hooks are a separate install routine; do not assume the buffer hook routine also installs dynamic-shadow behavior.

## What this establishes—and what it does not

Established by static inspection:
1. CustomBuffers uses a GLES dispatch table and intercepts `eglGetProcAddress` so callers can receive its wrappers.
2. It hooks EGL entry points through Preloader's memory hook API.
3. It locates `libminecraftpe.so` by scanning process mappings.
4. Screen-buffer and shadow-related shader uniforms exist in the binary.
5. MB Loader separates buffer-hook installation from shadow-hook installation.

Not established:
- The exact runtime call order of RenderDragon passes on Minecraft 1.26.70.
- Which particular wrapper causes the reported reflection displacement.
- Whether the purple output is due to missing hook installation, a failed framebuffer attachment, stale texture dimensions, or shader-side sampling coordinates.
- Whether MB Loader's separate shadow hook code is compatible with LeviLauncher / Preloader when transplanted.

## Safe implementation plan

1. Reconstruct wrapper signatures and the EGL proc-address dispatch before installing any GLES detours.
2. Verify GLES/EGL symbol availability on the target runtime.
3. Preserve original function signatures and always delegate unhandled proc-address requests to the original function.
4. Track framebuffer binding, attachments, viewport, and blit state without changing render-pass ordering until it is observed.
5. Keep screen-buffer and shadow-buffer lifecycle changes separate.
6. Check every hook result and roll back partial installation on failure.
7. Validate on Minecraft 1.26.70 with logs and an in-game capture before calling the mod fixed.

The original CustomBuffers.so is stripped and its original C++ source was not included. Static disassembly is therefore a reconstruction aid, not a substitute for runtime testing.

## Additional control-flow reconstruction

The initialization routine also does more than populate the GLES function table:

- It parses the ELF64 program headers of the mapped `libminecraftpe.so` image (validating ELF magic, ELFCLASS64, and AArch64 machine type) and searches its dynamic symbol metadata for named GLES symbols.
- It invokes a helper with the module base, symbol name, wrapper address, and original-function storage. The helper is responsible for locating the engine-side symbol and installing the corresponding hook. This is distinct from simply calling `dlsym` on the GLES library.
- The setup includes a set of 20 GLES wrapper entries in its `eglGetProcAddress` dispatch table. The statically observed dispatch names are:
  1. `glDrawElements`
  2. `glDrawArrays`
  3. `glDrawElementsInstanced`
  4. `glDrawArraysInstanced`
  5. `glUseProgram`
  6. `glActiveTexture`
  7. `glBindTexture`
  8. `glLinkProgram`
  9. `glDeleteProgram`
  10. `glProgramBinary`
  11. `glDeleteFramebuffers`
  12. `glDeleteRenderbuffers`
  13. `glDeleteTextures`
  14. `glFramebufferTexture2D`
  15. `glFramebufferTextureLayer`
  16. `glFramebufferRenderbuffer`
  17. `glTexStorage2D`
  18. `glTexImage2D`
  19. `glRenderbufferStorage`
  20. `glRenderbufferStorageMultisample`
- The second EGL hook is an `eglSwapBuffers` detour. The first is the `eglGetProcAddress` detour. The latter returns the corresponding wrapper for the 20 names above and delegates unrecognized names to the saved original proc-address function.
- The wrapper body for draw calls is substantial: static disassembly shows it calls the original GL function, tracks render state, and invokes additional routines for framebuffer/texture management. This is not safely reproducible by replacing it with a trivial pass-through wrapper.

This control-flow evidence is why the current scaffold must not claim to be a functional port: a working port needs the wrapper behavior and state lifecycle, not just the symbol names and hook installation calls.
The original CustomBuffers.so is stripped and its original C++ source was not included. Static disassembly is therefore a reconstruction aid, not a substitute for runtime testing.

## Important correction: MB Loader's separate shadow subsystem

Disassembly of the JNI entry points shows:

- `Java_io_bambosan_mbloader_launcherUtils_NativeMods_customBuffers` calls only `buffers::installGlHooks()`.
- The separate `Java_io_bambosan_mbloader_launcherUtils_NativeMods_dynamicShadows` entry point configures and installs the `shadow` subsystem.
- Therefore `shadow::installGlHooks()` in MB Loader is part of its Dynamic Shadows feature, not automatically part of the CustomBuffers JNI entry point.

Do not transplant MB Loader's Dynamic Shadows hooks as if they were required by CustomBuffers. The original CustomBuffers.so contains its own shadow-related uniforms and render-state logic, but the MB Loader CustomBuffers entry point and Dynamic Shadows entry point are separate features.


## Target Minecraft binary supplied by the user

Artifact: libmc.zip, containing libminecraftpe.so (343,574,896 bytes).

- ELF64, little-endian, AArch64 shared object; Android API 26; NDK r28c.
- SONAME: libminecraftpe.so.
- Build ID: c49cfa3e05869104c8915406b8865945b9d9c8a7.
- The binary itself does not contain an unambiguous literal Minecraft version string, so version 1.26.70 is associated with the user's supplied target context, not independently proven by this ELF alone.
- Dynamic symbol table summary: 93,530 defined and 1,018 undefined symbols.
- The ELF has direct dynamic imports for many GLES/EGL calls, including eglGetProcAddress, eglSwapBuffers, glBindFramebuffer, glDrawElements, glUseProgram, glActiveTexture, glBindTexture, glFramebufferTexture2D, glTexImage2D, glRenderbufferStorage, and glViewport.
- The dynamic relocation table contains R_AARCH64_JUMP_SLOT entries for imported GLES/EGL functions. Examples:
  - eglGetProcAddress: relocation slot virtual address 0x140adfc0
  - eglSwapBuffers: relocation slot virtual address 0x140adfd8
  - glDrawElements: relocation slot virtual address 0x1406f5d8
  - glBindFramebuffer: relocation slot virtual address 0x1406f418
  - glUseProgram: relocation slot virtual address 0x1406f618
  - glFramebufferTexture2D: relocation slot virtual address 0x1406f460
- This target binary therefore exposes a concrete PLT/GOT relocation path for imported GL/EGL symbols. It does not mean the relocation slot virtual addresses can be blindly patched: runtime load bias, RELRO/protection, symbol resolution timing, and the Preloader hook contract still need to be handled correctly.
- Among the 20 wrapper names observed in the original CustomBuffers eglGetProcAddress table, the target binary has direct undefined dynamic imports/PLT relocations for 15 names. Five do not appear as direct dynamic imports: glDrawArraysInstanced, glDrawElementsInstanced, glFramebufferTextureLayer, glProgramBinary, and glRenderbufferStorageMultisample. They may be obtained through proc-address extensions or not used by this binary; runtime behavior must be checked.
- The target imports libGLESv2.so and libEGL.so as dependencies.

### Consequence for implementation

The target binary confirms that the expected EGL/GLES import surface exists, and it gives exact relocation entries to inspect. The next step is to reconstruct the original CustomBuffers hook helper's relocation/symbol resolution logic and compare its assumptions against this target ELF. Do not use hard-coded virtual addresses as process addresses, and do not claim a functioning hook until runtime install checks and GL call-through are validated.


### PLT/GOT protection detail

- The target ELF has a `.got.plt` section at virtual address `0x1406f120` with size `0x5ca00`.
- Its `PT_GNU_RELRO` range is `0x138714c0` through `0x140c7b20`, which includes `.got.plt`.
- Consequently, a runtime PLT/GOT detour cannot assume the relocation slots remain writable after loader relocation. Any implementation must use a supported hook backend or correctly manage page protection and restore it; blindly writing the GOT slot is not valid.
- The target has 47,422 `R_AARCH64_JUMP_SLOT` relocations overall. The exact GL/EGL entries listed above are only a small subset.
