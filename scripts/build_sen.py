#!/usr/bin/env python3
"""Erzeugt eine SEN-0.7.1-SDK mit dem mitgelieferten Upstream-Conan-Rezept.

Dieser Schritt ist unabhängig vom Qt-Build. Der private Conan-Cache vermeidet
Änderungen an den Profilen und Paketen der Entwicklerinstallation.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
VERSION = "0.7.1"
COMMIT = "076df0d2b59369423b357a2d504850962b1320df"
URL = "https://github.com/airbus/sen.git"


def run(command, **kwargs):
    return subprocess.run(command, check=True, **kwargs)


def checkout(source):
    if not source.exists():
        run(["git", "clone", "--branch", VERSION, "--depth", "1", URL, str(source)])
    # Ein nachträglich verschobener Tag wird durch den festgelegten Commit erkannt.
    actual = run(["git", "-C", str(source), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    dirty = run(["git", "-C", str(source), "status", "--porcelain"], capture_output=True, text=True).stdout
    if actual != COMMIT or dirty:
        raise RuntimeError("SEN-Quellen müssen unverändert am festgelegten Commit stehen: " + COMMIT)


def package_folder(report):
    # Conan liefert auch Tool-/Build-Abhängigkeiten. Nur das genaue Hostpaket
    # ist unsere SDK; die Auswahl darf nicht vom ersten JSON-Knoten abhängen.
    candidates = [node for node in report["graph"]["nodes"].values()
                  if node.get("context") == "host"
                  and (node.get("ref") or "").split("#")[0] == "sen/" + VERSION]
    if len(candidates) != 1 or not candidates[0].get("package_folder"):
        raise RuntimeError("Conan-Bericht enthält kein eindeutiges gebautes SEN-Hostpaket.")
    return Path(candidates[0]["package_folder"])


def verify_sdk(prefix):
    if not (prefix / "cmake/sen/sen-config.cmake").is_file():
        raise RuntimeError("SEN-CMake-Paket fehlt in der SDK: " + str(prefix))
    env = dict(os.environ)
    env["LD_LIBRARY_PATH"] = str(prefix / "lib") + os.pathsep + env.get("LD_LIBRARY_PATH", "")
    output = run([str(prefix / "bin/sen"), "--version"], env=env, capture_output=True, text=True).stdout
    if VERSION not in output:
        raise RuntimeError("Installiertes SEN meldet nicht Version " + VERSION)


def create_command(source, profile, jobs, report):
    return ["conan", "create", str(source), "--profile:host=" + str(profile),
            "--profile:build=" + str(profile), "-s:b", "build_type=Release", "--build=missing",
            "-o", "sen/*:mode=basic", "-o", "sen/*:with_tests=False",
            "-o", "sen/*:with_examples=False", "-o", "sen/*:with_docs=False",
            "-c", "tools.build:jobs=" + str(jobs), "--format=json", "--out-file=" + str(report)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prefix", type=Path, required=True)
    parser.add_argument("--work-dir", type=Path, default=ROOT / "build/sen-source")
    parser.add_argument("--profile", type=Path, default=ROOT / "conan/sen-gcc12")
    parser.add_argument("--jobs", type=int, default=2)
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs muss positiv sein")
    # Dieses Profil beschreibt die vereinbarte Zielumgebung, keinen Cross-Build.
    if sys.platform != "linux" or platform.machine().lower() not in {"x86_64", "amd64"}:
        raise RuntimeError("Diesen SDK-Build im Debian-12-x86_64-Container ausführen.")
    prefix, work, profile = (p.expanduser().resolve() for p in (args.prefix, args.work_dir, args.profile))
    if prefix.is_relative_to(work) or work.is_relative_to(prefix):
        parser.error("SDK-Präfix und Arbeitsverzeichnis müssen getrennt sein")
    signature = {"version": VERSION, "commit": COMMIT, "mode": "basic",
                 "profile_sha256": hashlib.sha256(profile.read_bytes()).hexdigest()}
    marker = prefix / "sim-sen-sdk.json"
    if prefix.exists():
        if not marker.is_file() or json.loads(marker.read_text(encoding="utf-8")) != signature:
            raise RuntimeError("Vorhandenen SDK-Präfix nicht überschreiben; neuen leeren Präfix wählen.")
        verify_sdk(prefix)
        return 0
    # Transitive Conan-Pakete können Autotools verwenden. Fehlendes make muss
    # deshalb vor Downloads/Builds auffallen, auch wenn SEN selbst Ninja nutzt.
    for tool in ["git", "conan", "cmake", "ninja", "make", "pkg-config", "objdump", "gcc-12", "g++-12"]:
        if shutil.which(tool) is None:
            raise RuntimeError("Werkzeug fehlt: " + tool)
    work.mkdir(parents=True, exist_ok=True)
    source = work / "source"
    checkout(source)
    env = dict(os.environ, CONAN_HOME=str(work / "conan-home"))
    report = work / "package.json"
    run(create_command(source, profile, args.jobs, report), env=env)
    package = package_folder(json.loads(report.read_text(encoding="utf-8")))
    # Upstream installiert Laufzeitbibliotheken und öffentliche Abhängigkeiten
    # in das Paket. Es wird kopiert, nicht mit dem Conan-Cache verlinkt.
    partial = prefix.with_name(prefix.name + ".partial")
    shutil.copytree(package, partial, symlinks=True)
    verify_sdk(partial)
    (partial / marker.name).write_text(json.dumps(signature, indent=2) + "\n", encoding="utf-8")
    partial.rename(prefix)
    print("SEN " + VERSION + " bereit: " + str(prefix), flush=True)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        print("SEN-Build fehlgeschlagen: " + str(error), file=sys.stderr)
        raise SystemExit(1)
