"""Prüft Download-/Archivgrenzen und die Trennung von SDK-/Conan-Builds."""
import importlib.util
import io
import json
from pathlib import Path
import tarfile
import tempfile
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


if __name__ == "__main__":
    unittest.main()
