#!/usr/bin/env python3
"""Baut die festgelegte QtCore-SDK aus offiziellen Quellen, ohne Conan-Remote.

Die Backend-Stufe braucht nur QtCore. GUI/QML-Module werden später bewusst
hinzugefügt; ein anderes Qt-Patchlevel wird hier nicht automatisch gewählt.
"""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import urllib.request

VERSION = "6.11.2"
ARCHIVE_NAME = "qtbase-everywhere-src-" + VERSION + ".tar.xz"
SOURCE_NAME = "qtbase-everywhere-src-" + VERSION
SOURCE_URL = "https://download.qt.io/archive/qt/6.11/6.11.2/submodules/" + ARCHIVE_NAME
# Aus der offiziellen .sha256-Datei; Änderungen am Download werden abgewiesen.
SHA256 = "5b2e00eccaf5a4d8c14134ffa0ea8dfd0a35ae1ffc7f8d87fa4305a1ed23cf22"


def verify_archive(archive):
    digest = hashlib.sha256()
    with archive.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    if digest.hexdigest() != SHA256:
        raise RuntimeError("Qt-Archiv hat eine andere SHA-256-Prüfsumme: " + str(archive))


def fetch_archive(archive):
    if not archive.exists():
        partial = archive.with_suffix(archive.suffix + ".part")
        print("Lade offizielles Qt-Archiv: " + SOURCE_URL, flush=True)
        with urllib.request.urlopen(SOURCE_URL, timeout=60) as response, partial.open("wb") as target:
            shutil.copyfileobj(response, target)
        # Erst verifizieren, dann einen fertigen Cache-Eintrag veröffentlichen.
        verify_archive(partial)
        partial.replace(archive)
    verify_archive(archive)


def unpack_archive(archive, work):
    source = work / SOURCE_NAME
    if source.is_dir():
        return source
    # Das fest gepinnte Archiv enthält nur Dateien/Verzeichnisse, keine Links.
    # Die Prüfung funktioniert auch mit Debians Python 3.11 ohne tar-Filter-API.
    with tarfile.open(archive, "r:xz") as tar:
        for member in tar.getmembers():
            target = (work / member.name).resolve()
            if not target.is_relative_to(source.resolve()) or not (member.isfile() or member.isdir()):
                raise RuntimeError("Unerwarteter Eintrag im Qt-Quellarchiv: " + member.name)
        if hasattr(tarfile, "data_filter"):
            tar.extractall(work, filter="data")
        else:
            tar.extractall(work)
    return source


def commands(args, windows=None):
    source = args.work_dir / SOURCE_NAME
    build = args.work_dir / "qt-build"
    configure = [args.cmake, "-S", str(source), "-B", str(build), "-G", "Ninja",
                 "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_SHARED_LIBS=ON",
                 "-DCMAKE_INSTALL_PREFIX=" + str(args.prefix), "-DCMAKE_INSTALL_LIBDIR=lib",
                 "-DCMAKE_C_COMPILER=" + args.cc, "-DCMAKE_CXX_COMPILER=" + args.cxx,
                 "-DCMAKE_MAKE_PROGRAM=" + args.ninja,
                 "-DQT_BUILD_TESTS=OFF", "-DQT_BUILD_EXAMPLES=OFF", "-DQT_BUILD_BENCHMARKS=OFF"]
    for feature in ["gui", "widgets", "network", "sql", "dbus", "xml", "testlib", "concurrent",
                    "printsupport", "opengl", "zstd", "glib", "icu"]:
        configure.append("-DFEATURE_" + feature + "=OFF")
    # Die mit Qt gelieferten Bibliotheken vermeiden zusätzliche Conan-/SDK-Pakete.
    configure += ["-DFEATURE_pcre2=ON", "-DFEATURE_system_pcre2=OFF",
                  "-DFEATURE_system_zlib=OFF", "-DFEATURE_system_doubleconversion=OFF"]
    is_windows = os.name == "nt" if windows is None else windows
    if is_windows:
        configure.append("-DFEATURE_windeployqt=OFF")
    return [configure, [args.cmake, "--build", str(build), "--parallel", str(args.jobs)],
            [args.cmake, "--install", str(build)]]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prefix", type=Path, required=True, help="Installationsverzeichnis für Qt 6.11.2")
    parser.add_argument("--work-dir", type=Path, default=Path("build/qt-source"))
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--cmake", default="cmake")
    parser.add_argument("--ninja", default="ninja")
    parser.add_argument("--cc", default=os.environ.get("CC", "gcc-12"))
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++-12"))
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs muss positiv sein")
    for name in ["cmake", "ninja", "cc", "cxx"]:
        executable = shutil.which(getattr(args, name))
        if executable is None:
            raise RuntimeError("Werkzeug nicht gefunden: " + getattr(args, name))
        setattr(args, name, executable)
    args.prefix = args.prefix.expanduser().resolve()
    args.work_dir = args.work_dir.expanduser().resolve()
    # Beide Verzeichnisse dienen unterschiedlichen Zwecken; nie Quellen in die SDK installieren.
    if (args.work_dir.is_relative_to(args.prefix)
            or args.prefix.is_relative_to(args.work_dir / SOURCE_NAME)
            or args.prefix.is_relative_to(args.work_dir / "qt-build")):
        parser.error("--prefix muss von Quellen und Buildverzeichnis getrennt sein")
    args.work_dir.mkdir(parents=True, exist_ok=True)
    archive = args.work_dir / ARCHIVE_NAME
    fetch_archive(archive)
    unpack_archive(archive, args.work_dir)
    for command in commands(args):
        subprocess.run(command, check=True)
    config = args.prefix / "lib/cmake/Qt6/Qt6Config.cmake"
    if not config.is_file():
        raise RuntimeError("Qt-Installation enthält keine Qt6Config.cmake: " + str(config))
    print("QtCore " + VERSION + " bereit: " + str(args.prefix), flush=True)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        print("Qt-Build fehlgeschlagen: " + str(error), file=sys.stderr)
        raise SystemExit(1)
