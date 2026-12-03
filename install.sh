#!/bin/sh
set -eu

cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build --parallel
cmake --install build

qml_path=$(sed -n 's|/io/github/lucenx9/milkdrop/audio/qmldir$||p' build/install_manifest.txt)
cat <<EOF_HELP

Plasma loads the audio plugin through a directory import inside the widget.
Qt finds the library next to its qmldir, so Plasma needs no environment change.

For standalone QML applications using the module URI, set:
  export QML_IMPORT_PATH="$qml_path\${QML_IMPORT_PATH:+:\$QML_IMPORT_PATH}"
EOF_HELP
