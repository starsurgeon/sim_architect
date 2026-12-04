#!/usr/bin/env python3
"""Prüft die Header-Grenzen, ohne Qt, SEN oder ein Plugin auszuführen."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
allowed={
 'sim_types':set(),
 'sim_source_api':{'sim_types'},
 'sim_plugin_api':set(),
 'sim_plugin_host':{'sim_source_api','sim_types'},
}
headers={}
for library in allowed:
    for path in (root/'libs'/library/'include').rglob('*'):
        if path.suffix in {'.h','.hpp'}:headers[path.relative_to(root/'libs'/library/'include').as_posix()]=(library,path)
for library in allowed:
    for path in (root/'libs'/library/'include').rglob('*'):
        if path.suffix not in {'.h','.hpp'}:continue
        for name in re.findall(r'#include\s*[<"]([^>"]+)[>"]',path.read_text(encoding='utf-8')):
            assert not name.startswith(('Q','sen/','stl/')), (path,name)
            if name in headers:
                dependency=headers[name][0]
                assert dependency==library or dependency in allowed[library],(library,dependency)
# Die ausführbare Probe bekommt ein Backend ausschließlich zur Laufzeit.
cmake=(root/'CMakeLists.txt').read_text(encoding='utf-8')
line=next(x for x in cmake.splitlines() if x.startswith('target_link_libraries(sim-backend-probe'))
assert 'sim_backend_test' not in line
print('PASS: public headers respect their layer boundaries; probe does not link a concrete backend.')
