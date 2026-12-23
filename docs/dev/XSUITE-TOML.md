# xsuite.toml and the catalog

`xsuite.toml` is the file a repository gives at its root to be shown by the hub. The format is the one of
libx `suite` (`x::suite::Manifest`): the same reader checks it in the repository, builds the catalog and
reads the status of the installed application.

## Example

```toml
name = "xtty"
summary = "SSH client and terminal sessions that survive disconnects"
repo = "https://github.com/TsukiNi22/xtty"
docs = "https://tsukini22.github.io/xtty/docs/"
changelog = "CHANGELOG.md"

[packages]
linux = { universe = "xtty" }
windows = { asset = "xtty-windows-x64.zip" }
android = { asset = "xtty.apk" }

[status]
version = "xtty --version"
service = "xtty.service"
process = "xtty"
```

## Keys

| Key | Required | Value |
|-----|----------|-------|
| `name` | yes | lower case letters, digits, `-`, `_` |
| `summary` | yes | one line |
| `repo` | yes | `https` link of this repository |
| `docs` | no | `https` link |
| `changelog` | no | file of the repository |
| `packages.linux.universe` | no | package of [my-universe](https://github.com/TsukiNi22/my-universe) |
| `packages.windows.asset` | no | file of the GitHub release |
| `packages.android.asset` | no | file of the GitHub release |
| `status.version` | no | `"<program> --version"`, the program being `name` or `status.process` |
| `status.service` | no | `"<name>.service"`, a user unit of systemd |
| `status.process` | no | program name of the running application |

Unknown keys are ignored. The hub runs no command of a manifest: `status.version` only names the program it
asks for its version. A library gives no `[status]`. A package or a file is declared once a release really
ships it.

## Names of the release files

| Target | File |
|--------|------|
| Windows archive | `<name>-windows-x64.zip`: the program and its DLLs in one top folder (libx `x-packages`) |
| Android application | `<name>.apk` |
| Linux | packages of my-universe: `<name>` (stable), `<name>-pre` (pre-release) |

What the hub installs from a release:

- Windows: the `.zip` only, per user and without administrator rights, in the data folder of the hub. An
  installer `.exe` of a release is left to its user.
- Android: the `.apk`, checked against the size and sha256 of the signed catalog, then installed by the system
  after its confirmation. The system refuses an update signed by another key.

## Check

```bash
xsuite manifest check              # ./xsuite.toml
xsuite manifest check path/to.toml --json
```

Every problem is listed and the exit code is not 0.

## The catalog

| Part | Where |
|------|-------|
| Repositories | `catalog/sources.toml` |
| Proposed manifests, used while a repository has none | `docs/dev/proposed/<repository>.toml` |
| Snapshot, committed | `catalog/snapshot.json` |
| Refresh of the snapshot (network) | `catalog/refresh.sh`, `.github/workflows/catalog-refresh.yml` |
| Build and signature (no network) | `catalog/build.sh`, `.github/workflows/catalog.yml` |
| Published | `gh-pages` of this repository: `catalog/catalog.json` and `catalog.json.sig` |

The build reads the snapshot only: it needs no network and no repository online. It runs every week, to renew
the expiry, and on each push which changes `catalog/`.

The refresh is started by hand ("Catalog refresh"): manifests, last releases with their checksums and notes,
last commit, versions of my-universe. It commits the snapshot when an application or a version changed.

- A repository which can not be read stays as the snapshot had it.
- Nothing read at all: the snapshot is not written.
- A new release is listed only after a refresh.

An entry whose package (or Windows archive) is not published yet is listed as `not released yet`, without any
install button. The same applies to a package declared in `xsuite.toml` before its release exists.

```bash
xsuite catalog refresh      # repositories -> catalog/snapshot.json
xsuite catalog build        # catalog/snapshot.json -> dist/catalog/catalog.json
```

- A release with a signed `updates.json` (libx `x-release`) gives its own checksums. A wrong signature
  keeps the release listed, with nothing to install from it.
- Else the digests of GitHub are used, covered by the signature of the catalog.
- A manifest must name its own repository.

### Signature

`catalog.json.sig` is the raw Ed25519 signature of `catalog.json`. The private key is the CI secret
`XSUITE_UPDATE_KEY`, the public one is built in the hub (`x::suite::UPDATE_PUBLIC_KEY`). The hub refuses a
catalog that is not signed by a key it knows, or older than the one it already has.

```bash
xsuite catalog verify catalog.json                  # catalog.json.sig beside it
xsuite catalog verify catalog.json --key public.pem
```

### Change of key

1. Set the CI variable `XSUITE_NEXT_KEY` to the new public key (PEM): the catalog announces it, the hubs
   keep it.
2. Once the hubs had time to refresh, replace the secret `XSUITE_UPDATE_KEY` by the new private key and
   release xsuite (and libx) with the new public key.
