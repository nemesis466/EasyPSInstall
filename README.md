# 🎮 EasyPSInstall

<p align="center">
  <strong>🇷🇺 <a href="#русский">Русский</a></strong> ·
  <strong>🇬🇧 <a href="#english">English</a></strong>
</p>

---

<a id="русский"></a>

## 🇷🇺 Русский

**EasyPSInstall** — homebrew-приложение для PlayStation 4, предназначенное для поиска и просмотра PKG-пакетов. Проект создаётся на C++ с использованием OpenOrbis PS4 Toolchain.

### 🚧 Текущий этап разработки

Первый этап — запускаемое SDL2-приложение со следующими возможностями:

- 🔎 Поиск PKG на USB-накопителях и во внутреннем хранилище: `/mnt/usb0`, `/mnt/usb1`, `/data/pkg`;
- 🧪 Базовая проверка сигнатуры PKG и размера файла;
- 🎮 Навигация с помощью DualShock 4;
- 🌙 Тёмный интерфейс с разрешением 1080p.

> ⚠️ **Установка пакетов пока не реализована.** Интерфейс не заявляет об успешной установке. Перед добавлением этой функции необходимо отдельно исследовать и проверить безопасный и поддерживаемый механизм установки.

Проверка сигнатуры PKG — только базовая проверка формата. Она не подтверждает, что пакет целый, расшифровывается, может быть установлен или имеет необходимую лицензию.

### ☁️ Облачная сборка

Репозиторий настроен для сборки без локального компьютера. GitHub Actions загружает OpenOrbis Toolchain v0.5.4, проверяет SHA-256 архива, компилирует проект, создаёт EBOOT и упаковывает приложение.

1. Откройте вкладку [Actions](https://github.com/nemesis466/EasyPSInstall/actions).
2. Выберите **Build EasyPSInstall**.
3. Откройте последний запуск для ветки `main`.
4. Если сборка завершилась успешно, скачайте артефакт EasyPSInstall.
5. В артефакте находятся файл `.pkg` и диагностические материалы сборки.

Сборка запускается при отправке изменений в `main`, создании Pull Request или вручную через `workflow_dispatch`.

### 🛠️ Инструменты

- OpenOrbis PS4 Toolchain v0.5.4
- Clang / LLD 18
- C++17
- SDL2
- GitHub Actions (ubuntu-24.04)

### 📁 Структура репозитория

- `.github/workflows/build.yml` — облачная сборка;
- `src/main.cpp` — SDL2-приложение и обработка контроллера;
- `src/core/` — проверка заголовка PKG и сканирование источников;
- `scripts/make_icon.py` — генерация иконки для сборки;
- `Makefile` — правила сборки EBOOT и PKG.

### 📌 Текущие ограничения

- Сканер проверяет только файлы в корне трёх настроенных каталогов.
- Извлечение метаданных из PARAM.SFO и иконок из PKG пока не реализовано.
- Текущий анализатор PKG проверяет только 4-байтовую сигнатуру и основные свойства файла.
- Установка, очередь пакетов, проверка свободного места и безопасное удаление исходных файлов пока не реализованы.
- Работу приложения на реальной PS4 ещё необходимо проверить. Успешная облачная компиляция сама по себе не гарантирует совместимость с консолью.

### 📜 Лицензия

Выбор лицензии пока не завершён. Не распространяйте бинарные файлы сторонних SDK или сторонние ресурсы вместе с исходным кодом этого репозитория.

---

<a id="english"></a>

## 🇬🇧 English

**EasyPSInstall** is a PlayStation 4 homebrew application for discovering and browsing PKG packages. It is developed in C++ using the OpenOrbis PS4 Toolchain.

### 🚧 Current development stage

The first milestone is a bootable SDL2 application featuring:

- 🔎 PKG discovery on USB drives and internal storage: `/mnt/usb0`, `/mnt/usb1`, `/data/pkg`;
- 🧪 Basic PKG magic and file-size validation;
- 🎮 DualShock 4 navigation;
- 🌙 A dark 1080p interface.

> ⚠️ **Package installation is not implemented yet.** The UI does not claim that a package has been installed. A safe and supported installation method must be researched and tested separately before this feature is added.

The PKG magic check is only a basic file-format check. It does not prove that a package is complete, decryptable, installable, or properly licensed.

### ☁️ Cloud build

This repository is designed to build without a local PC. GitHub Actions downloads OpenOrbis Toolchain v0.5.4, verifies its SHA-256, compiles the project, creates the EBOOT, and packages the application.

1. Open the [Actions](https://github.com/nemesis466/EasyPSInstall/actions) tab.
2. Select **Build EasyPSInstall**.
3. Open the latest run for the `main` branch.
4. If the run succeeds, download the EasyPSInstall artifact.
5. The artifact contains the `.pkg` file and build diagnostics.

Builds run on pushes to `main`, pull requests, or manually through `workflow_dispatch`.

### 🛠️ Toolchain

- OpenOrbis PS4 Toolchain v0.5.4
- Clang / LLD 18
- C++17
- SDL2
- GitHub Actions (ubuntu-24.04)

### 📁 Repository layout

- `.github/workflows/build.yml` — cloud build pipeline;
- `src/main.cpp` — SDL2 application and controller loop;
- `src/core/` — PKG header validation and source scanning;
- `scripts/make_icon.py` — CI-generated application icon;
- `Makefile` — EBOOT and PKG build rules.

### 📌 Current limitations

- The scanner currently checks only the top level of the three configured directories.
- PARAM.SFO metadata extraction and icon extraction are not implemented yet.
- The current PKG parser checks only the 4-byte magic and basic file properties.
- Installation, queueing, free-space checks, and safe source-file deletion are not implemented yet.
- Runtime behavior on a physical PS4 still needs to be tested; a successful cloud compilation alone does not prove console compatibility.

### 📜 License

License selection is pending. Do not redistribute third-party SDK binaries or assets as part of this source repository.

---

<p align="center">
  🎮 <strong>EasyPSInstall</strong> · Built for the PlayStation 4 homebrew community
  <br />
  <a href="#русский">🇷🇺 Русский</a> · <a href="#english">🇬🇧 English</a>
</p>
