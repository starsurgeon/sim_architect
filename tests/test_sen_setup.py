"""Prüft die Grenzen des SDK-Helfers ohne Download oder Compilerlauf."""
import importlib.util
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("build_sen", ROOT / "scripts/build_sen.py")
sen = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sen)


class SenSetup(unittest.TestCase):
    def test_selects_exact_host_package(self):
        report = {"graph": {"nodes": {
            "0": {"ref": None, "context": "host"},
            "1": {"ref": "sen/0.7.1#revision", "context": "build", "package_folder": "wrong"},
            "2": {"ref": "sen/0.7.1#revision", "context": "host", "package_folder": "sdk"},
        }}}
        self.assertEqual(sen.package_folder(report), Path("sdk"))
        report["graph"]["nodes"]["3"] = dict(report["graph"]["nodes"]["2"])
        with self.assertRaises(RuntimeError):
            sen.package_folder(report)

    def test_missing_package_is_not_an_sdk(self):
        for node in [{"ref": "sen/0.7.2", "context": "host", "package_folder": "other"},
                     {"ref": "sen/0.7.1", "context": "host"}]:
            with self.assertRaises(RuntimeError):
                sen.package_folder({"graph": {"nodes": {"1": node}}})

    def test_checkout_rejects_moved_tag_and_local_changes(self):
        with tempfile.TemporaryDirectory() as directory:
            for commit, changes in [("another-commit", ""), (sen.COMMIT, " M conanfile.py")]:
                outputs = [subprocess.CompletedProcess([], 0, stdout=commit),
                           subprocess.CompletedProcess([], 0, stdout=changes)]
                with patch.object(sen, "run", side_effect=outputs), self.assertRaises(RuntimeError):
                    sen.checkout(Path(directory))

    def test_dependency_failure_does_not_continue(self):
        with patch.object(sen.subprocess, "run", side_effect=subprocess.CalledProcessError(1, ["conan"])):
            with self.assertRaises(subprocess.CalledProcessError):
                sen.run(["conan", "create", "."])

    def test_command_keeps_host_and_build_profiles_explicit(self):
        command = sen.create_command(Path("source"), Path("profile with spaces"), 2, Path("result.json"))
        self.assertIn("--profile:host=profile with spaces", command)
        self.assertIn("--profile:build=profile with spaces", command)
        self.assertIn("sen/*:mode=basic", command)
        self.assertIn("--out-file=result.json", command)
        self.assertNotIn("--user", command)


if __name__ == "__main__":
    unittest.main()
