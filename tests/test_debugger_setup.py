"""Prüft Installation, wiederholtes Laden und beide VS-Code-Debugwege."""
import importlib.util
import io
import json
from pathlib import Path
import runpy
import sys
import tempfile
import types
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
LOADER = ROOT / "tools/gdb/load_qt_printers.py"
spec = importlib.util.spec_from_file_location("installer", ROOT / "tools/gdb/install_printers.py")
installer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(installer)


class DebuggerSetupTests(unittest.TestCase):
    def test_locked_source_is_complete_and_pinned(self):
        manifest = json.loads((LOADER.parent / "qt-printers.lock.json").read_text())
        self.assertRegex(manifest["revision"], r"^[0-9a-f]{40}$")
        for name in ["qt.py", "helper.py", "qtcreator_debugger/__init__.py", "qtcreator_debugger/gdbbridge.py",
                     "qtcreator_debugger/dumper.py", "qtcreator_debugger/qttypes.py"]:
            self.assertIn(name, manifest["files"])
            self.assertRegex(manifest["files"][name]["sha256"], r"^[0-9a-f]{64}$")

    def test_paths_cannot_escape_installation(self):
        for name in ["../escape.py", "/etc/escape.py", "a/../../escape.py", "a\\escape.py"]:
            with self.subTest(name=name), self.assertRaises(ValueError):
                installer.relative_path(name)

    def test_bad_download_preserves_existing_file(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            destination = root / "printers"
            destination.mkdir()
            target = destination / "qt.py"
            target.write_bytes(b"old printer")
            manifest = {"repository": installer.REPOSITORY, "revision": "a" * 40,
                        "files": {"qt.py": {"source": "qt.py", "sha256": "0" * 64}}}
            manifest_path = root / "lock.json"
            manifest_path.write_text(json.dumps(manifest))
            with patch.object(installer.urllib.request, "urlopen", return_value=io.BytesIO(b"invalid download")):
                with self.assertRaises(RuntimeError):
                    installer.install(destination, manifest_path)
            self.assertEqual(target.read_bytes(), b"old printer")

    def test_loading_twice_registers_only_once(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            (directory / "qt.py").write_text("# fixture")
            fake_gdb = types.ModuleType("gdb")
            fake_gdb.pretty_printers = []
            fake_gdb.GdbError = RuntimeError
            fake_gdb.execute = lambda command: None
            fake_qt = types.ModuleType("qt")
            fake_qt.__file__ = str(directory / "qt.py")
            fake_qt.register_qt_printers = lambda obj: fake_gdb.pretty_printers.append(types.SimpleNamespace())
            with patch.dict(sys.modules, {"gdb": fake_gdb, "qt": fake_qt}), \
                 patch.dict("os.environ", {"SIM_QT_PRINTERS_DIR": str(directory)}), \
                 patch.object(sys, "path", list(sys.path)):
                runpy.run_path(str(LOADER))
                runpy.run_path(str(LOADER))
            self.assertEqual(len(fake_gdb.pretty_printers), 1)
            self.assertEqual(fake_gdb.pretty_printers[0].name, "sim-qt")

    def test_both_launch_and_attach_load_printers(self):
        launch = json.loads((ROOT / ".vscode/launch.json").read_text())
        for mode in ["launch", "attach"]:
            configurations = [item for item in launch["configurations"] if item["request"] == mode]
            self.assertTrue(configurations, mode)
            for item in configurations:
                commands = [entry["text"] for entry in item["setupCommands"]]
                self.assertTrue(any("load_qt_printers.py" in command for command in commands))
                self.assertIn("-enable-pretty-printing", commands)


if __name__ == "__main__":
    unittest.main()
