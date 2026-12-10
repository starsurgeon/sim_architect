#!/usr/bin/env python3
"""Ungültige Fachschemas scheitern vor dem Schreiben von C++-Dateien."""
import copy
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("models", ROOT / "scripts/generate_models.py")
models = importlib.util.module_from_spec(spec)
spec.loader.exec_module(models)


class SchemaContract(unittest.TestCase):
    def setUp(self):
        self.schema = json.loads((ROOT / "schemas/vehicle_systems.json").read_text(encoding="utf-8"))

    def reject(self, change):
        schema = copy.deepcopy(self.schema)
        change(schema)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "input.json"
            path.write_text(json.dumps(schema), encoding="utf-8")
            destination = Path(folder) / "output"
            with self.assertRaises(ValueError):
                models.generate([path], destination)
            self.assertFalse(destination.exists(), "Keine halbe Ausgabe nach ungültigem Input")

    def test_bad_field_contracts(self):
        for change in [
            lambda s: s.pop("name"),
            lambda s: s.update(enums=[]),
            lambda s: s.update(fields={}),
            lambda s: s["fields"].append({}),
            lambda s: s["fields"][0].update(type="QVariant"),
            lambda s: s["fields"][0].update(name="class"),
            lambda s: s["fields"].append(copy.deepcopy(s["fields"][0])),
            lambda s: s["fields"][0].update(min=0),
            lambda s: s["fields"][2].update(min=5, max=4),
            lambda s: s["fields"][2].update(max=float("inf")),
            lambda s: s["fields"][3].pop("max_length"),
            lambda s: s["fields"][4].update(min=0.5),
            lambda s: s["fields"][4].update(max=2**63),
            lambda s: s["view_fields"][0].update(source="unknown"),
            lambda s: s["view_fields"][0].update(name="revision"),
            lambda s: s["view_fields"][0].update(name="run"),
            lambda s: s.update(view=s['name'] + 'ViewFields'),
            lambda s: s["enums"].update(Other=["On", "On"]),
        ]:
            with self.subTest(change=change):
                self.reject(change)

    def test_independent_mapping_and_deterministic_generation(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "schema.json"
            path.write_text(json.dumps(self.schema), encoding="utf-8")
            output = Path(folder) / "output"
            files = models.generate([path], output)
            first = {name: (output / name).read_bytes() for name in files}
            sentinel = output / "custom_rule.cpp"
            sentinel.write_text("// eigene Fachregel", encoding="utf-8")
            self.assertEqual(len(files), 7)
            self.assertEqual(models.generate([path], output), files)
            self.assertEqual(first, {name: (output / name).read_bytes() for name in files})
            self.assertEqual(sentinel.read_text(encoding="utf-8"), "// eigene Fachregel")
            self.assertEqual(models.validate(self.schema)["view_fields"][0],
                             {"name": "lights_enabled", "source": "navigation_lights_on"})

    def test_duplicate_schema_output_is_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "schema.json"
            path.write_text(json.dumps(self.schema), encoding="utf-8")
            with self.assertRaises(ValueError):
                models.generate([path, path], Path(folder) / "output")
            self.assertFalse((Path(folder) / "output").exists())

    def test_int64_limits(self):
        self.schema["fields"][4].update(min=-(2**63), max=2**63 - 1)
        models.render(self.schema)
        self.assertEqual(models.cpp_bound(-(2**63), "integer"), "(-9223372036854775807LL - 1LL)")


if __name__ == "__main__":
    unittest.main()
