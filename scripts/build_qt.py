#!/usr/bin/env python3
"""Baut Qt 6.11.2 aus geprüften Quellen: Core oder opt-in Gui/Qml/Quick."""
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
DECLARATIVE_NAME = "qtdeclarative-everywhere-src-" + VERSION
DECLARATIVE_ARCHIVE = DECLARATIVE_NAME + ".tar.xz"
DECLARATIVE_URL = "https://download.qt.io/archive/qt/6.11/6.11.2/submodules/" + DECLARATIVE_ARCHIVE
DECLARATIVE_SHA256 = "215b7b70517e380123eabc6b92243f3c47b6f016a91d126057dbe53551c6b430"
SHADER_NAME = "qtshadertools-everywhere-src-" + VERSION
SHADER_ARCHIVE = SHADER_NAME + ".tar.xz"
SHADER_URL = "https://download.qt.io/archive/qt/6.11/6.11.2/submodules/" + SHADER_ARCHIVE
SHADER_SHA256 = "805046b8b7757665586890b375940047e874ae3ab00adb6d3f2b38fc6b200b1c"


def verify_archive(archive, expected=SHA256):
    digest = hashlib.sha256()
    with archive.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    if digest.hexdigest() != expected:
        raise RuntimeError("Qt-Archiv hat eine andere SHA-256-Prüfsumme: " + str(archive))


def fetch_archive(archive, url=SOURCE_URL, expected=SHA256):
    if not archive.exists():
        partial = archive.with_suffix(archive.suffix + ".part")
        print("Lade offizielles Qt-Archiv: " + url, flush=True)
        with urllib.request.urlopen(url, timeout=60) as response, partial.open("wb") as target:
            shutil.copyfileobj(response, target)
        # Erst verifizieren, dann einen fertigen Cache-Eintrag veröffentlichen.
        verify_archive(partial, expected)
        partial.replace(archive)
    verify_archive(archive, expected)


def unpack_archive(archive, work, source_name=SOURCE_NAME):
    source = work / source_name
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
            if os.name == "nt":
                # QtDeclarative enthält lange Testdateinamen. Native Win32-
                # Pfade vollständig normalisieren, bevor der Langpfadpräfix
                # verwendet wird; gemischte Separatoren sind dort ungültig.
                for member in tar.getmembers():
                    destination = Path("\\\\?\\" + str((work / member.name).resolve()))
                    if member.isdir():
                        destination.mkdir(parents=True, exist_ok=True)
                    else:
                        destination.parent.mkdir(parents=True, exist_ok=True)
                        with tar.extractfile(member) as content, destination.open("wb") as target:
                            shutil.copyfileobj(content, target)
            else:
                tar.extractall(work, filter="data")
        else:
            tar.extractall(work)
    return source


