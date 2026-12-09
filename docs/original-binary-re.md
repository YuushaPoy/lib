# Original CustomBuffers 1.1.1 — reverse-engineering notes

These notes are based on the user-provided `CustomBuffers.so` from
`CustomBuffers-1.1.1(2).levipack` and the user-provided
`libminecraftpe.so` from `libmc.zip`.

## Binary identity and loader contract

- ELF64, little-endian, AArch64 Android shared library.
- Exports `PLGetModRegistration`.
- Imports the Preloader hook API:
  - `pl::memory::hook(void*, void*, void**, HookPriority)`
  - `pl::memory::unhook(void*, void*)`
- Also imports `liblog`, `libdl`, and `libm`.
- Original package manifest declares `preload-native`, entry `CustomBuffers.so`,
  and Minecraft versions `1.26.*` and `1.26.5*`.
- This proves the original package targets the Preloader-style native-mod ABI;
  it does not prove that a particular LeviLauncher build loads it successfully.

## Hook registration table

The original installer resolves the following names and registers their wrappers
with Preloader's memory hook API at priority 200. The wrapper addresses below are
virtual addresses in the original `CustomBuffers.so`.

| GL/EGL symbol | Wrapper VA |
|---|---:|
| `glDrawElements` | `0x4360c` |
| `glDrawArrays` | `0x43de4` |
| `glDrawElementsInstanced` | `0x445ac` |
| `glDrawArraysInstanced` | `0x44d94` |
| `glUseProgram` | `0x4555c` |
| `glActiveTexture` | `0x4560c` |
| `glBindTexture` | `0x456c4` |
| `glLinkProgram` | `0x45798` |
| `glDeleteProgram` | `0x457e8` |
| `glProgramBinary` | `0x45838` |
| `glDeleteFramebuffers` | `0x458ac` |
| `glDeleteRenderbuffers` | `0x4596c` |
| `glDeleteTextures` | `0x45a2c` |
| `glFramebufferTexture2D` | `0x45f14` |
| `glFramebufferTextureLayer` | `0x46004` |
| `glFramebufferRenderbuffer` | `0x460f4` |
| `glTexStorage2D` | `0x461d0` |
| `glTexImage2D` | `0x462c0` |
| `glRenderbufferStorage` | `0x463ec` |
| `glRenderbufferStorageMultisample` | `0x464c8` |
| `eglSwapBuffers` | `0x42bf8` |
| `eglGetProcAddress` | `0x42d98` |

The first 20 entries are GLES hooks; the last two are EGL hooks. The EGL
`eglGetProcAddress` wrapper dispatches the same GLES symbol set to wrapper
addresses when callers request them dynamically.

## Important implementation detail

The installer contains its own ELF64 dynamic-symbol resolver for
`libminecraftpe.so`; it validates ELF magic, ELFCLASS64 and AArch64
(`e_machine = EM_AARCH64`), walks program headers and dynamic metadata, then
uses the Preloader memory-hook API. This is not a direct GOT-slot patching
implementation. Consequently, the branch's earlier concern about writing to
RELRO-protected GOT slots is not, by itself, a reason to replace this design
with guessed GOT writes.

## What is not yet established

- The disassembly does not reveal the original source-level intent of every
  state transition.
- No runtime trace from LeviLauncher is available here, so successful hook
  installation and correct render-pass timing are unverified.
- The observed screen-buffer displacement and missing shadow contents cannot
  responsibly be fixed by changing guessed offsets or by replacing the
  original wrappers with pass-through hooks.
- The original binary is stripped; reconstructing and validating its render
  state machine is still required before claiming a corrected build.

## Next engineering targets

1. Trace the draw/program/framebuffer wrappers as one state machine, including
   framebuffer attachments and renderbuffer/texture lifetime.
2. Trace uniform-name handling for `s_ScreenBuffer`, `s_SceneDepthBuffer`,
   `s_ShadowMap`, `s_ShadowColor`, and the shadow-pass markers.
3. Compare actual render-pass dimensions and viewport origin with the sampling
   coordinates used for the screen buffer.
4. Instrument resource allocation and pass activation to distinguish an absent
   shadow render pass from a failed texture attachment or stale texture binding.
5. Only then implement a source-level change and produce a test package.

## State tracking visible in wrapper disassembly

Additional wrapper inspection shows that the original is not merely forwarding all
calls:

- `glUseProgram` records the current program ID in thread-local state before
  forwarding to the saved/original function.
- `glActiveTexture` records the active texture unit (normalized from
  `GL_TEXTURE0`).
- `glBindTexture` records the bound object for `GL_TEXTURE_2D` by active
  texture unit, then forwards the call.
- `glLinkProgram` calls an internal program-metadata helper before forwarding.
- `glDeleteProgram` calls an internal cleanup helper before forwarding.
- Framebuffer/texture allocation and attachment wrappers preserve the original
  arguments and forward to their saved functions; they also maintain a
  thread-local recursion/depth counter used by the surrounding state logic.
- The draw wrappers are the central decision points: they consult thread-local
  program/texture state and invoke internal routines before or around the real
  draw call. The EGL swap wrapper also maintains per-thread frame/update state.

This narrows the next investigation: the screen/shadow issue is more likely in
the draw-time state machine, its render-pass classification, or the internal
buffer copy/attachment path than in a missing basic `glBindFramebuffer` hook.

## Shader-program classification

The internal program-registration path resolves uniform locations by name and,
for selected sampler/pass uniforms, queries their integer values through a
second GL callback. The strings and call sequence establish that it checks:

- `s_ScreenBuffer`
- `s_SceneDepthBuffer`
- `ShadowPass`
- `ShadowRes`
- `s_ShadowMap`
- `ShadowTransparentPass`
- `s_ShadowAll`
- `s_ShadowColor`
- `ShadowCull`

The code also references `u_model` and `u_model[0]` in a separate uniform
inspection path. This is strong evidence that CustomBuffers classifies linked
shader programs by their uniform interface, then caches the results in an
internal per-program hash table. It does not prove the exact semantic meaning
of every cached flag; that still needs to be traced through the draw wrapper.

This matters for debugging missing shadows: the next check should verify that
the linked RenderDragon programs expose the expected uniform names and that
the cached program records are populated. A shadow texture allocation alone
would not prove that the shadow-producing draw calls were recognized.

## Draw-time buffer allocation and resolution policy

The `glDrawElements` wrapper has a program-change gate: it compares the
currently tracked program ID with a cached program ID before refreshing the
per-program buffer configuration. The refresh path:

- starts with a 2048-pixel fallback resolution;
- can obtain a scale value from an internal callback;
- derives a resolution from that scale and clamps it to the range 256–4096;
- selects a depth internal format based on the queried shader/program state;
- calls internal framebuffer/texture setup and validation routines;
- saves and restores framebuffer/texture/viewport-related GL state around
  custom-buffer operations.

This is relevant to the reported GPU cost: the original can still allocate,
validate, and operate on a large custom buffer even if the shader later samples
the wrong texture or the shadow pass is not recognized. The disassembly alone
does not prove that this is the cause of the lag, but it gives a concrete path
to instrument instead of assuming ray tracing or adding a new rendering pass.
