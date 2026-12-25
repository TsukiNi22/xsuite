# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

| Scope | Content |
| ----- | ------- |
| `In Progress` | Work that hasn't been completed yet (typically listed under [pre-release]) |
| `Added`       | New features, files, or sections introduced in this release |
| `Removed`     | Existing features, files, or sections that have been deleted |
| `Changed`     | Existing features or sections that were modified (behavior, structure, or content) |
| `Fixed`       | Bugs or issues that have been resolved |

---

## [v1.3.0] - 2026-12-25

### Added
- Windows setup (`xsuite-windows-x64-setup.exe`): Program Files, Start menu, removed from Windows; a folder that
  holds something else is refused and the uninstaller deletes only the files of the setup; the CI installs, runs
  and uninstalls it on Windows before a release
- Windows: an application installed by its setup is listed with its version, and started from its folder or its
  Start menu entry
- Miscellaneous section, apart from the applications: ai-utils (skills, context, system prompts, Claude Code
  plugins), the libutils and libx packages, code mode (registration, MCP servers hidden behind it, tokens saved)
- In the terminal (second tab), the window, the web page and `xsuite misc`
- Each change is shown first then accepted, the files of the user are saved, `xsuite misc undo <entry>` reverses it
- Values of the MCP configurations are never shown nor logged
- Needs a recent ai-utils: the JSON answers of its scripts and of code mode are read, the preview lists the exact
  files; an older clone, or an unknown version, is told "update ai-utils first" and only offers its update

### Changed
- Built on libx 0.8.0: its Windows setup, zip and checks replace the ones of the repository
- A bundle made again in its folder removes the release files it does not hold anymore
- Catalogue: xsynapse added; Windows archives of xdesk, xnote and xstyle declared
- Windows zip: every DLL, the Qt plugins and the licences; its build fails on a missing DLL
- Windows: console in UTF-8, manifest without administrator rights and with long paths
- The libraries moved from the applications to the Miscellaneous section

### Fixed
- The terminal interface did not compile: `empty()` on an optional command
- Windows: the window opens; `--gui` looked for a Linux display and quit
- Build with GCC 16

## [v1.2.0] - 2026-12-23

### Added
- Offline bundle: the signed catalog and the files of the small applications in one folder
  (`xsuite bundle create <folder>`, `--for`, `--apps`, `--limit`), used with `xsuite bundle use <folder>`
  or found beside the executable; `bundle status` and `bundle forget`
- Install and update from the files of the bundle, even once its catalog expired; applications out of the bundle
  are greyed and need the network
- Root side (`xsuite root install` / `restore`): the repository first, else a copy only root writes, checked against
  the catalog signed by the built-in key; an rpm also needs a signature root knows. Needs `xsuite` from a package
- Android application: catalog and APKs taken from its `bundle/` assets
- Packages with shell completions (bash, zsh, fish), desktop entry and icon; `setup.sh` adds the package repository
- CI: tests on Linux and Windows, Windows `.zip` with its installer, signed Android APK in the releases
- HTML documentation (`docs/index.html`, project graph)
- Committed snapshot of the catalog (`catalog/snapshot.json`), refreshed on demand by `xsuite catalog refresh`,
  `catalog/refresh.sh` and the workflow "Catalog refresh"
- State `not released yet`: applications without a published release or package are listed without install button

### Changed
- `xsuite catalog build` needs no network: it dates and publishes the snapshot (`--snapshot`, `--output`,
  `--next-key`); the catalog workflow no longer reads the repositories and runs weekly
- Built on libx 0.7.0, for the build and the CI workflows
- Its shared code replaces the one of xsuite: signed documents, manifests, release checks
- Same for launch, elevation, notifications, browser, server stop and Android widgets
- Same for service states and the systemd timer of the agent
- Release rpm files are signed when the CI has the `GPG_*` secrets
- `install.ps1` checks a downloaded zip: `-Sha256`, else the release `SHA256SUMS`

## [v1.1.0] - 2026-12-23

### Added
- Update policy by application: manual (default), notify, scheduled at a time, at startup or on close,
  automatic when not running (`xsuite policy`, key `o` in the terminal, window, web page)
- Agent run by systemd user units on Linux and a scheduled task on Windows (`xsuite agent run`, `agent watch`),
  set up and removed with the policies; desktop notification of what was done or waits
- Windows: per user installation of the `.zip` of a release, launch, status
- Android application (`android/`): signed catalog, install and update of the APKs, open, remove

## [v1.0.0] - 2026-12-23

### Added
- Qt window (`xsuite --gui`): cards of the applications, filter, channel, details and changelog, log of the changes
- Local web page (`xsuite --web`, `--port`, `--no-open`): same actions, loopback only, one-time link then session cookie
- Status of the installed applications: running, service state, errors of the day, size on disk (`xsuite status`)
- CMake option `XSUITE_GUI` to build without Qt

## [v0.2.0] - 2026-12-23

### Added
- Commands: `install` (package, or `--source` to build the tag), `update` (`--all`), `remove`, `rollback`, `channel`, `launch` (`--detach`)
- Every change is shown with its exact commands before it runs; `--dry-run` only shows them
- Root rights asked per command (sudo askpass, pkexec or sudo), nothing stored
- Terminal interface: install, build, update, remove, roll back, change channel and launch from the keys
- One installation at a time, written in the audit log
- Versions built from the sources are kept side by side in the data folder

## [v0.1.0] - 2026-12-23

### Added
- Terminal interface (`xsuite`): applications and libraries, installed and latest versions, details, links, changelog
- Commands: `list`, `outdated`, `info`, `changelog`, `refresh` (`--json` on the read ones)
- Added catalog sources: `xsuite source list`, `add` (URL and public key, confirmed) and `remove`
- Installed versions read from dnf, apt or pacman, else from `<program> --version`
- Settings file: channel by application, added sources, refresh delay, language, theme
- `xsuite --doctor`

## [v0.0.0] - 2026-12-23

### Added
- Idea document, architecture and roadmap (`docs/dev/`)
- `xsuite.toml` format (`docs/dev/XSUITE-TOML.md`) and its checker: `xsuite manifest check`
- Proposed manifests of the other repositories (`docs/dev/proposed/`)
- Signed catalog: `xsuite catalog build` and `verify`, `catalog/`, scheduled workflow
- CI on the reusable workflows of libx
