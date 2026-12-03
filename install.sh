#!/bin/sh
set -eu

cd "$(dirname "$0")"
# Plasma finds widgets in $XDG_DATA_HOME. Use an optimized build if no build type is set.
cmake -S . -B build -DCMAKE_INSTALL_PREFIX="$HOME/.local" \
  -DKDE_INSTALL_DATADIR="${XDG_DATA_HOME:-$HOME/.local/share}" \
  -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-RelWithDebInfo}"
cmake --build build --parallel
cmake --install build

qml_path=$(sed -n 's|/io/github/lucenx9/milkdrop/audio/qmldir$||p' build/install_manifest.txt)
cat <<EOF_HELP

Plasma loads the audio plugin through a directory import inside the widget.
Qt finds the library in the same directory as its qmldir.
Therefore, Plasma does not need an environment change.

For standalone QML applications that use the module URI, set:
  export QML_IMPORT_PATH="$qml_path\${QML_IMPORT_PATH:+:\$QML_IMPORT_PATH}"
EOF_HELP
