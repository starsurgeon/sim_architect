"""Prüft Download-/Archivgrenzen und die Trennung von SDK-/Conan-Builds."""
import importlib.util
import io
import json
from pathlib import Path
import tarfile
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("qt_builder", ROOT / "scripts/build_qt.py")
builder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(builder)


class QtSetupTests(unittest.TestCase):
    def test_bad_cached_checksum_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            archive = Path(directory) / builder.ARCHIVE_NAME
            archive.write_bytes(b"not the pinned Qt archive")
            with self.assertRaises(RuntimeError):
                builder.fetch_archive(archive)

    def test_bad_download_never_becomes_finished_cache_entry(self):
        with tempfile.TemporaryDirectory() as directory:
            archive = Path(directory) / builder.ARCHIVE_NAME
            with patch.object(builder.urllib.request, "urlopen", return_value=io.BytesIO(b"bad download")):
                with self.assertRaises(RuntimeError):
                    builder.fetch_archive(archive)
            self.assertFalse(archive.exists())

    def test_valid_source_archive_is_extracted(self):
        with tempfile.TemporaryDirectory() as directory:
            work = Path(directory)
            archive = work / "fixture.tar.xz"
            data = b"cmake_minimum_required(VERSION 3.25)"
            with tarfile.open(archive, "w:xz") as tar:
                item = tarfile.TarInfo(builder.SOURCE_NAME + "/CMakeLists.txt")
                item.size = len(data)
                tar.addfile(item, io.BytesIO(data))
            source = builder.unpack_archive(archive, work)
            self.assertEqual((source / "CMakeLists.txt").read_bytes(), data)

    def test_archive_cannot_write_outside_source_directory(self):
        with tempfile.TemporaryDirectory() as directory:
            work = Path(directory)
            archive = work / "fixture.tar.xz"
            with tarfile.open(archive, "w:xz") as tar:
                item = tarfile.TarInfo("outside-source.txt")
                item.size = 3
                tar.addfile(item, io.BytesIO(b"bad"))
            with self.assertRaises(RuntimeError):
                builder.unpack_archive(archive, work)
            self.assertFalse((work / "outside-source.txt").exists())

    def test_archive_cannot_introduce_links(self):
        with tempfile.TemporaryDirectory() as directory:
            work = Path(directory)
            archive = work / "fixture.tar.xz"
            with tarfile.open(archive, "w:xz") as tar:
                item = tarfile.TarInfo(builder.SOURCE_NAME + "/link")
                item.type = tarfile.SYMTYPE
                item.linkname = "../../outside"
                tar.addfile(item)
            with self.assertRaises(RuntimeError):
                builder.unpack_archive(archive, work)

    def test_default_presets_do_not_require_a_conan_toolchain(self):
        data = json.loads((ROOT / "CMakePresets.json").read_text(encoding="utf-8"))
        presets = {item["name"]: item for item in data["configurePresets"]}
        for suffix in ["debug", "release", "sanitize"]:
            with self.subTest(suffix=suffix):
                installed = presets["gcc12-" + suffix]
                conan = presets["gcc12-conan-" + suffix]
                self.assertNotIn("toolchainFile", installed)
                self.assertIn("conan_toolchain.cmake", conan["toolchainFile"])
                self.assertNotEqual(installed["binaryDir"], conan["binaryDir"])

    def test_quick_archive_uses_its_own_pin(self):
        with tempfile.TemporaryDirectory() as directory:
            archive = Path(directory) / builder.DECLARATIVE_ARCHIVE
            archive.write_bytes(b"not QtDeclarative")
            with self.assertRaises(RuntimeError):
                builder.fetch_archive(archive, builder.DECLARATIVE_URL, builder.DECLARATIVE_SHA256)

    def test_quick_configuration_installs_base_before_declarative(self):
        args = SimpleNamespace(work_dir=Path('/build/qt'), prefix=Path('/sdk/qt'),
                               cmake='cmake', ninja='ninja', cc='gcc-12', cxx='g++-12', jobs=2, modules='quick')
        commands = builder.commands(args, windows=False)
        self.assertEqual(len(commands), 9)
        self.assertIn('-DFEATURE_gui=ON', commands[0])
        self.assertIn('-DINPUT_opengl=no', commands[0])
        self.assertIn('-DFEATURE_xcb=ON', commands[0])
        self.assertIn('-DFEATURE_fontconfig=ON', commands[0])
        self.assertEqual(commands[2][1], '--install')
        self.assertIn(str(args.work_dir / builder.SHADER_NAME), commands[3])
        self.assertIn('-DCMAKE_PREFIX_PATH=' + str(args.prefix), commands[3])
        self.assertEqual(commands[5][1], '--install')
        self.assertIn(str(args.work_dir / builder.DECLARATIVE_NAME), commands[6])
        self.assertIn('-DFEATURE_qml_jit=OFF', commands[6])
        args.modules = 'core'
        core = builder.commands(args, windows=False)
        self.assertEqual(len(core), 3)
        self.assertNotEqual(commands[0][commands[0].index('-B') + 1], core[0][core[0].index('-B') + 1])
        self.assertIn('-DFEATURE_gui=OFF', core[0])
        self.assertNotIn('-DFEATURE_xcb=ON', core[0])

    def test_fontconfig_requires_the_system_freetype_provider(self):
        # Regression: Fontconfig war ON, System-FreeType aber OFF. Qt bricht
        # bereits beim Konfigurieren ab, selbst wenn alle Pakete installiert sind.
        args = SimpleNamespace(work_dir=Path('/build/qt'), prefix=Path('/sdk/qt'),
                               cmake='cmake', ninja='ninja', cc='cc', cxx='c++', jobs=2, modules='quick')
        for windows in [False, True]:
            with self.subTest(windows=windows):
                features = {}
                for option in builder.commands(args, windows=windows)[0]:
                    if option.startswith('-DFEATURE_'):
                        name, value = option.removeprefix('-DFEATURE_').split('=', 1)
                        self.assertNotIn(name, features)  # Keine widersprüchlichen Doppeloptionen.
                        features[name] = value
                if features.get('fontconfig') == 'ON':
                    self.assertFalse(windows)  # Qt unterstützt Fontconfig hier nur unter Linux.
                    self.assertEqual(features.get('freetype'), 'ON')
                    self.assertEqual(features.get('system_freetype'), 'ON')
                if windows:
                    self.assertEqual(features.get('system_freetype'), 'OFF')


if __name__ == "__main__":
    unittest.main()
