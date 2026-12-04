#!/usr/bin/env bash
set -euo pipefail
PROJECT_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$PROJECT_ROOT"
# UID/GID werden nur für diesen Projektaufruf gesetzt. Wir ändern keine
# globalen Shellvariablen oder Docker-/WSL-Einstellungen.
export LOCAL_UID="$(id -u)" LOCAL_GID="$(id -g)"
docker compose build backend-dev
docker compose run --rm backend-dev bash scripts/build.sh
docker compose run --rm backend-dev build/gcc12-debug/bin/sim-backend-probe \
    --plugin build/gcc12-debug/plugins/libsim_backend_test.so --polls 5
