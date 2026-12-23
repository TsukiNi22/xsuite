#!/bin/bash
# build.sh <xsuite program> <output folder>: catalog.json of the sources of this folder and, with the key,
# catalog.json.sig (Ed25519, raw). The private key (PEM) comes from XSUITE_UPDATE_KEY, the public one of the
# next key, when a rotation is planned, from XSUITE_NEXT_KEY. Without a key, nothing is signed
set -euo pipefail

xsuite="${1:?xsuite program}"
output="${2:?output folder}"
root="$(cd "$(dirname "$0")/.." && pwd)"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

options=(--sources "$root/catalog/sources.toml" --fallback "$root/docs/dev/proposed" --output "$output")
if [[ -n "${XSUITE_NEXT_KEY:-}" ]]; then
    printf '%s\n' "$XSUITE_NEXT_KEY" > "$work/next-key.pem"
    options+=(--next-key "$work/next-key.pem")
fi

rm -f "$output/catalog.json" "$output/catalog.json.sig"
"$xsuite" catalog build "${options[@]}"

if [[ -z "${XSUITE_UPDATE_KEY:-}" ]]; then
    echo "::warning title=Catalog::no XSUITE_UPDATE_KEY secret: the catalog is not signed"
    exit 0
fi

# openssl reads the key from a file, removed with the folder
(umask 077 && printf '%s\n' "$XSUITE_UPDATE_KEY" > "$work/key.pem")
openssl pkeyutl -sign -rawin -inkey "$work/key.pem" -in "$output/catalog.json" -out "$output/catalog.json.sig"

# A wrong secret would publish a catalog every hub refuses
if ! "$xsuite" catalog verify "$output/catalog.json"; then
    rm -f "$output/catalog.json.sig"
    echo "::error title=Catalog::XSUITE_UPDATE_KEY is not the private key of the hub" >&2
    exit 1
fi
