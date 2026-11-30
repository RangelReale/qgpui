#!/bin/sh
# Installs the Qt that the macos preset builds against, with aqtinstall (run through uv's uvx),
# into $QT_ROOT, or .qt/ in the repository when QT_ROOT is not set. Does nothing when that Qt is
# already there. The Qt version is pinned here, in setup.ps1 and in CMakePresets.json: change all
# three together. On Windows, run setup.ps1 instead.
set -eu

QT_VERSION=6.10.3

case "$(uname -s)" in
    Darwin) host=mac arch=clang_64 subdir=macos ;;
    *)
        echo "QGPUI has build presets only for Windows (scripts/setup.ps1) and macOS." >&2
        exit 1
        ;;
esac

repo=$(cd "$(dirname "$0")/.." && pwd)
root=${QT_ROOT:-$repo/.qt}
qt=$root/$QT_VERSION/$subdir

if [ -x "$qt/bin/qmake" ]; then
    echo "Qt $QT_VERSION is already in $qt."
    exit 0
fi

if ! command -v uvx > /dev/null 2>&1; then
    echo "uvx was not found. Install uv (https://docs.astral.sh/uv/) and run this again." >&2
    exit 1
fi

echo "Installing Qt $QT_VERSION ($arch) into $root"
uvx --from aqtinstall aqt install-qt "$host" desktop "$QT_VERSION" "$arch" --outputdir "$root"
