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
