# 🎮 EasyPSInstall

[🇷🇺 Русский](README.md) | 🇬🇧 **English**

**EasyPSInstall** is a PlayStation 4 homebrew application for discovering and browsing PKG packages. It is developed in C++ using the OpenOrbis PS4 Toolchain.

## 🚧 Current development stage

The first milestone is a bootable SDL2 application featuring:

- 🔎 PKG discovery on USB drives and internal storage: `/mnt/usb0`, `/mnt/usb1`, `/data/pkg`;
- 🧪 Basic PKG magic and file-size validation;
- 🎮 DualShock 4 navigation;
- 🌙 A dark 1080p interface.

> ⚠️ **Package installation is not implemented yet.** The UI does not claim that a package has been installed. A safe and supported installation method must be researched and tested separately before this feature is added.

The PKG magic check is only a basic file-format check. It does not prove that a package is complete, decryptable, installable, or properly licensed.

## ☁️ Cloud build

This repository is designed to build without a local PC. GitHub Actions downloads OpenOrbis Toolchain v0.5.4, verifies its SHA-256, compiles the project, creates the EBOOT, and packages the application.

1. Open the [Actions](https://github.com/nemesis466/EasyPSInstall/actions) tab.
2. Select **Build EasyPSInstall**.
3. Open the latest run for the `main` branch.
4. If the run succeeds, download the EasyPSInstall artifact.
5. The artifact contains the `.pkg` file and build diagnostics.

Builds run on pushes to `main`, pull requests, or manually through `workflow_dispatch`.

## 🛠️ Toolchain

- OpenOrbis PS4 Toolchain v0.5.4
- Clang / LLD 18
- C++17
- SDL2
- GitHub Actions (ubuntu-24.04)

## 📁 Repository layout

- `.github/workflows/build.yml` — cloud build pipeline;
- `src/main.cpp` — SDL2 application and controller loop;
- `src/core/` — PKG header validation and source scanning;
- `scripts/make_icon.py` — CI-generated application icon;
- `Makefile` — EBOOT and PKG build rules.

## 📌 Current limitations

- The scanner currently checks only the top level of the three configured directories.
- PARAM.SFO metadata extraction and icon extraction are not implemented yet.
- The current PKG parser checks only the 4-byte magic and basic file properties.
- Installation, queueing, free-space checks, and safe source-file deletion are not implemented yet.
- Runtime behavior on a physical PS4 still needs to be tested; a successful cloud compilation alone does not prove console compatibility.

## 📜 License

License selection is pending. Do not redistribute third-party SDK binaries or assets as part of this source repository.

---

<p align="center">
  🎮 <strong>EasyPSInstall</strong> · Built for the PlayStation 4 homebrew community
  <br />
  <a href="README.md">🇷🇺 Читать на русском</a>
</p>
