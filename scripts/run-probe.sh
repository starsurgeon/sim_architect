#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
preset="${1:-gcc12-debug}"
case "$preset" in
  gcc12-debug|gcc12-release|gcc12-sanitize) ;;
  gcc12-conan-debug|gcc12-conan-sanitize) source build/conan/Debug/conanrun.sh ;;
  gcc12-conan-release) source build/conan/Release/conanrun.sh ;;
  *) printf 'Unbekanntes Preset: %s\n' "$preset" >&2; exit 2 ;;
esac
"build/$preset/bin/sim-backend-probe" --plugin "build/$preset/plugins/libsim_backend_test.so"
