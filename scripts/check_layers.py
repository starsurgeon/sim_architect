#!/usr/bin/env python3
"""Prüft eigene Vertragsgrenzen und Laufzeitkopplung ohne Qt-Build."""
from pathlib import Path
import re
root = Path(__file__).resolve().parents[1]
allowed = {
    'sim_types': set(),
    'sim_source_api': {'sim_types'},
    'sim_entities': {'sim_types'},
    'sim_presentation_api': {'sim_types', 'sim_entities'},
    'sim_state': {'sim_types', 'sim_entities'},
    'sim_application': {'sim_types', 'sim_entities', 'sim_presentation_api'},
    'sim_catalog_adapter': {'sim_types', 'sim_entities'},
    'sim_sen_demo_adapter': {'sim_types', 'sim_entities'},
    'sim_qt_plugin_api': {'sim_source_api', 'sim_types'},
    'sim_qt_runtime': {'sim_source_api', 'sim_types'},
    'sim_motion_runtime': {'sim_qt_runtime', 'sim_source_api', 'sim_entities', 'sim_types'},
    'sim_qt_support': set(),
    'sim_qt_presentation': {'sim_presentation_api', 'sim_entities', 'sim_types'},
}
headers = {}
for library in allowed:
    for path in (root / 'libs' / library / 'include').rglob('*.hpp'):
        headers[path.relative_to(root / 'libs' / library / 'include').as_posix()] = (library, path)
for library in allowed:
    for path in (root / 'libs' / library / 'include').rglob('*.hpp'):
        for name in re.findall(r'#include\s*[<"]([^>"]+)[>"]', path.read_text(encoding='utf-8')):
            assert not name.startswith(('sen/', 'stl/')), (path, name)
            if library not in {'sim_qt_plugin_api', 'sim_qt_runtime', 'sim_motion_runtime', 'sim_qt_support', 'sim_qt_presentation'}:
                assert not name.startswith(('Q', 'Qt')), (path, name)
            if name in headers:
                dependency = headers[name][0]
                assert dependency == library or dependency in allowed[library], (library, dependency)
# Werte und Präsentationsrollen dürfen auch transitiv keinen technischen
# Quellenumschlag einschließen. Eigene Herkunftskennungen bleiben erlaubt.
def closure(name, visited=None):
    visited = set() if visited is None else visited
    if name not in headers or name in visited:
        return visited
    visited.add(name)
    for dependency in re.findall(r'#include\s*[<"]([^>"]+)[>"]', headers[name][1].read_text(encoding='utf-8')):
        closure(dependency, visited)
    return visited

for name in headers:
    if name.endswith('Values.hpp') or name in {
            'sim/entities/MotionPlan.hpp', 'sim/presentation/MotionWorkspaceView.hpp'}:
        assert 'sim/types/Observation.hpp' not in closure(name), name
cmake = (root / 'CMakeLists.txt').read_text(encoding='utf-8')
for target in ['sim_types', 'sim_source_api', 'sim_entities', 'sim_presentation_api', 'sim_state', 'sim_application']:
    for dependencies in re.findall(r'target_link_libraries\(' + target + r'\s+([^)]*)\)', cmake):
        assert not any(item.startswith(('Qt', 'sen::', 'sen_')) for item in dependencies.split()), (target, dependencies)
line = next(x for x in cmake.splitlines() if x.lstrip().startswith('target_link_libraries(sim-backend-probe'))
assert 'sim_backend_test' not in line
api = (root / 'libs/sim_source_api/include/sim/source/Backend.hpp').read_text(encoding='utf-8')
assert not re.search(r'virtual\s+[^;]*\bpoll\s*\(', api)
assert not (root / 'libs/sim_plugin_api/include/sim/plugin/abi.h').exists()
for library in ['sim_types', 'sim_source_api', 'sim_entities', 'sim_state', 'sim_application', 'sim_presentation_api']:
    for path in (root / 'libs' / library).rglob('*.cpp'):
        for name in re.findall(r'#include\s*[<" ]([^>"]+)[>"]', path.read_text(encoding='utf-8')):
            assert not name.startswith(('Q', 'Qt', 'sen/', 'stl/')), (path, name)
assert 'MotionObservation' not in api
# Der Qt-Adapter konsumiert nur eigene Präsentationsverträge; selbst seine
# Implementierung darf weder den Datenkern aufrufen noch Backends steuern.
for path in (root / 'libs/sim_qt_presentation').rglob('*'):
    if path.suffix in {'.cpp', '.hpp'}:
        assert not re.search(r'#include\s*[<"]sim/(?:application|state|source|qt_runtime|motion_runtime|sen)',
                             path.read_text(encoding='utf-8')), path