def commands(args, windows=None):
    quick = getattr(args, "modules", "core") == "quick"
    source = args.work_dir / SOURCE_NAME
    # Qt speichert auch automatisch ermittelte Feature-Werte im CMake-Cache.
    # Core und Quick teilen Quellen/Archive, aber niemals diesen Feature-Cache.
    build = args.work_dir / ("qt-quick-base-build" if quick else "qt-build")
    configure = [args.cmake, "-S", str(source), "-B", str(build), "-G", "Ninja",
                 "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_SHARED_LIBS=ON",
                 "-DCMAKE_INSTALL_PREFIX=" + str(args.prefix), "-DCMAKE_INSTALL_LIBDIR=lib",
                 "-DCMAKE_C_COMPILER=" + args.cc, "-DCMAKE_CXX_COMPILER=" + args.cxx,
                 "-DCMAKE_MAKE_PROGRAM=" + args.ninja,
                 "-DINPUT_opengl=no",
                 "-DQT_BUILD_TESTS=OFF", "-DQT_BUILD_EXAMPLES=OFF", "-DQT_BUILD_BENCHMARKS=OFF"]
    for feature in ["gui", "widgets", "network", "sql", "dbus", "xml", "testlib", "concurrent",
                    "printsupport", "opengl", "zstd", "glib", "icu"]:
        configure.append("-DFEATURE_" + feature + ("=ON" if quick and feature in {"gui", "network"} else "=OFF"))
    # Die mit Qt gelieferten Bibliotheken vermeiden zusätzliche Conan-/SDK-Pakete.
    configure += ["-DFEATURE_pcre2=ON", "-DFEATURE_system_pcre2=OFF",
                  "-DFEATURE_system_zlib=OFF", "-DFEATURE_system_doubleconversion=OFF"]
    is_windows = os.name == "nt" if windows is None else windows
    if is_windows:
        configure += ["-DFEATURE_windeployqt=OFF", "-DFEATURE_dynamicgl=OFF",
                      "-DFEATURE_opengl_dynamic=OFF"]
    result = [configure, [args.cmake, "--build", str(build), "--parallel", str(args.jobs)],
              [args.cmake, "--install", str(build)]]
    if quick:
        # Software-Rendering genügt für diese lesende Oberfläche. Tests und
        # Container benötigen dadurch keine GPU-Durchreichung. Qt Quick
        # benötigt den ShaderTools-Compiler qsb trotzdem beim Übersetzen.
        # Qt 6.11.2 erlaubt Fontconfig nur zusammen mit System-FreeType.
        # Linux verwendet deshalb die Debian-Bibliothek; Windows behält
        # ohne Fontconfig weiterhin die mit Qt gelieferte FreeType-Version.
        configure += ["-DFEATURE_freetype=ON",
                      "-DFEATURE_system_freetype=" + ("OFF" if is_windows else "ON"),
                      "-DFEATURE_harfbuzz=ON", "-DFEATURE_system_harfbuzz=OFF",
                      "-DFEATURE_png=ON", "-DFEATURE_system_png=OFF"]
        if not is_windows:
            configure += ["-DFEATURE_xcb=ON", "-DFEATURE_fontconfig=ON"]
        shader_build = args.work_dir / "qtshadertools-build"
        shader = [args.cmake, "-S", str(args.work_dir / SHADER_NAME),
                  "-B", str(shader_build), "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
                  "-DCMAKE_INSTALL_PREFIX=" + str(args.prefix), "-DCMAKE_INSTALL_LIBDIR=lib",
                  "-DCMAKE_PREFIX_PATH=" + str(args.prefix), "-DCMAKE_C_COMPILER=" + args.cc,
                  "-DCMAKE_CXX_COMPILER=" + args.cxx, "-DCMAKE_MAKE_PROGRAM=" + args.ninja,
                  "-DPython_EXECUTABLE=" + sys.executable,
                  "-DQT_BUILD_TESTS=OFF", "-DQT_BUILD_EXAMPLES=OFF"]
        result += [shader, [args.cmake, "--build", str(shader_build), "--parallel", str(args.jobs)],
                   [args.cmake, "--install", str(shader_build)]]
        declarative_build = args.work_dir / "qtdeclarative-build"
        declarative = [args.cmake, "-S", str(args.work_dir / DECLARATIVE_NAME),
                       "-B", str(declarative_build), "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
                       "-DCMAKE_INSTALL_PREFIX=" + str(args.prefix), "-DCMAKE_INSTALL_LIBDIR=lib",
                       "-DCMAKE_PREFIX_PATH=" + str(args.prefix), "-DCMAKE_C_COMPILER=" + args.cc,
                       "-DCMAKE_CXX_COMPILER=" + args.cxx, "-DCMAKE_MAKE_PROGRAM=" + args.ninja,
                       "-DPython_EXECUTABLE=" + sys.executable,
                       "-DQT_BUILD_TESTS=OFF", "-DQT_BUILD_EXAMPLES=OFF", "-DQT_BUILD_BENCHMARKS=OFF",
                       "-DFEATURE_qml_jit=OFF"]
        for style in ["material", "universal", "fusion", "windows", "macos", "ios", "imagine", "fluentwinui3"]:
            declarative.append("-DFEATURE_quickcontrols2_" + style + "=OFF")
        result += [declarative, [args.cmake, "--build", str(declarative_build), "--parallel", str(args.jobs)],
                   [args.cmake, "--install", str(declarative_build)]]
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prefix", type=Path, required=True, help="Installationsverzeichnis für Qt 6.11.2")
    parser.add_argument("--work-dir", type=Path, default=Path("build/qt-source"))
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--modules", choices=["core", "quick"], default="core")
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
            or args.prefix.is_relative_to(args.work_dir / "qt-build")
            or args.prefix.is_relative_to(args.work_dir / "qt-quick-base-build")
            or args.prefix.is_relative_to(args.work_dir / DECLARATIVE_NAME)
            or args.prefix.is_relative_to(args.work_dir / "qtdeclarative-build")
            or args.prefix.is_relative_to(args.work_dir / SHADER_NAME)
            or args.prefix.is_relative_to(args.work_dir / "qtshadertools-build")):
        parser.error("--prefix muss von Quellen und Buildverzeichnis getrennt sein")
    args.work_dir.mkdir(parents=True, exist_ok=True)
    archive = args.work_dir / ARCHIVE_NAME
    fetch_archive(archive)
    unpack_archive(archive, args.work_dir)
    if args.modules == "quick":
        archive = args.work_dir / SHADER_ARCHIVE
        fetch_archive(archive, SHADER_URL, SHADER_SHA256)
        unpack_archive(archive, args.work_dir, SHADER_NAME)
        archive = args.work_dir / DECLARATIVE_ARCHIVE
        fetch_archive(archive, DECLARATIVE_URL, DECLARATIVE_SHA256)
        unpack_archive(archive, args.work_dir, DECLARATIVE_NAME)
    for command in commands(args):
        subprocess.run(command, check=True)
    config = args.prefix / "lib/cmake/Qt6/Qt6Config.cmake"
    if not config.is_file():
        raise RuntimeError("Qt-Installation enthält keine Qt6Config.cmake: " + str(config))
    if args.modules == "quick":
        for component in ["Gui", "Qml", "Quick", "QuickControls2"]:
            if not (args.prefix / ("lib/cmake/Qt6" + component) / ("Qt6" + component + "Config.cmake")).is_file():
                raise RuntimeError("Qt-Quick-Installation unvollständig: " + component)
    print("Qt " + VERSION + " (" + args.modules + ") bereit: " + str(args.prefix), flush=True)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        print("Qt-Build fehlgeschlagen: " + str(error), file=sys.stderr)
        raise SystemExit(1)
