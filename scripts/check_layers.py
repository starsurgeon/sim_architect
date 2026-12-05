#!/usr/bin/env python3
"""Prüft eigene Vertragsgrenzen und Laufzeitkopplung ohne Qt-Build."""
from pathlib import Path
import re
root = Path(__file__).resolve().parents[1]
allowed = {
    'sim_types': set(),
    'sim_source_api': {'sim_types'},
    'sim_qt_plugin_api': {'sim_source_api', 'sim_types'},
    'sim_qt_runtime': {'sim_source_api', 'sim_types'},
}
headers = {}
for library in allowed:
    for path in (root / 'libs' / library / 'include').rglob('*.hpp'):
        headers[path.relative_to(root / 'libs' / library / 'include').as_posix()] = (library, path)
for library in allowed:
    for path in (root / 'libs' / library / 'include').rglob('*.hpp'):
        for name in re.findall(r'#include\s*[<"]([^>"]+)[>"]', path.read_text(encoding='utf-8')):
            assert not name.startswith(('sen/', 'stl/')), (path, name)
            if library in {'sim_types', 'sim_source_api'}:
                assert not name.startswith(('Q', 'Qt')), (path, name)
            if name in headers:
                dependency = headers[name][0]
                assert dependency == library or dependency in allowed[library], (library, dependency)
cmake = (root / 'CMakeLists.txt').read_text(encoding='utf-8')
for target in ['sim_types', 'sim_source_api']:
    for dependencies in re.findall(r'target_link_libraries\(' + target + r'\s+([^)]*)\)', cmake):
        assert 'Qt' not in dependencies and 'sen' not in dependencies
line = next(x for x in cmake.splitlines() if x.startswith('target_link_libraries(sim-backend-probe'))
assert 'sim_backend_test' not in line
api = (root / 'libs/sim_source_api/include/sim/source/Backend.hpp').read_text(encoding='utf-8')
assert not re.search(r'virtual\s+[^;]*\bpoll\s*\(', api)
assert not (root / 'libs/sim_plugin_api/include/sim/plugin/abi.h').exists()
print('PASS: Qt-free contracts, isolated Qt runtime, dynamic backend loading, no public poll/C ABI.')
