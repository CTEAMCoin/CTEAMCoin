#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
INSTALLER="$ROOT/share/setup.nsi.in"

require() {
    grep -Fq -- "$1" "$2" || { echo "Missing installer safeguard: $1" >&2; exit 1; }
}

require 'Unicode true' "$INSTALLER"
require 'SetRegView 64' <(sed -n '/^Function un.onInit$/,/^FunctionEnd$/p' "$INSTALLER")
require 'UninstallString '\''"$INSTDIR\uninstall.exe"'\''' "$INSTALLER"
require 'fresh data directory' "$INSTALLER"
require 'https://github.com/CTEAMCoin/CTEAMCoin' "$ROOT/configure.ac"
require 'cteam-qt.exe -choosedatadir' "$ROOT/doc/README_windows.txt"

if grep -Eq '1776(CASH|\$)|PIVX|pivx-qt' "$INSTALLER" "$ROOT/doc/README_windows.txt" ||
   grep -Eq '(Delete|RMDir).*\$APPDATA\\CTEAM([\\"[:space:]]|$)' "$INSTALLER" ||
   grep -Fq 'echo error: could not build' "$ROOT/Makefile.am" ||
   grep -Fq 'installer_found=$(ls -t' "$ROOT/scripts/build_all.sh"; then
    echo "Unsafe or obsolete Windows installer configuration" >&2
    exit 1
fi

echo 'Windows installer safeguards: OK'
