#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LOCAL_UID="$(id -u)" LOCAL_GID="$(id -g)"
docker compose build backend-dev
docker compose run --rm backend-dev bash scripts/build.sh
docker compose run --rm backend-dev bash scripts/run-probe.sh
