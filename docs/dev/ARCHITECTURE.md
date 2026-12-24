# Architecture

Rules: [common architecture of xsuite](https://github.com/TsukiNi22/libx/blob/main/docs/dev/ARCHITECTURE.md).

```text
xsuite/
├── include/xsuite/ · src/xsuite/ · tests/
│   ├── core/                 no interface
│   │   ├── catalog/          manifests, fetch, cache
│   │   ├── source/           universe, release, APK, source build
│   │   ├── install/          plan, apply, rollback
│   │   ├── status/           installed version, process, service, size
│   │   ├── policy/           manual, notify, scheduled, triggered, automatic
│   │   └── misc/             ai-utils and code mode (their JSON answers), libraries, history of the changes
│   ├── platform/             linux/, windows/: package manager, scheduler, runtime, root; setups of Windows
│   └── ui/
│       ├── tty/
│       └── gui/              Qt window
├── web/                      local page
├── android/                  catalog and APK installs
├── catalog/                  signed catalog and its build script
├── cmake/                    toolchain/ (MinGW), linux/ (desktop entry, icon), windows/ (manifest), scripts/
├── packaging/windows/        NSIS setup
└── scripts/                  Windows bundle and its smoke test
```

| Replaced by libx | In xsuite |
| ---------------- | --------- |
| `suite` (manifest, status, update) | parsing and checks of `catalog/`, `status/` |
| `security` | signature verification |
| `app` (privilege, process, open, notify, service, settings) | installs as root, launches, agent, manifests |
| `net`, `web`, `ui`, `apk` shell, `term` | front-ends |
