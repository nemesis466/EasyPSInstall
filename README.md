# EasyPSInstall

A native PlayStation 4 homebrew package browser built with C++ and the OpenOrbis PS4 Toolchain.

## Current development stage

The first milestone is a bootable SDL2 application with:
- USB and internal-storage .pkg discovery (/mnt/usb0, /mnt/usb1, /data/pkg);
- basic PKG magic and file-size validation;
- DualShock 4 navigation;
- a 1080p dark interface.

**Package installation is intentionally not implemented in this milestone.** The UI does not claim that a package was installed. A supported and verified installation backend must be researched and tested separately before adding that operation.

The PKG magic check is only a basic file-format check. It does not prove that the package is complete, decryptable, installable, or licensed.

## Cloud build

This repository is designed to build without a local PC. GitHub Actions downloads OpenOrbis Toolchain v0.5.4, verifies its SHA-256, compiles the project, creates the EBOOT and packages the application.

1. Open the Actions tab.
2. Select Build EasyPSInstall.
3. Open the latest run for the main branch.
4. Download the EasyPSInstall commit artifact when the run succeeds.
5. The artifact contains the .pkg file and build diagnostics.

Builds run on pushes to main, pull requests, or manually through workflow_dispatch.

## Toolchain

- OpenOrbis PS4 Toolchain v0.5.4
- Clang / LLD 18
- C++17
- SDL2
- GitHub Actions (ubuntu-24.04)

## Repository layout

- .github/workflows/build.yml — cloud build pipeline
- src/main.cpp — SDL2 application and controller loop
- src/core/ — PKG header validation and source scanning
- scripts/make_icon.py — deterministic CI-generated package icon
- Makefile — EBOOT and PKG build rules

## Important limitations

- The scanner currently checks only the top level of the three configured directories.
- Metadata extraction from PARAM.SFO and icon extraction are not yet implemented.
- The current PKG parser checks only the 4-byte magic and basic file properties.
- Installation, queueing, free-space checks, and safe source-file deletion are not yet implemented.
- Runtime behavior on a physical PS4 must be tested; a successful cloud compilation alone is not proof of console compatibility.

## License

License selection is pending. Do not redistribute third-party SDK binaries or assets as part of this source repository.
