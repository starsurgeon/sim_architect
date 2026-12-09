#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
# Der zweite Compose-Teil wählt die zusätzliche SEN-Buildstufe.
LOCAL_UID="$(id -u)" LOCAL_GID="$(id -g)" \
  docker compose -f compose.yaml -f compose.sen.yaml run --build --rm backend-dev \
  bash scripts/build.sh gcc12-sen-debug
