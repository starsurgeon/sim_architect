"""In GDB mit source laden, nicht mit dem normalen Python-Interpreter."""
import os
from pathlib import Path
import sys
import gdb


def register_qt_printers():
    # System-gdbinit und VS Code dürfen denselben Loader verwenden. Eine zweite
    # Registrierung würde die Suche nur verdoppeln und Diagnosen erschweren.
    if getattr(gdb, "_sim_architect_qt_printer", None) is not None:
        return
    here = Path(__file__).resolve().parent
    override = os.environ.get("SIM_QT_PRINTERS_DIR")
    candidates = [Path(override)] if override else [
        here.parents[1] / "build/debugger/qt-printers",
        here / "qt-printers",
        Path("/opt/sim-debug/qt-printers"),
    ]
    printer_dir = next((path.resolve() for path in candidates if (path / "qt.py").is_file()), None)
    if printer_dir is None:
        raise gdb.GdbError("Qt-Printer fehlen. Container neu bauen oder tools/gdb/install_printers.py ausführen.")
    existing = sys.modules.get("qt")
    if existing is not None and Path(getattr(existing, "__file__", "")).resolve() != printer_dir / "qt.py":
        raise gdb.GdbError("Andere Qt-Printer bereits geladen; GDB mit der gewünschten Konfiguration neu starten.")
    sys.path.insert(0, str(printer_dir))
    from qt import register_qt_printers as register_upstream
    register_upstream(None)
    lookup = gdb.pretty_printers[-1]
    lookup.name = "sim-qt"
    lookup.enabled = True
    gdb._sim_architect_qt_printer = lookup
    gdb.execute("set print pretty on")


register_qt_printers()
