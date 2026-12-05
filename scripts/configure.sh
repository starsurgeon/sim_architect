#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
preset="${1:-gcc12-debug}"
case "$preset" in
  gcc12-debug|gcc12-sanitize) build_type=Debug ;;
  gcc12-release) build_type=Release ;;
  *) printf 'Unbekanntes Preset: %s\n' "$preset" >&2; exit 2 ;;
esac
# Remotes und Zugangsdaten gehören in die persönliche Conan-Konfiguration.
# --build=missing erlaubt einen lokalen Paketbuild, falls noch kein Binary passt.
conan install . --output-folder "build/conan/$build_type" \
  --profile:host conan/profiles/gcc12 --profile:build conan/profiles/gcc12 \
  --settings:host "build_type=$build_type" --settings:build build_type=Release \
  --build=missing
cmake --preset "$preset"
