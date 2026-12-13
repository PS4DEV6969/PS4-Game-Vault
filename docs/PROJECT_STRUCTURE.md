# Project structure and development boundaries

## Source layout

- `src/main.cpp`: SDL2 dashboard entry point and current menu prototype.
- `sce_sys/icon0.png`: application icon asset, kept in the conventional PS4 metadata directory.
- `.github/workflows/build.yml`: GitHub Actions source validation and source-archive workflow.
- `Makefile`: local source-layout checks and source-archive packaging.
- `BUILD_STATUS.txt`: honest record of what has and has not been built.
- `archive/source-archives/`: retained historical source snapshots.

## Current milestone

This milestone is repository organization and source validation only. The workflow does not install an OpenOrbis toolchain, compile PS4 code, sign content, or create an installable PKG. A source ZIP is not a PS4 application package.

## Implementation order

1. Establish a repeatable, verified PS4-target build using a compatible OpenOrbis toolchain and SDL2 target library.
2. Test the dashboard on the target PS4 before adding system-facing functionality.
3. Add non-destructive library/catalogue and storage handling.
4. Implement additional features only where the required PS4 APIs and safe, authorized workflows are verified.

The current menu entries for disc backup, installed-game backup, FPKG creation, PKG installation, updates/DLC, and save backup are placeholders. Their presence in the menu is not evidence that those operations work.
