#!/usr/bin/env python3
"""Prüft Qt-Printer in GDB an einem kleinen echten Qt-Programm."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gdb", default="gdb")
    parser.add_argument("--program", type=Path, required=True)
    parser.add_argument("--printers-dir", type=Path)
    args = parser.parse_args()
    env = os.environ.copy()
    if args.printers_dir:
        env["SIM_QT_PRINTERS_DIR"] = str(args.printers_dir.resolve())
    loader = ROOT / "tools/gdb/load_qt_printers.py"
    check = ROOT / "tools/gdb/check_values.py"
    # Separate Dateien vermeiden Shell-Escaping und übergeben keine Befehle
    # über eine zusammengesetzte Shellzeile. GDB erhält feste eigene Pfade.
    commands = ["set pagination off", "set confirm off", "set charset UTF-8",
                "source " + loader.as_posix(), "source " + loader.as_posix(),
                "break qt_pretty_printer_checkpoint", "run", "source " + check.as_posix()]
    with tempfile.TemporaryDirectory(prefix="sim-gdb-check-") as temporary:
        script = Path(temporary) / "check.gdb"
        script.write_text("\n".join(commands) + "\n", encoding="utf-8")
        result = subprocess.run([args.gdb, "-nx", "--batch", "-x", str(script), str(args.program.resolve())],
                                env=env, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=30)
    output = result.stdout + result.stderr
    print(output, end="")
    if result.returncode or "PASS: QString, QByteArray, QStringList und QList<int>" not in output:
        return 1
    # VS Code benutzt GDB/MI-Variablenobjekte. Prüfe deshalb zusätzlich, dass
    # der Client tatsächlich String-/Container-Darstellungen statt Rohfeldern erhält.
    mi_commands = [
        "1-gdb-set mi-async off", "2-gdb-set charset UTF-8",
        "3-interpreter-exec console " + json.dumps("source " + loader.as_posix()),
        "4-enable-pretty-printing", "5-break-insert qt_pretty_printer_checkpoint", "6-exec-run",
        "7-var-create qt_text * values.text", "8-var-create qt_numbers * values.numbers",
        "9-var-list-children --all-values qt_numbers", "10-gdb-exit",
    ]
    mi = subprocess.run([args.gdb, "-nx", "--quiet", "--interpreter=mi2", str(args.program.resolve())],
                        input="\n".join(mi_commands) + "\n", env=env, capture_output=True,
                        text=True, encoding="utf-8", errors="replace", timeout=30)
    lines = mi.stdout.splitlines()
    text_result = next((line for line in lines if line.startswith("7^done")), "")
    list_result = next((line for line in lines if line.startswith("8^done")), "")
    children = next((line for line in lines if line.startswith("9^done")), "")
    if (mi.returncode or 'displayhint="string"' not in text_result or "1200 m" not in text_result
            or 'QList<int>' not in list_result or not children.startswith('9^done,numchild="3",')
            or not all('value="' + str(value) + '"' in children for value in [7, 11, 13])):
        print(mi.stdout + mi.stderr)
        return 1
    print("PASS: GDB/MI liefert Qt-Strings und Container-Kinder an den Debugger-Client")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
