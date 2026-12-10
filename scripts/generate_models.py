#!/usr/bin/env python3
"""Erzeugt normalen C++17-Code aus kleinen anwendungseigenen Feldschemas.

Nur deklarierte Standardtypen und Regeln sind erlaubt. Keine FOM-Definition,
kein Qt-Typ und kein ausführbarer Python-/C++-Ausdruck wird aus JSON übernommen.
--check benötigt nur die Standardbibliothek und prüft versionierte Prüfsummen.
"""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SCALARS = {"real": "double", "boolean": "bool", "integer": "std::int64_t",
           "text": "std::string", "geo_position": "types::GeoPosition"}
KEYWORDS = set(("alignas alignof and asm auto bool break case catch char class const constexpr "
                "continue default delete do double else enum explicit export extern false float for "
                "friend goto if inline int long mutable namespace new noexcept not nullptr operator "
                "or private protected public register const_cast dynamic_cast static_cast const_cast char16_t char32_t bitand bitor compl and_eq not_eq or_eq xor_eq reinterpret_cast return short signed sizeof "
                "static static_assert struct switch template this thread_local throw true try typedef "
                "typeid typename union unsigned using virtual void volatile wchar_t while xor").split())
NAMES = ["name", "payload", "observation", "payload_member", "view", "application",
         "input_sink", "view_reader", "view_sink", "receive_method", "notify_method"]


def identifier(value):
    if not isinstance(value, str) or not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*", value) or value in KEYWORDS:
        raise ValueError("Ungültiger C++-Bezeichner: " + repr(value))
    return value


def validate(schema):
    if not isinstance(schema, dict) or set(NAMES + ["fields", "view_fields"]) - set(schema):
        raise ValueError("Schema braucht alle Namen und beide Feldlisten")
    if not isinstance(schema["fields"], list) or not isinstance(schema["view_fields"], list):
        raise ValueError("Felder müssen Listen sein")
    if not isinstance(schema.get("enums", {}), dict):
        raise ValueError("Enums müssen ein Objekt sein")
    if set(schema) - set(NAMES + ["fields", "view_fields", "enums"]):
        raise ValueError("Unbekannte Schemaeigenschaft")
    for key in NAMES:
        identifier(schema[key])
    for group in [["payload", "observation", "input_sink"], ["view", "view_reader", "view_sink"]]:
        if len({schema[key] for key in group}) != len(group):
            raise ValueError("Öffentliche Typnamen müssen je Namensraum eindeutig sein")
    if schema['name'] + 'ViewFields' in {schema[key] for key in ['view', 'view_reader', 'view_sink']}:
        raise ValueError('Ansichtsname kollidiert mit dem erzeugten Feldbesucher')
    enums = schema.get("enums", {})
    for name, members in enums.items():
        identifier(name)
        if (name in SCALARS or name in {schema[key] for key in ["payload", "observation", "input_sink"]}
                or name in {"GeoPosition", "ObservationResult"} or not isinstance(members, list)
                or not members or len(members) > 256 or any(not isinstance(member, str) for member in members)
                or len(set(members)) != len(members)):
            raise ValueError("Ungültiges Enum")
        for member in members:
            identifier(member)
    if not schema["fields"] or not schema["view_fields"]:
        raise ValueError("Leere Feldliste")
    fields = {}
    for field in schema["fields"]:
        if not isinstance(field, dict) or not {"name", "type"} <= set(field):
            raise ValueError("Feld braucht Namen und Typ")
        if set(field) - {"name", "type", "unit", "min", "max", "max_exclusive", "max_length"}:
            raise ValueError("Unbekannte Feldregel")
        name = identifier(field["name"])
        kind = field["type"]
        if not isinstance(kind, str) or name in fields or kind not in SCALARS and kind not in enums:
            raise ValueError("Doppeltes Feld oder unbekannter Typ")
        if (not isinstance(field.get("unit", ""), str) or
                any(ord(char) < 32 for char in field.get("unit", ""))):
            raise ValueError("Einheit muss Text ohne Steuerzeichen sein")
        bounds = [field[key] for key in ["min", "max", "max_exclusive"] if key in field]
        if bounds and kind not in {"real", "integer"}:
            raise ValueError("Grenzwerte nur für Zahlen")
        for bound in bounds:
            if isinstance(bound, bool) or not isinstance(bound, (int, float)) or not math.isfinite(bound):
                raise ValueError("Grenzwert muss endlich sein")
            if kind == "integer" and (not isinstance(bound, int) or not -(2**63) <= bound < 2**63):
                raise ValueError("Ganzzahlgrenze außerhalb int64")
        if "max" in field and "max_exclusive" in field:
            raise ValueError("Obere Grenze ist mehrdeutig")
        upper = field.get("max", field.get("max_exclusive"))
        if "min" in field and upper is not None and (
                field["min"] > upper or "max_exclusive" in field and field["min"] == upper):
            raise ValueError("Leeres Werteintervall")
        if kind == "text":
            limit = field.get("max_length")
            if type(limit) is not int or limit < 1:
                raise ValueError("Text braucht eine positive Byte-Grenze")
        elif "max_length" in field:
            raise ValueError("Textgrenze nur für Text")
        fields[name] = field
    names = set()
    for field in schema["view_fields"]:
        if not isinstance(field, dict):
            raise ValueError("Ansichtsfeld muss ein Objekt sein")
        if set(field) != {"name", "source"}:
            raise ValueError("Ansicht braucht Namen und Quellenfeld")
        name = identifier(field["name"])
        if name in names or name in {"entity", "label", "revision", "run"} or not isinstance(field["source"], str) or field["source"] not in fields:
            raise ValueError("Doppeltes/reserviertes Ansichts- oder unbekanntes Quellenfeld")
        names.add(name)
    return schema


