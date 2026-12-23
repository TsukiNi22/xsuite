# xsuite: idea

Status: idea validated on 2026-12-23, no code. `(assumed)` = decided by the writer, not yet confirmed.

## Goal
One place to see every xsuite application, install it, update it, launch it and read what changed.

## Users
You on a new or existing machine; anyone discovering one app and wanting the others.

## Shape
A launcher and package manager over independent applications. Their interfaces are not embedded: each app stays
separate, small and releasable alone. One big binary would force a release of everything at every change.

## What exists

| Tool | Strength | Missing |
| ---- | -------- | ------- |
| JetBrains Toolbox | the model: one vendor, all apps | closed, its products only |
| UniGetUI (Windows), GNOME Software | all packages | no suite view, no status |
| Obtainium (Android) | APKs from releases | Android only |
| my-universe + `dnf` / `apt` / `pacman` | signed packages already there | no overview, Linux only |

## Manifest, the contract of every repository
```toml
# xsuite.toml
name = "xtty"
summary = "SSH client and durable terminal sessions"
repo = "https://github.com/TsukiNi22/xtty"
docs = "https://tsukini22.github.io/xtty/docs/"
changelog = "CHANGELOG.md"

[packages]
linux = { universe = "xtty" }
windows = { asset = "xtty-windows-x64-setup.exe" }
android = { asset = "xtty.apk" }

[status]
version = "xtty --version"
service = "xtty.service"
process = "xtty"
```
The catalog is built from these files and signed. The hub runs no free command from it `(assumed: only the fields
above, checked)`.

## Sources

| Platform | Source | Check |
| -------- | ------ | ----- |
| Linux | my-universe through `dnf` / `apt` / `pacman` | repository GPG signature |
| Windows | GitHub release asset | signed `SHA256SUMS` |
| Android | GitHub release APK | signed checksum + Android certificate |
| Source build | clone + build, on request | git tag |

A checksum next to a file proves little if the account is taken.
The catalog and checksums are signed with a key kept out of the repositories.

## Features

| Feature | Milestone |
| ------- | --------- |
| Catalog, installed and latest version, changelog, last commit, links (repo, clone, docs, packages) | M1 |
| Install, update (one or all), remove, launch; TTY | M2 |
| Stable or pre-release per app; rollback to the previous version | M2 |
| Qt window, local web page | M3 |
| Status: running, service state, errors, disk size | M3 |
| Update policy per app: manual, notify, scheduled, triggered by a release, automatic service | M4 |
| Windows installer and Android app | M4 |
| Offline bundle: small apps inside, the others greyed out and installable online | M5 |

## Rights

| Action | Linux | Windows | Android |
| ------ | ----- | ------- | ------- |
| Read status | user | user | user |
| Install / update | `sudo` / `pkexec` per action, command shown | UAC | system prompt each time |

No stored password, no root service. A scheduled or automatic update that needs root relies on an explicit system
rule set up by you, or only notifies `(assumed)`.

## Platforms

| Front-end | Linux | Windows | Android | macOS |
| --------- | :---: | :-----: | :-----: | :---: |
| TTY | first | next | - | not available |
| Qt window | M3 | M4 | - | not available |
| Web (loopback) | M3 | M4 | - | - |
| APK | - | - | M4 | - |

No management of other devices.

## Prerequisites in the other repositories
Release assets differ between apps (observed 2026-12-23).
xmouse has installers on its latest release; xstyle and xdesk have none; no xnote release was found.
The hub needs one convention: `xsuite.toml`, asset names, checksums. libx `ci` can produce them.

## Architecture
```text
include/xsuite/ and src/xsuite/
  catalog/     manifest/, fetch/, verify/, cache/
  source/      universe/, release/, apk/, source_build/
  install/     plan/, apply/, rollback/, helper/
  status/      version/, process/, service/, size/
  update/      policy/, schedule/
  ui/{gui,tty}/
web/  android/  tests/
```
Reused: libx (suite, app, security signatures, ui, web, apk).

## Overlap

| With | Rule |
| ---- | ---- |
| xcluster own update | hand over to it; never restart without your yes |
| xdump | xdump asks xsuite to install xsuite apps |
| my-universe | stays the package source; the hub does not replace it |

## Security
This is the supply chain point of the whole suite.
- One built-in source list; adding another is explicit and shown.
- Signature checked before anything runs; refusal is final.
- Running apps are never killed or restarted without a yes.
- GitHub token only if you give it, read-only, in the system keyring.

## Risks

| Risk | Answer |
| ---- | ------ |
| Signing key lost or stolen | offline copy, rotation planned in the catalog |
| GitHub rate limit (unauthenticated) | cache, one catalog file |
| Rollback not possible for some packages | keep the previous package file |
| Manifests getting out of date | CI check in each repository |

## Decisions

| Round | Decision |
| ----- | -------- |
| 1 | Name `xsuite`; launcher + installer; optional bundled binaries |
| 1 | my-universe + releases; update mode chosen by the user; no other devices |
| 1 | All repositories public, with buttons to repository, clone, docs and packages |

## Open points
- `xsuite` is also a Python library of particle physics on PyPI (unrelated).
- Do the libraries (libutils, libx) appear in the catalog: yes, apart `(assumed)`.
