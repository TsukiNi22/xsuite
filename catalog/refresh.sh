#!/bin/bash
# refresh.sh <xsuite program>: reads the repositories of sources.toml into snapshot.json, the only step
# of the catalog which needs the network. XSUITE_GITHUB_TOKEN (or GITHUB_TOKEN) raises the limit of the
# GitHub API. The snapshot is committed: build.sh makes the catalog from it
set -euo pipefail

xsuite="${1:?xsuite program}"
root="$(cd "$(dirname "$0")/.." && pwd)"

"$xsuite" catalog refresh --sources "$root/catalog/sources.toml" --fallback "$root/docs/dev/proposed" \
    --snapshot "$root/catalog/snapshot.json"
