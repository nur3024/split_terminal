#!/bin/bash
# Build and install split_terminal for the current user. No root needed.
#   ./install.sh                  build and install
#   ./install.sh --copy-settings  also copy font, theme and profiles from Ptyxis
#   ./install.sh --uninstall      remove the installed files
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"

prefix="$HOME/.local/opt/ptyxis-split"
data="${XDG_DATA_HOME:-$HOME/.local/share}"
build=_build

case "${1:-}" in
  ""|--copy-settings) ;;
  --uninstall)
    if [ ! -f "$build/meson-logs/install-log.txt" ]; then
      echo "No install record in $build. Run ./install.sh once, then uninstall." >&2
      exit 1
    fi
    ninja -C "$build" uninstall
    glib-compile-schemas "$data/glib-2.0/schemas"
    echo "Removed. Your settings are still in dconf; to delete them too:"
    echo "  dconf reset -f /org/gnome/PtyxisSplit/"
    exit 0 ;;
  *) sed -n '2,5s/^# \{0,1\}//p' "$0"; exit 2 ;;
esac

missing=()
for tool in meson ninja pkg-config; do
  command -v "$tool" >/dev/null || missing+=("$tool")
done
if [ ${#missing[@]} -gt 0 ]; then
  echo "Missing tools: ${missing[*]}. See 'Install' in README.md." >&2
  exit 1
fi

[ -f "$build/build.ninja" ] || meson setup "$build" --buildtype=release \
  --prefix="$prefix" --datadir="$data" \
  --localedir="$prefix/share/locale" --mandir="$prefix/share/man"
ninja -C "$build" install

if [ "${1:-}" = --copy-settings ]; then
  dconf dump /org/gnome/Ptyxis/ | dconf load /org/gnome/PtyxisSplit/
  echo "Copied settings from Ptyxis."
fi
echo "Done. Open 'split_terminal' from your app menu, or run $prefix/bin/ptyxis"
