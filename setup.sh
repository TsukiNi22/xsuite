#!/bin/bash
# Register the xsuite package repository (signed RPM / DEB / Arch), then install xsuite with --install
set -euo pipefail

BASE_URL="https://tsukini22.github.io/xsuite"
KEY_NAME="RPM-GPG-KEY-tsukini"
NAME="xsuite"
SUDO="sudo"
INSTALL=false
CHANNEL="" # "-pre" with --pre
PREFIX="" # "mingw64-" with --windows

# =========================
# Parse arguments
# =========================
usage() {
    echo "Usage: $0 [--install] [--pre] [--windows] [--no-sudo]"
    echo "  --install   Install $NAME once its repository is registered"
    echo "  --pre       The pre-releases ($NAME-pre) instead of the stable releases"
    echo "  --windows   The MinGW package (cross build for Windows, rpm / deb only)"
    echo "  --no-sudo   Run without sudo (requires the script to be run as root already)"
    exit "${1:-1}"
}

for arg in "$@"; do
    case "$arg" in
        --install) INSTALL=true ;;
        --pre) CHANNEL="-pre" ;;
        --windows) PREFIX="mingw64-" ;;
        --no-sudo) SUDO="" ;;
        -h | --help) usage 0 ;;
        *)
            echo "Error: unknown argument '$arg'" >&2
            usage
            ;;
    esac
done
PACKAGE="$PREFIX$NAME$CHANNEL"

# =========================
# Requirements
# =========================
require() {
    local tool
    for tool in "$@"; do
        if ! command -v "$tool" > /dev/null; then
            echo "Error: '$tool' is required but not installed." >&2
            exit 1
        fi
    done
}

if [[ -z "$SUDO" && "$(id -u)" -ne 0 ]]; then
    echo "Error: --no-sudo requires the script to be run as root." >&2
    exit 1
fi
require curl

# =========================
# Find the os
# =========================
if [[ ! -f /etc/os-release ]]; then
    echo "Error: /etc/os-release not found, cannot detect OS." >&2
    exit 1
fi
. /etc/os-release
OS_ID="${ID:-unknown}"
OS_ID_LIKE="${ID_LIKE:-}"

is_rpm_based() {
    [[ "$OS_ID" =~ ^(fedora|rhel|centos|rocky|almalinux)$ ]] || [[ "$OS_ID_LIKE" =~ (fedora|rhel) ]]
}

is_deb_based() {
    [[ "$OS_ID" =~ ^(debian|ubuntu)$ ]] || [[ "$OS_ID_LIKE" =~ (debian|ubuntu) ]]
}

is_arch_based() {
    [[ "$OS_ID" =~ ^(arch|manjaro|endeavouros|cachyos)$ ]] || [[ "$OS_ID_LIKE" =~ arch ]]
}

# =========================
# Repository
# =========================
add_rpm_repo() {
    require rpm
    $SUDO curl -fsSL -o "/etc/yum.repos.d/$NAME.repo" "$BASE_URL/$NAME.repo"
    $SUDO rpm --import "$BASE_URL/$KEY_NAME"
}

add_deb_repo() {
    require gpg dpkg
    $SUDO install -m 0755 -d /etc/apt/keyrings
    curl -fsSL "$BASE_URL/$KEY_NAME" | gpg --dearmor | $SUDO tee "/etc/apt/keyrings/$NAME.gpg" > /dev/null
    $SUDO chmod a+r "/etc/apt/keyrings/$NAME.gpg"
    echo "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/$NAME.gpg] $BASE_URL/debian stable main" \
        | $SUDO tee "/etc/apt/sources.list.d/$NAME.list" > /dev/null
}

add_arch_repo() {
    require gpg pacman-key
    local conf="${PACMAN_CONF:-/etc/pacman.conf}" key_file key_id
    key_file="$(mktemp)"
    curl -fsSL -o "$key_file" "$BASE_URL/$KEY_NAME"
    key_id="$(gpg --with-colons --import-options show-only --import "$key_file" | awk -F: '/^fpr:/ {print $10; exit}')"
    $SUDO pacman-key --add "$key_file"
    $SUDO pacman-key --lsign-key "$key_id"
    rm -f "$key_file"
    if ! grep -q "^\[$NAME\]" "$conf"; then
        # shellcheck disable=SC2016 # $arch is read by pacman
        printf '\n[%s]\nSigLevel = Required\nServer = %s/arch/$arch\n' "$NAME" "$BASE_URL" | $SUDO tee -a "$conf" > /dev/null
    fi
}

# =========================
# Dispatch
# =========================
if is_rpm_based; then
    add_rpm_repo
    command=(${SUDO:+"$SUDO"} dnf install -y "$PACKAGE")
elif is_deb_based; then
    add_deb_repo
    $SUDO apt-get update
    command=(${SUDO:+"$SUDO"} apt-get install -y "$PACKAGE")
elif is_arch_based; then
    if [[ -n "$PREFIX" ]]; then
        echo "Error: no Windows (mingw64-) packages for Arch based distributions." >&2
        exit 1
    fi
    add_arch_repo
    $SUDO pacman -Sy
    command=(${SUDO:+"$SUDO"} pacman -S --noconfirm "$PACKAGE")
else
    echo "Error: unsupported distribution (ID=$OS_ID, ID_LIKE=$OS_ID_LIKE)." >&2
    echo "Supported: Fedora/RHEL-based (rpm), Debian/Ubuntu-based (deb) and Arch-based (pacman)." >&2
    exit 1
fi

if $INSTALL; then
    "${command[@]}"
    echo "$PACKAGE installed."
else
    echo "Repository of $NAME registered. You can now run: ${command[*]}"
fi
