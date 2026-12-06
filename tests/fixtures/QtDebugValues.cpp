#include <QByteArray>
#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>

namespace
{
struct QtDebugValues
{
  QString text;
  QByteArray bytes;
  QStringList names;
  QList<int> numbers;
};
} // namespace

// Ein benannter Haltepunkt mit lebenden, nicht wegoptimierten Werten. Der
// GDB-Prüflauf hält hier und testet die tatsächlichen Printer am Prozessspeicher.
[[nodiscard]] int qt_pretty_printer_checkpoint(const QtDebugValues& values)
{
  return static_cast<int>(values.numbers.isEmpty());
}

int main(int argc, char** argv)
{
  QCoreApplication app(argc, argv);
  const QtDebugValues values{
    QStringLiteral("Höhe 1200 m"),
    QByteArrayLiteral("SEN"),
    QStringList{QStringLiteral("alpha"), QStringLiteral("bravo")},
    QList<int>{7, 11, 13},
  };
  return qt_pretty_printer_checkpoint(values);
}
