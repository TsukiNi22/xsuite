# Manual tests
What the unit tests can't check: a real computer and its package manager.
Run them on a test computer or a virtual machine.

## Install, update, remove
| # | Do | Expected |
|---|---|---|
| 1 | `xsuite install <app>` on Fedora, on Debian or Ubuntu, on Arch | commands shown, rights asked, app installed |
| 2 | Refuse the rights window | "the rights were refused", nothing changed |
| 3 | `xsuite update <app>` with an older version installed | new version; the old package kept (dnf) |
| 4 | `xsuite rollback <app>` after it | previous version back |
| 5 | `xsuite channel <app> pre` then `update` | `<app>-pre` replaces `<app>` |
| 6 | `xsuite install <app> --source`, then `launch`, then `remove` | built, started, its folders gone |
| 7 | `xsuite launch <app>` and `--detach` | attached keeps the terminal, detached gives it back |
| 8 | TTY: keys `i`, `u`, `d`, then accept and refuse | the screen leaves for the commands then comes back |

## Window and web page
| # | Do | Expected |
|---|---|---|
| 9 | `xsuite --gui`: install, update, remove an app | commands shown first, rights asked in a window, log filled |
| 10 | Close the window during an installation | the window leaves, the process ends after the installation |
| 11 | Window in light, dark and system theme, keyboard only (Tab, Ctrl+F) | readable, focus visible, choice kept on the next start |
| 12 | `xsuite --web`: browser opens, then open the printed link a second time | page shown; second time refused |
| 13 | `xsuite --web`, install an app from the page, then Ctrl+C in the terminal | rights asked on the computer; server waits for the change |
| 14 | `xsuite status` with an app running, a failed service and an app not installed | running, failed, not installed told apart |

## Update policies
| # | Do | Expected |
|---|---|---|
| 15 | `xsuite policy <app> notify`, install an older version first, then `systemctl --user start xsuite-agent` | notification, nothing installed; `list-timers` shows `xsuite-agent` |
| 16 | `policy <app> automatic` with the app running, then close it | updated after the close only |
| 17 | `policy <app> scheduled --at HH:MM` a few minutes ahead, on a computer without `sudo -n` | notification only, no password asked |
| 18 | Set every application back to `manual` | units and timer gone |

## Windows
| # | Do | Expected |
|---|---|---|
| 19 | `xsuite install <app>` then `launch`, `update`, `rollback`, `remove` as a standard user | no UAC, files only in the data folder |
| 20 | `policy <app> automatic`, then Task Scheduler | one task of xsuite; gone when every policy is manual |
| 21 | Application and user names with spaces and accents | install and launch work |
| 56 | Run `xsuite-windows-x64-setup.exe` by hand | SmartScreen warns, rights asked, Start menu entry opens the window; a folder holding a file is refused, its default comes back on an update |
| 57 | With an application installed by its setup: `list`, then open it from the window and with `launch` | version of "Add or remove programs", its window, then its program in the terminal |
| 58 | `list` and `show xsuite` in the Windows terminal with a language using accents | texts readable |

## Android
| # | Do | Expected |
|---|---|---|
| 22 | `bash android/check.sh` | `check: ok` |
| 23 | Build the APK with the libx shell, start it | list of the catalog in light and dark theme |
| 24 | Install an app, open it, update it, remove it | each confirmed by the system |
| 25 | Start without network, and with an expired catalog | kept list shown; only removal when expired |

## Offline bundle
| # | Do | Expected |
|---|---|---|
| 26 | `xsuite bundle create <usb>`, copy it to a computer without network, run the command of its `README.txt` | xsuite installed from the folder |
| 27 | There: `xsuite bundle use <usb>`, `xsuite install <app>` for an app inside, then one greyed | first installed, second refused for lack of network |
| 28 | Change one byte of a file of the bundle, then install its app (no repository for it) | refused by the root side on its copy, nothing installed |
| 29 | APK built with `android/assets/bundle/`, phone in flight mode | apps of the bundle installable, the others greyed |
| 30 | Fedora, without network: install from a bundle holding a signed rpm, then an unsigned one | first installed; second refused: "is not signed" |
| 31 | With network: install from a bundle an app published in my-universe | installed from the repository |
| 32 | Watch `/var/cache` during 30, as a plain user | `xsuite-root.*` cannot be listed; gone afterwards |
| 33 | Roll back an app whose version left the repository, its rpm kept | kept file installed from the private copy |

## Release
| # | Do | Expected |
|---|---|---|
| 39 | Tag a release with the `GPG_*` secrets, download its rpm, `rpm --checksig` | signed by the key of my-universe |
| 34 | Run xsuite from a build folder, install from a bundle | refused: needs the xsuite of a package; no password asked |
| 35 | `xsuite root install …` as a plain user | refused without the rights |

## Packaging and release
| # | Do | Expected |
|---|---|---|
| 36 | Install the package, open a new shell, type `xsuite ` then Tab (bash, zsh, fish) | commands completed |
| 37 | Application menu of the desktop | xsuite with its icon, opens the window |
| 38 | Windows: unzip, run `install.ps1` as in the README, then `-Uninstall` | window from the Start menu, then gone |
| 39 | `setup.sh --install` on a Fedora, a Debian and an Arch machine | repository added, key accepted, installed |
| 40 | Release tag with the Android keystore secrets, install the APK over the previous one | update accepted |

## Catalog
| # | Do | Expected |
|---|---|---|
| 41 | After the first push, run the workflow "Catalog refresh" | snapshot committed, catalog published with the releases |
| 42 | `xsuite catalog refresh` without network | error, `catalog/snapshot.json` unchanged |
| 43 | `bash catalog/build.sh ./xsuite dist/catalog` without network | `dist/catalog/catalog.json` written |
| 44 | An app without release: `list`, TTY, window, web page, phone | "not released yet", no install button |

## Miscellaneous
Use a test account: these change the configuration of Claude Code.

| # | Do | Expected |
|---|---|---|
| 45 | `xsuite misc` without ai-utils, `python3` nor `claude` | what is missing is said, no crash |
| 46 | Install ai-utils, then one skill, then remove it (TTY, window, web page, CLI) | commands shown first, skill there then gone |
| 47 | Install the context, then `misc undo` of it | your own `CLAUDE.md` and settings back as before |
| 48 | Install a plugin of ai-utils | `claude plugin list` shows it |
| 49 | Install code mode, hide an MCP server with a token in its configuration | server gone from Claude Code, token never on screen nor in the log |
| 50 | `misc show <server>`, then `misc hide` and `misc undo` | the configuration is back as before |
| 51 | `misc hide` with Claude Code open | said or done, no configuration lost |
| 52 | `misc install libx libx-dev` on Fedora, Debian, Arch, Windows | installed, or "No package" said |
| 53 | `misc gain` after using code mode | tokens saved per server |
| 54 | `xsuite misc` with an ai-utils clone older than its JSON answers, then update it | "update ai-utils first", only the update; everything back after |
| 55 | Preview of installing then removing a skill and the context | files listed match what changes, saved then put back by `misc undo` |