links = re.search(r'target_link_libraries\(sim_qt_presentation\s+([^)]*)\)', cmake).group(1)
assert not any(item.startswith(('sen', 'sim_qt_runtime', 'sim_motion_runtime', 'sim_application', 'sim_source_api'))
               for item in links.split()), links
ui_probe_links = re.search(r'target_link_libraries\(sim-qt-presentation-probe\s+([^)]*)\)', cmake).group(1)
assert 'sim_motion_test' not in ui_probe_links and 'sen::' not in ui_probe_links, ui_probe_links
# Das UI-Modul zeichnet nur. Die bewusste Verdrahtung bleibt in der Anwendung;
# kein Import darf QML an ein Backend oder einen Fachkern-Header koppeln.
qml_cmake = (root / 'cmake/QmlApplication.cmake').read_text(encoding='utf-8')
qml_links = re.search(r'target_link_libraries\(sim_qml_ui\s+([^)]*)\)', qml_cmake).group(1)
assert not any(item.startswith(('sim_', 'sen::')) for item in qml_links.split()), qml_links
for path in (root / 'libs/sim_qml_ui/qml').glob('*'):
    if path.suffix in {'.qml', '.js'}:
        assert not re.search(r'^\s*import\s+.*(?:Backend|Sen|Application|MotionRuntime)',
                             path.read_text(encoding='utf-8'), re.M), path
app_links = re.search(r'target_link_libraries\(sim-studio\s+([^)]*)\)', qml_cmake).group(1)
assert 'sim_motion_test' not in app_links and 'sen::' not in app_links, app_links
runtime = (root / 'libs/sim_qt_runtime/include/sim/qt_runtime/BackendSessionController.hpp').read_text(encoding='utf-8')
assert 'sim/entities/' not in runtime  # Der generische Controller bleibt fachneutral.
motion_links = re.search(r'target_link_libraries\(sim-motion-session-probe\s+([^)]*)\)', cmake).group(1)
assert 'sim_motion_test' not in motion_links and 'sen::' not in motion_links, motion_links
# Die SEN-Referenzprobe lädt das Modul und konsumiert nur dessen eigenes API.
# Sie darf auch über die Build-Abhängigkeiten nicht an SEN gekoppelt werden.
sen_cmake = (root / 'cmake/SenIntegration.cmake').read_text(encoding='utf-8')
host_links = re.search(r'target_link_libraries\(sim-sen-motion-probe\s+([^)]*)\)', sen_cmake).group(1)
session_links = re.search(r'target_link_libraries\(sim-sen-session-probe\s+([^)]*)\)', sen_cmake).group(1)
for dependencies in [host_links, session_links]:
    assert not any(item.startswith(('sen::', 'sim_sen_demo_adapter', 'sim_sen_demo_model',
                                    'sim_sen_demo_fixture', 'sim_sen_demo_plugin',
                                    'sim_sen_multibus_plugin', 'sim_sen_session_plugin'))
                   for item in dependencies.split()), dependencies
# Testsimulation und lesender Adapter sind verschiedene Bibliotheken. Die
# Abhängigkeit zeigt von der Fixture zum Reader, niemals in die Gegenrichtung.
reader_links = re.search(r'target_link_libraries\(sim_sen_demo_adapter\s+([^)]*)\)', sen_cmake).group(1)
assert not any(item.startswith(('Qt', 'sim_sen_demo_fixture', 'sim_sen_demo_plugin'))
               for item in reader_links.split()), reader_links
reader_sources = re.search(r'add_library\(sim_sen_demo_adapter\s+([^)]*)\)', sen_cmake).group(1)
assert 'tests/' not in reader_sources, reader_sources
for path in (root / 'libs/sim_sen_demo_adapter/src').glob('*'):
    if path.suffix not in {'.cpp', '.hpp'}:
        continue
    # Erklärende Kommentare dürfen die ausgeschlossenen Mechanismen benennen.
    text = re.sub(r'//[^\n]*|/\*.*?\*/', '', path.read_text(encoding='utf-8'), flags=re.S)
    assert not re.search(r'\b(?:TestKernel|AircraftBase|setNext\w*)\b', text), path
    assert not re.search(r'#include\s*[<"][^>"]*(?:ScenarioProducer|Fixture)', text), path
print('PASS: Qt/SEN-free motion core and contracts; isolated Qt runtime; dynamic backend loading; separate domain feed.')
