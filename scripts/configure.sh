#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
preset="${1:-gcc12-debug}"
provider=installed
case "$preset" in
  gcc12-debug|gcc12-sanitize|gcc12-sen-debug|gcc12-qml-debug|gcc12-sen-qml-debug) build_type=Debug ;;
  gcc12-release) build_type=Release ;;
  gcc12-conan-debug|gcc12-conan-sanitize) provider=conan; build_type=Debug ;;
  gcc12-conan-release) provider=conan; build_type=Release ;;
  *) printf 'Unbekanntes Preset: %s\n' "$preset" >&2; exit 2 ;;
esac
if [[ "$preset" == gcc12-sen-* ]] && [[ -z "${SIM_SEN_PREFIX:-}" ]]; then
  printf 'SEN-SDK fehlt: development-sen bauen und SIM_SEN_PREFIX setzen.\n' >&2
  exit 2
fi
if [[ "$provider" == conan ]]; then
  # --build=missing setzt ein vorhandenes Rezept voraus. Dieser Weg bleibt
  # ausdrücklich für ein Remote mit eurem qt/6.11.2-Rezept vorgesehen.
  env -u SIM_QT_PREFIX -u CMAKE_PREFIX_PATH conan install . --output-folder "build/conan/$build_type" \
    --profile:host conan/profiles/gcc12 --profile:build conan/profiles/gcc12 \
    --settings:host "build_type=$build_type" --settings:build build_type=Release \
    --build=missing
fi
# Alte Conan-Caches dürfen nicht unbemerkt in den SDK-Build hineinwirken.
# --fresh betrifft nur den vom ausgewählten Preset bestimmten CMake-Buildordner.
stamp="build/$preset/.sim-qt-provider"
tag="$provider:${SIM_QT_PREFIX:-default-search}"
if [[ "$preset" == gcc12-sen-* ]]; then
  tag="$tag:sen:${SIM_SEN_PREFIX}"
fi
fresh=()
if [[ -f "build/$preset/CMakeCache.txt" ]] && \
   { [[ ! -f "$stamp" ]] || [[ "$(cat "$stamp")" != "$tag" ]]; }; then
  fresh=(--fresh)
fi
cmake "${fresh[@]}" --preset "$preset"
printf '%s\n' "$tag" > "$stamp"
# clangd bekommt die echte Datenbank des gewählten Presets an einem festen
# Editorpfad. Die getrennten CMake-/Ninja-Buildverzeichnisse bleiben getrennt.
mkdir -p build/ide
cp "build/$preset/compile_commands.json" build/ide/compile_commands.json
