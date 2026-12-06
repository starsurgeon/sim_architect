#!/usr/bin/env python3
"""Installiert die festgelegten KDevelop-Qt-Printer ohne vollständige IDE."""
import argparse
import ast
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import sys
import urllib.request

REPOSITORY = "https://github.com/KDE/kdevelop"


def relative_path(value):
    path = PurePosixPath(value)
    if path.is_absolute() or ".." in path.parts or not path.parts or "\\" in value:
        raise ValueError("Ungültiger relativer Printer-Pfad: " + value)
    return path


def install(destination, manifest_path):
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    revision = manifest["revision"]
    if manifest["repository"] != REPOSITORY or re.fullmatch(r"[0-9a-f]{40}", revision) is None:
        raise ValueError("Unbekannte Printer-Quelle oder ungültiger Commit")
    destination = destination.resolve()
    destination.mkdir(parents=True, exist_ok=True)
    for name, entry in manifest["files"].items():
        target = destination / str(relative_path(name))
        if not target.resolve().is_relative_to(destination):
            raise ValueError("Printer-Ziel verlässt das Installationsverzeichnis")
        digest = entry["sha256"]
        if re.fullmatch(r"[0-9a-f]{64}", digest) is None:
            raise ValueError("Ungültige SHA-256 für " + name)
        if target.is_file() and hashlib.sha256(target.read_bytes()).hexdigest() == digest:
            continue
        source = relative_path(entry["source"])
        url = "https://raw.githubusercontent.com/KDE/kdevelop/" + revision + "/" + str(source)
        with urllib.request.urlopen(url, timeout=30) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != digest:
            raise RuntimeError("Printer-Prüfsumme stimmt nicht: " + name)
        if name.endswith(".py"):
            # Syntax muss auch unter Debians Python 3.11 verständlich sein.
            ast.parse(data, filename=name, feature_version=(3, 11))
        target.parent.mkdir(parents=True, exist_ok=True)
        temporary = target.with_name(target.name + ".part")
        if temporary.is_symlink():
            raise ValueError("Unerwarteter symbolischer Link im Printer-Cache")
        temporary.write_bytes(data)
        temporary.replace(target)
    (destination / "SOURCE.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print("Qt-GDB-Printer installiert: " + str(destination) + " (" + revision[:12] + ")")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--destination", type=Path, default=Path(__file__).resolve().parents[2] / "build/debugger/qt-printers")
    parser.add_argument("--manifest", type=Path, default=Path(__file__).with_name("qt-printers.lock.json"))
    args = parser.parse_args()
    install(args.destination, args.manifest)


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError) as error:
        print("Printer-Installation fehlgeschlagen: " + str(error), file=sys.stderr)
        raise SystemExit(1)
