#!/bin/bash
# check.sh: the tests of the plain Java of the application (signature, keys) on this computer, no Android SDK needed
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
for tool in javac java; do
    command -v "$tool" > /dev/null || { echo "Error: check: $tool is required" >&2; exit 1; }
done

out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
sources="$root/java/dev/tsukini/xsuite"
javac -encoding UTF-8 -d "$out" "$sources/Ed25519.java" "$sources/Keys.java" "$root/check/XsuiteCheck.java"
java -cp "$out" dev.tsukini.xsuite.XsuiteCheck
