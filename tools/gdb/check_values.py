"""Läuft im eingebetteten GDB-Python am Haltepunkt der Qt-Testwerte."""
import gdb


def visualizer(expression):
    value = gdb.parse_and_eval(expression)
    printer = gdb.default_visualizer(value)
    if printer is None:
        raise gdb.GdbError("Kein Qt-Printer für " + expression)
    return printer


text = visualizer("values.text")
assert text.to_string() == "Höhe 1200 m", text.to_string()
byte_array = visualizer("values.bytes")
assert byte_array.to_string() == "SEN", byte_array.to_string()
names = visualizer("values.names")
name_values = [gdb.default_visualizer(value).to_string() for _, value in names.children()]
assert name_values == ["alpha", "bravo"], name_values
numbers = visualizer("values.numbers")
number_values = [int(value) for _, value in numbers.children()]
assert number_values == [7, 11, 13], number_values
assert getattr(gdb, "_sim_architect_qt_printer", None) is not None
print("PASS: QString, QByteArray, QStringList und QList<int> mit echten GDB-Printern")
