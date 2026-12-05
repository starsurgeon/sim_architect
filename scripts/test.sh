#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
preset="${1:-gcc12-debug}"
case "$preset" in
  gcc12-debug|gcc12-sanitize) build_type=Debug ;;
  gcc12-release) build_type=Release ;;
  *) printf 'Unbekanntes Preset: %s\n' "$preset" >&2; exit 2 ;;
esac
# Auch transitive Shared-Library-Abhängigkeiten aus Conan müssen beim Testlauf
# auffindbar sein. Eine direkte Nicht-Conan-CMake-Installation braucht dies nicht.
source "build/conan/$build_type/conanrun.sh"
ctest --preset "$preset"
