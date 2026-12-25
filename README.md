# xsuite

<p align="center">
  <img alt="Version" src="https://img.shields.io/github/v/release/TsukiNi22/xsuite">
  <img alt="CI" src="https://github.com/TsukiNi22/xsuite/actions/workflows/ci.yml/badge.svg">
  <img alt="Last commit" src="https://img.shields.io/github/last-commit/TsukiNi22/xsuite">
  <img alt="License" src="https://img.shields.io/github/license/TsukiNi22/xsuite">
</p>

> [!TIP]
> Documentation [TsukiNi22/xsuite](https://tsukini22.github.io/xsuite/docs/) (v1.3.0).

Installs, updates and launches the xsuite applications from one place.

### Table of Contents
 - [Features](#features)
 - [Dependencies](#dependencies)
 - [Packages](#packages)
 - [Quick Setup 1 (All)](#quick-setup---1-all)
 - [Quick Setup 2 (Limited)](#quick-setup---2-limited)
 - [Windows and Android](#windows-and-android)
 - [Usage](#usage)
 - [Unit tests](#unit-tests)
 - [Workflows/Release](#workflowsrelease)
 - [License](#license)

## Features
- **Catalog:** one signed list of the applications, their docs and packages
- **Updates:** changelog, stable or pre-release, rollback, five update policies
- **Status:** version, running state, service, errors, size on disk
- **Front-ends:** command line, terminal, Qt window, local web page, Android
- **Offline:** a bundle folder installs without network
- **Miscellaneous:** ai-utils, libutils, libx and code mode, each change undoable
- **Safe:** commands shown first, root installs only signed or checked files

## Dependencies
> [!CAUTION]
> This project's license does not apply to the content of the dependencies used by `xsuite`.

| Name + Link | Status | Last Update |
| ----------- | ------ | ----------- |
| [libutils](https://github.com/TsukiNi22/libutils) | ![](https://github.com/TsukiNi22/libutils/actions/workflows/dispatch.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libutils) |
| [libx](https://github.com/TsukiNi22/libx) | ![](https://github.com/TsukiNi22/libx/actions/workflows/ci.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libx) |

Build requirements (only needed for the [Quick Setup 1](#quick-setup---1-all)):

| Name | Version | Fedora (`dnf`) | Debian/Ubuntu (`apt`) |
| ---- | ------- | -------------- | --------------------- |
| clang | C++20 | `clang` | `clang` |
| CMake | 3.20+ | `cmake` | `cmake` |
| libutils | 5.0+ | `libutils` | `libutils` |
| libx | 0.7 | `libx libx-ui-dev` | `libx libx-ui-dev` |
| nlohmann json | 3 | `json-devel` | `nlohmann-json3-dev` |
| toml++ | 3 | `tomlplusplus-devel` | `libtomlplusplus-dev` |
| OpenSSL | 3 | `openssl-devel` | `libssl-dev` |
| Qt (window) | 6 | `qt6-qtbase-devel` | `qt6-base-dev` |

`curl` is also needed to run `xsuite`. Miscellaneous also uses `git`, `bash`, `python3` and `claude` when there, and needs an up to date ai-utils. libutils and libx: [my-universe](https://tsukini22.github.io/my-universe/) packages.

## Packages
> [!NOTE]
> `xsuite-pre` is the pre-release.

| File Name | Content |
| --------- | ------- |
| `xsuite` | program, desktop entry, completions |
| `mingw64-xsuite` | program in the MinGW sysroot |
| `xsuite-windows-x64-setup.exe` | Windows setup |
| `xsuite-windows-x64.zip` | Windows program and `install.ps1` |
| `xsuite.apk` | Android application |

## Quick Setup - 1 (all)
> Setup into `/usr/local`

### Clone the repository
```bash
git clone https://github.com/TsukiNi22/xsuite.git
cd xsuite
```

### Build & install
```bash
export BUILD_DIR=build
cmake -S . -B $BUILD_DIR -DCMAKE_BUILD_TYPE=Optimized
sudo cmake --build $BUILD_DIR --target install --parallel $(nproc)
```

`-DXSUITE_GUI=OFF` builds without Qt.

## Quick Setup - 2 (Limited)
> Setup into `/usr`

> [!WARNING]
> Only for fedora-based (rpm), debian-based (deb) and arch-based (pacman) systems.

The script adds the package repository, imports its key, then installs with `--install`.

```bash
curl -fsSL https://raw.githubusercontent.com/TsukiNi22/xsuite/main/setup.sh | bash -s -- --install
```
or with `wget`:
```bash
wget -qO- https://raw.githubusercontent.com/TsukiNi22/xsuite/main/setup.sh | bash -s -- --install
```

| Argument | Effect |
| -------- | ------ |
| `--install` | installs, not only the repository |
| `--pre` | pre-releases |
| `--windows` | `mingw64-` package, rpm and deb |

## Windows and Android
Files of the [latest release](https://github.com/TsukiNi22/xsuite/releases/latest):

- **Android:** install `xsuite.apk`.
- **Windows, setup:** run `xsuite-windows-x64-setup.exe`: Program Files and Start menu, removed from *Add or remove programs*. It needs a folder of its own; only its files are removed.
- **Windows, zip:** check `xsuite-windows-x64.zip` against `SHA256SUMS` (`Get-FileHash`), unzip it, then run in its folder:

```powershell
powershell -ExecutionPolicy Bypass -File install.ps1 -Name xsuite -Shortcuts "xsuite=--gui"
```

> [!NOTE]
> The setup and the program are not signed: SmartScreen warns on the first start (*More info*, then *Run anyway*).

- The hub installs applications for their user only, without administrator rights; its agent is a scheduled task.
- An application installed by its setup is listed and started; update it with its new setup.
- Uninstalling keeps the agent task: remove it first with `schtasks /Delete /F /TN xsuite-agent`.
- Linux only: services (state, errors) and the install with root rights from a bundle (`xsuite root`, which says so).
- The Miscellaneous section needs `bash`, `git` and `python3` on the `PATH`; a missing one is named.

**Cross build from Linux** (Fedora, `mingw64-libx` from the repository of the packages):

```bash
sudo dnf install mingw64-libx json-devel tomlplusplus-devel mingw64-openssl mingw64-qt6-qtbase python3 zip mingw32-nsis
git clone --depth 1 --branch v0.8.0 https://github.com/TsukiNi22/libx.git .libx   # install.ps1, bundle, setup
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/mingw-w64.cmake -DCMAKE_BUILD_TYPE=Optimized
cmake --build build --parallel 2
.libx/ci/scripts/bundle-windows.sh xsuite.exe build/xsuite-windows-x64.zip LICENSE THIRD_PARTY_NOTICES.md .libx/ci/scripts/install.ps1
.libx/ci/scripts/make-setup.sh --name xsuite --icon cmake/windows/xsuite.ico --license LICENSE --shortcut 'xsuite|--gui' --path build/xsuite-windows-x64.zip
```

## Usage
```bash
xsuite                        # terminal interface
xsuite --gui                  # Qt window
xsuite --web                  # local web page
xsuite list                   # applications and installed versions
xsuite install xnote          # install, the commands shown first
xsuite update --all           # update everything installed
xsuite rollback xnote         # back to the previous version
xsuite policy xnote notify    # how its updates happen
xsuite bundle create <folder> # offline bundle of the small applications
xsuite misc                   # ai-utils, libutils, libx, code mode
xsuite misc hide <server>     # MCP server behind code mode
xsuite misc undo <entry>      # reverse a change (entries: misc history)
xsuite --help                 # every command and flag
```

| Policy | Updates |
| ------ | ------- |
| `manual` | when asked (default) |
| `notify` | tells that one is there |
| `scheduled` | at `--at HH:MM` |
| `triggered` | at startup or on close |
| `automatic` | when the application is not running |

An application describes itself in an [xsuite.toml](docs/dev/XSUITE-TOML.md).

## Unit tests
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build --parallel $(nproc)
ctest --test-dir build --output-on-failure
bash android/check.sh   # signature code of the Android application
```

Checks made by hand: [MANUAL-TESTS](docs/dev/MANUAL-TESTS.md).

## Workflows/Release
### Workflows
- `ci.yml`: lint, tests, packages, Windows setup and zip (run on Windows), APK, release, docs.
- `catalog.yml`: builds `catalog/snapshot.json` without network, signs and publishes it.
- `catalog-refresh.yml`: run by hand, reads the repositories into the snapshot.

### Pre-Release (unstable)
Tag `vX.Y.Z-pre`, or `[build]` in a commit title for the packages only.

### Release (stable)
Tag `vX.Y.Z`.

## License
[MIT](LICENSE), [third party notices](THIRD_PARTY_NOTICES.md)
