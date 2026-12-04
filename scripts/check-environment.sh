#!/usr/bin/env bash
set -u
# Lesende Diagnose. Dieses Skript installiert nichts und beendet keine Dienste.
printf 'Kernel: '; uname -sr
printf 'Distribution: '; sed -n 's/^PRETTY_NAME=//p' /etc/os-release
if command -v docker >/dev/null 2>&1; then
    docker version --format '{{if .Server}}Engine: {{.Server.Os}} {{.Server.Version}}{{else}}Engine nicht erreichbar{{end}}' || true
    docker compose version || true
else
    printf 'Docker CLI fehlt in dieser WSL-Sitzung. Desktop-WSL-Integration prüfen.\n'
fi
if command -v g++-12 >/dev/null 2>&1; then g++-12 --version | head -n 1; fi
printf 'Projektpfad: %s\n' "$PWD"
