# CustomBuffers – Android ARM64 GitHub Actions scaffold

Target: LeviLauncher / Preloader Android, Minecraft 1.26.x, ARM64-v8a.

## Build
1. Create a GitHub repository and upload the contents of this folder.
2. Open **Actions** and run **Build CustomBuffers (Android ARM64)**.
3. Download the `CustomBuffers-android-arm64` artifact.

## Important status
This is a **build scaffold**, not a completed functional repair. It compiles a native Preloader mod shell and packages a `.levipack`, but the GL hooks, screen buffer, and shadow buffer implementations are intentionally stubs. They must be reconstructed and tested against MB Loader before this artifact can be expected to fix reflection displacement or missing shadows.

The original CustomBuffers binary is stripped; its original C++ source was not recovered. Do not treat a successful workflow run as proof that the graphics features work.