def snake(value):
    return re.sub(r"(?<!^)(?=[A-Z])", "_", value).lower()


def cpp_bound(value, kind):
    if kind == "integer":
        return "(-9223372036854775807LL - 1LL)" if value == -(2**63) else str(value) + "LL"
    return repr(float(value))


def digest(path):
    return hashlib.sha256(path.read_text(encoding="utf-8").encode("utf-8")).hexdigest()


def special_members(name, virtual=False):
    destructor = "virtual ~" if virtual else "~"
    return (f"{name}() = default;\n{destructor}{name}() = default;\n"
            f"{name}(const {name}&) = delete;\n{name}& operator=(const {name}&) = delete;\n"
            f"{name}({name}&&) = delete;\n{name}& operator=({name}&&) = delete;\n")


def header(name, includes, body, namespace):
    guard = "SIM_GENERATED_" + re.sub(r"[^A-Za-z0-9]", "_", name).upper() + "_HPP"
    return (f"// Erzeugt aus dem eigenen Schema. Änderungen in schemas/ pflegen.\n"
            f"#ifndef {guard}\n#define {guard}\n" +
            "".join(f"#include <{item}>\n" for item in includes) +
            f"\nnamespace {namespace}\n{{\n{body}\n}}\n#endif\n")


def render(schema):
    """Reine Funktion: derselbe validierte Input liefert denselben C++-Text."""
    s = validate(schema)
    name, payload, observation, member, view, app, sink, reader, receiver, receive, notify = [s[key] for key in NAMES]
    fields = {field["name"]: field for field in s["fields"]}
    def cpp_type(field):
        return SCALARS.get(field["type"], field["type"])
    enum_code = "".join("enum class " + key + ": std::uint8_t {" + ",".join(values) + ",};\n"
                        for key, values in s.get("enums", {}).items())
    declarations = "".join("// " + field.get("unit", "").replace(chr(92), "/") + "\n"
                           + f"std::optional<{cpp_type(field)}> {field['name']};\n" for field in fields.values())
    value_body = (f"using types::GeoPosition;\n{enum_code}\n"
                  "// Eigene Fachwerte. Die Rolle legt fest, was ein fehlender Wert bedeutet.\n"
                  f"struct {payload} {{\n{declarations}}};\n")
    body = (f"using types::ObservationResult;\n"
            "// Vollständiger Quellenlesestand, kein Delta; fehlend zieht den Feldbeitrag zurück.\n"
            f"struct {observation} {{ types::SourceObjectKey source_object; std::uint64_t sequence{{}};"
            f"types::SimulationTime observed_at; {payload} {member}; }};\n"
            f"class {sink} {{public:\n{special_members(sink, True)}"
            f"// Synchroner Fachport im Anwendungsthread.\n"
            f"[[nodiscard]] virtual ObservationResult {receive}({observation} observation) = 0;\n}};\n")
    outputs = {f"libs/sim_entities/include/sim/entities/{name}.hpp": header(
        name, ["cstdint", f"sim/entities/{name}Values.hpp",
               "sim/types/Observation.hpp", "sim/types/ObservationResult.hpp"], body, "sim::entities")}
    outputs[f"libs/sim_entities/include/sim/entities/{name}Values.hpp"] = header(
        name + "Values", ["cstdint", "optional", "string", "sim/types/FieldRules.hpp"], value_body, "sim::entities")
    validations = []
    for field in fields.values():
        f, kind = field["name"], field["type"]
        tests = []
        if kind == "real":
            tests.append(f"!types::finite_real(*value.{f})")
        if kind == "geo_position":
            tests.append(f"!types::valid_position(*value.{f})")
        if kind == "text":
            tests.append(f"value.{f}->size() > {field['max_length']}")
        if kind in s.get("enums", {}):
            tests.append(f"!valid_{snake(kind)}(*value.{f})")
        for key, op in [("min", "<"), ("max", ">"), ("max_exclusive", ">=")]:
            if key in field:
                tests.append(f"*value.{f} {op} {cpp_bound(field[key], kind)}")
        if tests:
            validations.append(f"if(value.{f} && (" + " || ".join(tests) + ")) {return false;}\n")
    metadata = "".join("{" + ",".join(json.dumps(field.get(key, ""), ensure_ascii=True)
                                     for key in ["name", "type", "unit"]) + ",},\n" for field in fields.values())
    enum_validators = "".join(
        f"static bool valid_{snake(key)}({key} value) noexcept {{ switch(value){{" +
        "".join(f"case {key}::{member}: " for member in values) + "return true;default:return false;}}\n"
        for key, values in s.get("enums", {}).items())
    visitation = f"template<class Visitor> static void visit_values({payload}& value, Visitor visit){{\n"
    visitation += "".join(f'visit("{field}",value.{field});\n' for field in fields)
    visitation += "}\n"
    rules = (f"struct {name}Rules {{\n"
             f"static constexpr std::array<types::FieldDescription,{len(fields)}> FIELDS" + "{{\n" + metadata + "},};\n"
             f"{enum_validators}\n{visitation}\nstatic bool valid_values([[maybe_unused]] const {payload}& value) noexcept {{"
             + "".join(validations) + "return true;}\n"
             f"static bool valid(const {observation}& observation) noexcept {{return valid_values(observation.{member});}}\n}};")
    outputs[f"libs/sim_entities/include/sim/entities/{name}Rules.hpp"] = header(
        name + "Rules", ["array", f"sim/entities/{name}.hpp"], rules, "sim::entities")
    # Eigenständige Ansicht: Auswahl und Benennung sind ausdrücklich deklariert.
    view_body = f"struct {view} {{types::EntityId entity;std::string label;std::uint64_t revision{{}};\n"
    for mapping in s["view_fields"]:
        kind = cpp_type(fields[mapping["source"]])
        if kind in s.get("enums", {}):
            kind = "entities::" + kind
        view_body += f"PresentedValue<{kind}> {mapping['name']};\n"
    view_body += f"std::string run;\n}};\nclass {reader} {{public:\n{special_members(reader, True)}"
    view_body += f"[[nodiscard]] virtual std::vector<{view}> snapshot() const = 0;\n}};\n"
    view_body += f"class {receiver} {{public:\n{special_members(receiver, True)}"
    view_body += f"// Vollständige Ansicht, synchron im Anwendungsthread; Handler darf nicht mutieren.\n"
    view_body += f"virtual void {notify}({view} view) noexcept = 0;\n}};\n"
    # Präsentationsadapter besuchen die eigene Ansicht samt deklarierter
    # Metadaten. Die Zuordnung darf vom Eingangsfeldnamen abweichen; dieselbe
    # Benennung gilt auch für Planwerte. Keine Qt-Typen im erzeugten Vertrag.
    view_body += f"\nstruct {name}ViewFields {{\n"
    for method, argument, value_key in [
            ('visit_observed', f'const {view}& value', 'name'),
            ('visit_planned', f'const entities::{payload}& value', 'source')]:
        view_body += f'template<class Visitor> static void {method}({argument}, Visitor visit){{\n'
        for mapping in s['view_fields']:
            field = fields[mapping['source']]
            description = ','.join(json.dumps(value, ensure_ascii=True) for value in
                                   [mapping['name'], field['type'], field.get('unit', '')])
            view_body += f'visit(types::FieldDescription{{{description}}},value.{mapping[value_key]});\n'
        view_body += '}\n'
    view_body += '};\n'
    outputs[f"libs/sim_presentation_api/include/sim/presentation/{name}View.hpp"] = header(
        name + "View", ["vector", f"sim/entities/{name}Values.hpp", "sim/types/Identity.hpp",
                       "sim/presentation/PresentedValue.hpp"],
        view_body, "sim::presentation")
    alias = f"using {name}Contribution = Contribution<entities::{observation}>;\n"
    alias += f"using {name}Store = ContributionStore<entities::{observation},entities::{name}Rules>;\n"
    outputs[f"libs/sim_state/include/sim/state/{name}Store.hpp"] = header(
        name + "Store", [f"sim/entities/{name}Rules.hpp", "sim/state/ContributionStore.hpp"], alias, "sim::state")
    app_body = (f"class {app} final : public entities::{sink},public presentation::{reader} {{public:\n"
                f"{app}(std::string run,std::shared_ptr<presentation::{receiver}> sink);\n~{app}() override;\n"
                f"{app}(const {app}&) = delete;\n{app}& operator=(const {app}&) = delete;\n"
                f"{app}({app}&&) = delete;\n{app}& operator=({app}&&) = delete;\n"
                "void register_entity(const types::EntityId& entity,const std::string& label);\n"
                "void begin_source(const types::SourceId& source,types::SourceEpoch epoch);\n"
                "void bind_object(const types::SourceObjectKey& key,const types::EntityId& entity,int priority);\n"
                "void disconnect_source(const types::SourceId& source,types::SourceEpoch epoch);\n"
                "void remove_object(const types::SourceObjectKey& key);\n"
                f"[[nodiscard]] entities::ObservationResult {receive}(entities::{observation} observation) override;\n"
                f"[[nodiscard]] std::vector<presentation::{view}> snapshot() const override;\n"
                "[[nodiscard]] ProjectionStatistics statistics() const;\n"
                "private:struct Impl;std::unique_ptr<Impl> impl_;\n};")
    outputs[f"libs/sim_application/include/sim/application/{app}.hpp"] = header(
        app, ["memory", f"sim/entities/{name}.hpp", f"sim/presentation/{name}View.hpp",
              "sim/application/ProjectionStatistics.hpp"], app_body, "sim::application")
    generated = (f"// Erzeugt aus dem eigenen Schema; keine Feldmechanik von Hand ergänzen.\n"
                 f'#include "ProjectionEngine.hpp"\n#include <sim/application/{app}.hpp>\n'
                 f"#include <sim/entities/{name}Rules.hpp>\nnamespace sim::application {{\nnamespace {{\n"
                 f"struct {name}Schema {{using Observation=entities::{observation};using View=presentation::{view};"
                 f"using Rules=entities::{name}Rules;using Sink=presentation::{receiver};\n"
                 "static View project(View next,const std::vector<detail::ProjectionContribution<Observation>>& inputs){\n")
    for mapping in s["view_fields"]:
        generated += (f"next.{mapping['name']}=detail::select_field(inputs,&Observation::{member},"
                      f"&entities::{payload}::{mapping['source']});\n")
    generated += "return next;}\nstatic bool same_content(const View& a,const View& b){\n"
    for mapping in s["view_fields"]:
        generated += f"if(!(a.{mapping['name']}==b.{mapping['name']})){{return false;}}\n"
    generated += f"return true;}}\nstatic void notify(Sink& sink,View view) noexcept{{sink.{notify}(std::move(view));}}\n"
    generated += f"}};}}\nstruct {app}::Impl : detail::ProjectionEngine<{name}Schema> {{using ProjectionEngine::ProjectionEngine;}};\n"
    generated += (f"{app}::{app}(std::string run,std::shared_ptr<presentation::{receiver}> sink)"
                  ":impl_(std::make_unique<Impl>(std::move(run),std::move(sink))){}\n"
                  f"{app}::~{app}()=default;\n")
    for method, signature, args in [
        ("register_entity", "const types::EntityId& entity,const std::string& label", "entity,label"),
        ("begin_source", "const types::SourceId& source,types::SourceEpoch epoch", "source,epoch"),
        ("bind_object", "const types::SourceObjectKey& key,const types::EntityId& entity,int priority", "key,entity,priority"),
        ("disconnect_source", "const types::SourceId& source,types::SourceEpoch epoch", "source,epoch"),
        ("remove_object", "const types::SourceObjectKey& key", "key"),
    ]:
        generated += f"void {app}::{method}({signature}){{impl_->{method}({args});}}\n"
    generated += (f"entities::ObservationResult {app}::{receive}(entities::{observation} observation)"
                  "{return impl_->on_observation(std::move(observation));}\n"
                  f"std::vector<presentation::{view}> {app}::snapshot() const{{return impl_->snapshot();}}\n"
                  f"ProjectionStatistics {app}::statistics() const{{return impl_->statistics();}}\n}}\n")
    outputs[f"libs/sim_application/src/{app}.cpp"] = generated
    return outputs


