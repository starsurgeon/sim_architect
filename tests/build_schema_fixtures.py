#!/usr/bin/env python3
"""Erzeugt ausschließlich Build-Fixtures für Feldaddition und Größenvergleich."""
import copy
import importlib.util
import json
import os
from pathlib import Path
import sys
import shutil

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("models", ROOT / "scripts/generate_models.py")
models = importlib.util.module_from_spec(spec)
spec.loader.exec_module(models)


def scaling_schema(count):
    family = "Scale" + str(count)
    schema = {"name": family, "payload": family + "State", "observation": family + "Observation",
              "payload_member": "state", "view": family + "View", "application": family + "Application",
              "input_sink": "I" + family + "Input", "view_reader": "I" + family + "Reader",
              "view_sink": "I" + family + "Sink", "receive_method": "on_sample", "notify_method": "on_view",
              "enums": {"ScaleMode" + str(count): ["Off", "On", "Fault"]}, "fields": [], "view_fields": []}
    kinds = ["real", "boolean", "integer", "text", "ScaleMode" + str(count), "geo_position"]
    for n in range(count):
        field = {"name": "f" + str(n).zfill(4), "type": kinds[n % len(kinds)]}
        if field["type"] in {"real", "integer"}:
            field.update(min=0, max=1000)
        if field["type"] == "text":
            field["max_length"] = 32
        schema["fields"].append(field)
        schema["view_fields"].append({"name": field["name"], "source": field["name"]})
    # Kleine optionale bool/enum-Felder zusammenhalten; die Schema-Reihenfolge
    # ist auch die DTO-Reihenfolge. Kein unnötiges Alignment-Padding je Zyklus.
    schema["fields"].sort(key=lambda field: field["type"] in {"boolean", "ScaleMode" + str(count)})
    return schema


def main():
    output = Path(sys.argv[1]).resolve()
    output.mkdir(parents=True, exist_ok=True)
    for count in [10, 100, 1000]:
        path = output / ("scale" + str(count) + ".json")
        path.write_text(json.dumps(scaling_schema(count)), encoding="utf-8")
        models.generate([path], output / "scaling")
        schema = scaling_schema(count)
        family = schema["name"]
        code = "#pragma once\n#include <sim/application/" + family + "Application.hpp>\n"
        code += "struct " + family + "Fixture {using App=sim::application::" + family + "Application;"
        code += "using Observation=sim::entities::" + family + "Observation;using View=sim::presentation::" + family + "View;"
        code += "using Sink=sim::presentation::I" + family + "Sink;"
        code += "static constexpr int FIELD_COUNT=" + str(count) + ";"
        code += "static void fill(Observation& sample,int value){\n"
        for field in schema["fields"]:
            kind = field["type"]
            value = {"real": "static_cast<double>(value)", "integer": "value", "boolean": "value % 2 == 0",
                     "text": "std::to_string(value)", "geo_position": "sim::types::GeoPosition{50.0,8.0}"}.get(
                         kind, "sim::entities::" + kind + "::On")
            code += "sample.state." + field["name"] + "=" + value + ";\n"
        code += "}};\n"
        (output / "scaling" / (family + "Fixture.hpp")).write_text(code, encoding="utf-8")
    extended = copy.deepcopy(json.loads((ROOT / "schemas/motion.json").read_text(encoding="utf-8")))
    extended["fields"].append({"name": "vertical_speed_mps", "type": "real", "unit": "m/s", "min": -100, "max": 100})
    extended["view_fields"].append({"name": "climb_rate_mps", "source": "vertical_speed_mps"})
    path = output / "extended_motion.json"
    path.write_text(json.dumps(extended), encoding="utf-8")
    formatter = os.environ.get("CLANG_FORMAT") or shutil.which("clang-format-23") or shutil.which("clang-format")
    models.generate([path], output / "extension", formatter)


if __name__ == "__main__":
    main()
