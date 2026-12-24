#!/usr/bin/env bash
#
# Edition:
##  24/12/2026 by Tsukini
#
# File Name:
##  bundle_windows.sh
#
# File Description:
##  Cross compile xsuite.exe (MinGW-w64), pack it with every dll it needs (stripped) and their licences:
##  dist/xsuite-windows-x64.zip, and with --installer the setup: dist/xsuite-windows-x64-setup.exe (NSIS, LZMA)
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SYSROOT="${MINGW_SYSROOT:-/usr/x86_64-w64-mingw32/sys-root/mingw}"
BUILD="$ROOT/build-windows"
DIST="$ROOT/dist/xsuite-windows-x64"
ZIP="$ROOT/dist/xsuite-windows-x64.zip"
SETUP="$ROOT/dist/xsuite-windows-x64-setup.exe"
OBJDUMP="${OBJDUMP:-x86_64-w64-mingw32-objdump}"
STRIP="${STRIP:-x86_64-w64-mingw32-strip}"
MAKENSIS="${MAKENSIS:-makensis}"                               # (mingw32-nsis)
INSTALL_PS1="${INSTALL_PS1:-$ROOT/.libx/ci/scripts/install.ps1}" # installer of the zip, from a checkout of libx
BUILD_EXE=1
INSTALLER=0

usage() {
    echo "Usage: scripts/bundle_windows.sh [--no-build] [--installer]"
    echo "  --no-build   pack the xsuite.exe already built at the root"
    echo "  --installer  also build the setup (NSIS: mingw32-nsis, MAKENSIS=<command> for another makensis)"
    echo "  INSTALL_PS1=<file>  ci/scripts/install.ps1 of libx, shipped in the zip (default: the one in .libx)"
    exit "${1:-1}"
}

for arg in "$@"; do
    case "$arg" in
        --no-build) BUILD_EXE=0 ;;
        --installer) INSTALLER=1 ;;
        -h|--help) usage 0 ;;
        *) echo "Error: unknown argument '$arg'" >&2; usage ;;
    esac
done

die() {
    echo "bundle_windows: $*" >&2
    exit 1
}

[[ -d "$SYSROOT/bin" ]] || die "MinGW sysroot not found ($SYSROOT)"
[[ -f "$SYSROOT/lib/qt6/plugins/platforms/qwindows.dll" ]] || die "Qt 6 for MinGW missing (mingw64-qt6-qtbase)"
[[ -f "$INSTALL_PS1" ]] || die "install.ps1 of libx not found ($INSTALL_PS1): set INSTALL_PS1"
for tool in "$OBJDUMP" "$STRIP" zip rpm; do
    command -v "$tool" > /dev/null || die "$tool missing"
done
if [[ "$INSTALLER" -eq 1 ]]; then
    command -v "${MAKENSIS%% *}" > /dev/null || die "makensis missing (mingw32-nsis)"
fi

# Build
if [[ "$BUILD_EXE" -eq 1 ]]; then
    cmake -S "$ROOT" -B "$BUILD" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchain/mingw-w64.cmake" -DCMAKE_BUILD_TYPE=Optimized
    cmake --build "$BUILD" --target xsuite --parallel "$(nproc)"
fi
[[ -f "$ROOT/xsuite.exe" ]] || die "xsuite.exe not built"

# The exe, the Qt plugins it loads at run time, then every dll they import (recursively, from the sysroot)
rm -rf "$DIST"
mkdir -p "$DIST/platforms"
cp "$ROOT/xsuite.exe" "$DIST/"
QT_PLUGINS="$SYSROOT/lib/qt6/plugins"
cp "$QT_PLUGINS/platforms/qwindows.dll" "$DIST/platforms/"
# The optional ones: taken when their package is there
for plugin in tls/qopensslbackend styles/qmodernwindowsstyle imageformats/qico imageformats/qsvg iconengines/qsvgicon; do
    if [[ -f "$QT_PLUGINS/$plugin.dll" ]]; then
        mkdir -p "$DIST/${plugin%/*}"
        cp "$QT_PLUGINS/$plugin.dll" "$DIST/$plugin.dll"
    fi
done
# OpenSSL is loaded at run time by the tls plugin (not imported)
if [[ -f "$DIST/tls/qopensslbackend.dll" ]]; then
    cp "$SYSROOT"/bin/libssl-*.dll "$SYSROOT"/bin/libcrypto-*.dll "$DIST/"
fi

# A dll of Windows: an api set, or one MinGW-w64 has an import library for
system_dll() {
    local name="${1,,}"
    [[ "$name" == api-ms-* || "$name" == ext-ms-* || -f "$SYSROOT/lib/lib${name%.*}.a" ]]
}

