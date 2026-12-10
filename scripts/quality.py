#!/usr/bin/env python3
"""Einheitliche Aufrufe für die im Container installierte LLVM-23-Toollinie.

Die Compile-Datenbank kommt weiterhin von GCC 12. clang-tidy benutzt sie nur
für Analyse; dieser Aufruf baut weder ein anderes Produkt noch ändert er Code.
"""
from pathlib import Path
import argparse
import json
import os
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

def tool(env_name, default):
    # Ein Override unterstützt z.B. eine lokale Werkzeuginstallation. CI und
    # Container verwenden immer die dokumentierten, versionierten Programme.
    executable = os.environ.get(env_name) or shutil.which(default)
    if not executable:
        raise RuntimeError(default + ' fehlt. Dev Container neu bauen und darin ausführen.')
    return executable

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['format', 'tidy', 'clangd-check'])
    parser.add_argument('--write', action='store_true', help='Nur format: Dateien tatsächlich formatieren')
    parser.add_argument('--build-dir', default='build/gcc12-debug')
    parser.add_argument('--query-driver', default='/usr/bin/g++-12,/usr/bin/gcc-12')
    args = parser.parse_args()
    if args.write and args.action != 'format':
        parser.error('--write ist nur mit format zulässig')
    if args.action == 'format':
        files = sorted(p for directory in ['libs', 'plugins', 'tests', 'tools', 'apps']
                       for p in (ROOT / directory).rglob('*')
                       if p.suffix in {'.cpp', '.hpp', '.h', '.c'})
        cmd = [tool('CLANG_FORMAT', 'clang-format-23'), '--style=file']
        cmd += ['-i'] if args.write else ['--dry-run', '--Werror']
        print('Analysiere ' + '\n'.join(str(f.relative_to(ROOT)) for f in files), flush=True)
        return subprocess.run(cmd + [str(p) for p in files], cwd=ROOT, check=False).returncode
    build = (ROOT / args.build_dir).resolve()
    if not (build / 'compile_commands.json').is_file():
        raise RuntimeError('Compile-Datenbank fehlt. Zuerst cmake --preset gcc12-debug ausführen.')
    production = [ROOT / 'libs/sim_application/src/VehicleSystemsApplication.cpp',
                  ROOT / 'libs/sim_application/src/MotionWorkspace.cpp',
                  ROOT / 'libs/sim_catalog_adapter/src/ScenarioCatalog.cpp',
                  ROOT / 'tools/scenario_probe/main.cpp',
                  ROOT / 'libs/sim_application/src/MotionApplication.cpp',
                  ROOT / 'tools/motion_probe/main.cpp',
                  ROOT / 'libs/sim_qt_runtime/src/BackendSessionController.cpp',
                  ROOT / 'libs/sim_motion_runtime/src/MotionSessionController.cpp',
                  ROOT / 'libs/sim_qt_presentation/src/MotionWorkspaceModel.cpp',
                  ROOT / 'tools/qt_presentation_probe/main.cpp',
                  ROOT / 'plugins/motion_test/Plugin.cpp',
                  ROOT / 'tools/motion_session_probe/main.cpp',
                  ROOT / 'plugins/test_backend/TestBackend.cpp',
                  ROOT / 'tools/backend_probe/main.cpp']
    # SEN-Quellen nur analysieren, wenn die gewählte Compile-Datenbank die
    # echte SDK-Konfiguration enthält. Der Qt-/Kernbuild bleibt SEN-unabhängig.
    compiled = {Path(row['file']).resolve() for row in json.loads(
        (build / 'compile_commands.json').read_text(encoding='utf-8'))}
    production += [path for path in [ROOT / 'libs/sim_sen_demo_adapter/src/MotionReader.cpp',
                   ROOT / 'tests/support/sen_motion/Fixture.cpp', ROOT / 'tests/support/sen_motion/ScenarioProducer.cpp',
                   ROOT / 'plugins/sen_demo/Plugin.cpp', ROOT / 'plugins/sen_multibus/Plugin.cpp',
                   ROOT / 'plugins/sen_session/Plugin.cpp', ROOT / 'tools/sen_session_probe/main.cpp',
                   ROOT / 'tools/sen_motion_probe/main.cpp', ROOT / 'tests/SenProbeTests.cpp']
                   if path.resolve() in compiled]
    production += [path for path in (ROOT / 'apps/sim_studio').glob('*.cpp') if path.resolve() in compiled]
    # Fehler-Fixtures verletzen absichtlich den Plugin-Vertrag. Sie werden durch
    # Vertragstests geprüft und nicht als Produktionscode lint-bereinigt.
    if args.action == 'tidy':
        executable = tool('CLANG_TIDY', 'clang-tidy-23')
        failed = False
        for source in production:
            print('Analysiere ' + str(source.relative_to(ROOT)), flush=True)
            result = subprocess.run([executable, '-p', str(build),
                                     '--config-file=' + str(ROOT / '.clang-tidy'), str(source)],
                                    cwd=ROOT, check=False)
            failed = failed or result.returncode != 0
        return int(failed)
    # --check soll Parser, Includes und Diagnosen prüfen. Refactoring-Selbsttests
    # (z.B. ExtractFunction auf break/continue) sind keine Projektfehler.
    # Diese Auswahl betrifft nur diesen Diagnoseaufruf, nicht den Editorserver.
    executable = tool('CLANGD', 'clangd-23')
    failed = False
    for source in production:
        result = subprocess.run([executable, '--check=' + str(source), '--tweaks=',
                                 '--compile-commands-dir=' + str(build),
                                 '--query-driver=' + args.query_driver], cwd=ROOT, check=False)
        failed = failed or result.returncode != 0
    return int(failed)

if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError) as error:
        print('Werkzeugfehler: ' + str(error), file=sys.stderr)
        raise SystemExit(2)
