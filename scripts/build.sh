#!/usr/bin/env bash
set -euo pipefail
# Immer vom Projektstamm aus arbeiten, unabhängig vom Startverzeichnis.
PROJECT_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$PROJECT_ROOT"
cmake --preset gcc12-debug
cmake --build --preset gcc12-debug --parallel 2
ctest --preset gcc12-debug