declare -A seen=()
queue=("$DIST"/*.exe "$DIST"/*/*.dll) # every plugin, whatever it imports
for dll in "$DIST"/*.dll; do
    [[ -f "$dll" ]] && queue+=("$dll")
done
while [[ ${#queue[@]} -gt 0 ]]; do
    file="${queue[0]}"
    queue=("${queue[@]:1}")
    imports="$("$OBJDUMP" -p "$file" | sed -n 's/^\s*DLL Name: //p')" || die "$OBJDUMP failed on $file"
    for dll in $imports; do
        [[ -n "${seen[$dll]:-}" ]] && continue
        seen[$dll]=1
        if [[ -f "$SYSROOT/bin/$dll" ]]; then
            cp "$SYSROOT/bin/$dll" "$DIST/"
            queue+=("$DIST/$dll")
        elif ! system_dll "$dll"; then
            die "unresolved dll: $dll (imported by ${file#"$DIST"/}), not in $SYSROOT/bin nor a dll of Windows"
        fi
    done
done

# Licences of what is shipped: every package owning a shipped dll, with its licence texts
mkdir -p "$DIST/licenses"
declare -A packages=()
while IFS= read -r dll; do
    origin="$(find "$SYSROOT/bin" "$SYSROOT/lib/qt6/plugins" -name "$dll" -print -quit)"
    package="$(rpm -qf --qf '%{NAME}' "$origin")" || die "no package owns $dll: licence unknown"
    packages[$package]=1
done < <(find "$DIST" -name '*.dll' -printf '%f\n')
for package in "${!packages[@]}"; do
    rpm -q --qf '%{NAME} %{VERSION}: %{LICENSE} (%{URL})\n' "$package" >> "$DIST/licenses/THIRD_PARTY.txt"
    # A MinGW package without a licence file (openssl, zlib): the text of the native one is the same
    texts=""
    for owner in "$package" "${package#mingw64-}-libs" "${package#mingw64-}"; do
        if found="$(rpm -qL "$owner" 2> /dev/null)" && [[ -n "$found" ]]; then
            texts="$found"
            break
        fi
    done
    while IFS= read -r text; do
        if [[ -f "$text" ]]; then
            mkdir -p "$DIST/licenses/$package"
            cp "$text" "$DIST/licenses/$package/"
        fi
    done <<< "$texts"
done
sort -o "$DIST/licenses/THIRD_PARTY.txt" "$DIST/licenses/THIRD_PARTY.txt"
cp "$INSTALL_PS1" "$ROOT/LICENSE" "$ROOT/THIRD_PARTY_NOTICES.md" "$DIST/"
printf '[Paths]\nPlugins = .\n' > "$DIST/qt.conf"

# No debug symbols in what is shipped
find "$DIST" \( -name "*.dll" -o -name "*.exe" \) -exec "$STRIP" --strip-unneeded {} +

# The hub unpacks this zip too: its files are under one folder, stripped at the unpacking
(cd "$ROOT/dist" && rm -f "$ZIP" && zip -qr "$ZIP" xsuite-windows-x64)
echo "bundle_windows: $ZIP ($(du -h "$ZIP" | cut -f1))"

# One NSIS line by path read, relative to the folder of the program
nsis_lines() {
    # shellcheck disable=SC2016 # the $ of NSIS, as written
    sed 's/\$/$$/g; s|/|\\|g; s/.*/'"$1"' "$INSTDIR\\&"/'
}

# Installer: the same files, LZMA solid
if [[ "$INSTALLER" -eq 1 ]]; then
    # shellcheck disable=SC2016 # ${TARGET} of CMake, as written
    VERSION="$(sed -n 's/^project(${TARGET} VERSION \([0-9.]*\) .*/\1/p' "$ROOT/CMakeLists.txt")"
    [[ -n "$VERSION" ]] || die "version not found in CMakeLists.txt"
    # What the uninstaller deletes: these files then their folders once empty, deepest first
    FILES="$ROOT/dist/xsuite-windows-x64-files.nsh"
    {
        (cd "$DIST" && find . -type f -printf '%P\n' | sort) | nsis_lines Delete
        (cd "$DIST" && find . -mindepth 1 -depth -type d -printf '%P\n') | nsis_lines RMDir
    } > "$FILES"
    # shellcheck disable=SC2086 # MAKENSIS may be a command with its arguments (a wrapper)
    $MAKENSIS -V2 -DVERSION="$VERSION" -DSOURCE="$DIST" -DFILES="$FILES" -DOUTFILE="$SETUP" "$ROOT/packaging/windows/xsuite.nsi"
    echo "bundle_windows: $SETUP ($(du -h "$SETUP" | cut -f1))"
fi