def generate(schemas, output, formatter=None):
    outputs = {}
    for schema_path in schemas:
        for name, value in render(json.loads(schema_path.read_text(encoding="utf-8"))).items():
            if name in outputs:
                raise ValueError("Mehrdeutige Ausgabedatei: " + name)
            outputs[name] = value
    for name, value in outputs.items():
        if formatter:
            value = subprocess.run([formatter, "--style=file:" + str(ROOT / ".clang-format")],
                                   input=value, capture_output=True, text=True, check=True).stdout
        path = output / name
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.exists() or path.read_text(encoding="utf-8") != value:
            path.write_text(value, encoding="utf-8", newline="\n")
    return list(outputs)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--schema", type=Path, action="append")
    parser.add_argument("--output", type=Path, default=ROOT)
    parser.add_argument("--formatter")
    args = parser.parse_args()
    manifest_path = ROOT / "schemas/generated.json"
    if args.check:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        for name, expected in {**manifest["inputs"], **manifest["outputs"]}.items():
            if not (ROOT / name).is_file() or digest(ROOT / name) != expected:
                raise SystemExit("Schema oder erzeugter Code geändert: " + name + "; generate_models.py ausführen.")
        expected = sorted(path.relative_to(ROOT).as_posix() for path in (ROOT / "schemas").glob("*.json")
                          if path.name != "generated.json")
        if expected != manifest["schemas"]:
            raise SystemExit("Schemaliste geändert; generate_models.py ausführen.")
        print("PASS: eigene Schemas und erzeugte Dateien sind konsistent.")
        return
    if not args.schema and args.output.resolve() != ROOT:
        parser.error("--output außerhalb des Projekts benötigt --schema")
    schemas = args.schema or sorted(path for path in (ROOT / "schemas").glob("*.json") if path.name != "generated.json")
    formatter = args.formatter or os.environ.get("CLANG_FORMAT") or shutil.which("clang-format-23") or shutil.which("clang-format")
    if not formatter and not args.schema:
        raise SystemExit("clang-format-23 fehlt; im Dev Container oder mit --formatter ausführen.")
    outputs = generate(schemas, args.output, formatter)
    if not args.schema:
        inputs = [ROOT / "scripts/generate_models.py", ROOT / ".clang-format"] + schemas
        manifest = {"schemas": [path.relative_to(ROOT).as_posix() for path in schemas],
                    "inputs": {path.relative_to(ROOT).as_posix(): digest(path) for path in inputs},
                    "outputs": {name: digest(ROOT / name) for name in outputs}}
        manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8", newline="\n")
    print("Erzeugt:", len(outputs), "Dateien aus", len(schemas), "Schemas.")


if __name__ == "__main__":
    main()
