# CustomBuffers Android rework

Target: LeviLauncher / Preloader Android, Minecraft Bedrock 1.26.70, ARM64-v8a.

## Current status

This branch is a reverse-engineering and compatibility work-in-progress. It is **not yet a working replacement** for CustomBuffers 1.1.1. Do not install a build from this branch as a graphics fix until the GL hook chain and buffer lifecycle are implemented and tested in-game.

## Build

Run the **Build CustomBuffers (Android ARM64)** workflow from GitHub Actions. A successful compile only verifies the native mod shell; it does not prove that screen or shadow buffers work.

## Reverse-engineering evidence

See [docs/RE_NOTES.md](docs/RE_NOTES.md) for findings from the supplied CustomBuffers 1.1.1 levipack and MB Loader 2.12 ARM64 library.
