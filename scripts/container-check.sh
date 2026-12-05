#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LOCAL_UID="$(id -u)" LOCAL_GID="$(id -g)"
docker compose build backend-dev
docker compose run --rm backend-dev bash scripts/build.sh
docker compose run --rm backend-dev bash -lc \
  'source build/conan/Debug/conanrun.sh && build/gcc12-debug/bin/sim-backend-probe --plugin build/gcc12-debug/plugins/libsim_backend_test.so'
