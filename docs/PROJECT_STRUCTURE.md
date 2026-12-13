# Project structure and build process

- `src/main.cpp`: SDL2 dashboard entry point.
- `sce_sys/icon0.png`: PS4 application icon.
- `sce_sys/param.sfo`: generated package metadata (not committed).
- `sce_module/`: optional PS4 system modules staged by CI when present in the toolchain.
- `.github/workflows/build.yml`: OpenOrbis toolchain setup, PS4 compilation, packaging, and artifact upload.
- `Makefile`: PS4-target compile/link/package rules plus source validation/archive targets.
- `BUILD_STATUS.txt`: current verified/unverified build state.

## Build sequence

1. GitHub Actions downloads the pinned OpenOrbis v0.5.4 LLVM 18 toolchain.
2. Clang compiles the SDL2 source for `x86_64-pc-freebsd12-elf`.
3. `ld.lld` links the PS4 ELF using the OpenOrbis linker script and libraries.
4. `create-fself` generates `eboot.bin`.
5. `PkgTool.Core` and `create-gp4` generate the installable homebrew PKG.
6. Actions uploads the PKG and executable for download.

The first successful CI run is the verification gate. A package must still be tested on the target console. All backup and game-data menu items remain non-functional placeholders until separately implemented and verified.
