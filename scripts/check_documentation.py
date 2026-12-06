#!/usr/bin/env python3
"""Prüft lokale Dokumentationslinks, aktuelle Namen und die Export-Quellen."""
import hashlib
import json
from pathlib import Path
import re
import sys
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parents[1]
ARCHITECTURE = ROOT / "docs/architecture"


def digest(path):
    # Textdateien bleiben auch nach einem Checkout mit anderen Zeilenenden
    # identisch. Das PDF wird als Binärartefakt geprüft.
    data = path.read_bytes() if path.suffix == ".pdf" else path.read_text(encoding="utf-8").encode("utf-8")
    return hashlib.sha256(data).hexdigest()


def check():
    errors = []
    documents = [ROOT / "README.md", ROOT / "VALIDATION.md"] + sorted((ROOT / "docs").rglob("*.md"))
    links = 0
    for path in documents:
        text = path.read_text(encoding="utf-8")
        for target in re.findall(r"!?\[[^]]*\]\(([^)]+)\)", text):
            if target.startswith(("https://", "http://", "#")):
                continue
            destination = (path.parent / unquote(target.split("#")[0])).resolve()
            if not destination.is_file():
                errors.append(str(path.relative_to(ROOT)) + ": fehlendes Linkziel " + target)
            links += 1
    for directory in ["docs", "libs", "plugins", "tools", "tests", "scripts"]:
        for path in (ROOT / directory).rglob("*"):
            if path.suffix not in {".md", ".txt", ".puml", ".hpp", ".cpp"}:
                continue
            if path.name == "MIGRATION-0.3.md":
                continue
            if re.search(r"BackendRuntime|\bMailbox(?:en)?\b|Fassad(?:e|en-Thread)",
                         path.read_text(encoding="utf-8"), flags=re.IGNORECASE):
                errors.append(str(path.relative_to(ROOT)) + ": veraltete Benennung außerhalb der Migration")
    manifest = json.loads((ARCHITECTURE / "document-build.json").read_text(encoding="utf-8"))
    for name, expected in manifest["inputs"].items():
        path = ROOT / name
        if not path.is_file() or digest(path) != expected:
            errors.append("Exportquelle geändert: " + name)
    for name, expected in manifest["outputs"].items():
        path = ARCHITECTURE / name
        if not path.is_file() or digest(path) != expected:
            errors.append("Export fehlt oder wurde verändert: " + name)
    index = json.loads((ARCHITECTURE / "diagrams/index.json").read_text(encoding="utf-8"))
    for diagram in index:
        if diagram["status"] not in {"planned", "implemented"}:
            errors.append("Unbekannter UML-Status: " + diagram["id"])
        for suffix in [".puml", ".svg"]:
            if not (ARCHITECTURE / "diagrams" / (diagram["id"] + suffix)).is_file():
                errors.append("UML-Datei fehlt: " + diagram["id"] + suffix)
    if errors:
        print("\n".join(errors), file=sys.stderr)
        return 1
    print("PASS:", links, "lokale Links; aktuelle Namen; Export-Quellen und", len(index), "UML-Sichten.")
    return 0


if __name__ == "__main__":
    raise SystemExit(check())
