#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
preset="${1:-gcc12-debug}"
bash scripts/configure.sh "$preset"
cmake --build --preset "$preset"
bash scripts/test.sh "$preset"
