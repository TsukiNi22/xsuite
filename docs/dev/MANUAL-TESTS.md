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
