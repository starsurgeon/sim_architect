#include "DemoSession.hpp"
#include "SmokeTest.hpp"

#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlExtensionPlugin>
#include <QQuickStyle>
#include <QTimer>
#include <iostream>
#include <stdexcept>

Q_IMPORT_QML_PLUGIN(SimUiPlugin)

namespace
{
QString plugin_file()
{
  const QDir directory(QCoreApplication::applicationDirPath());
  const auto build = directory.filePath("../plugins/" SIM_DEMO_PLUGIN_FILE);
  return QFileInfo::exists(build) ? build : directory.filePath("../lib/sim/plugins/" SIM_DEMO_PLUGIN_FILE);
}

struct CommandOptions
{
  sim::studio::DemoOptions demo;
  QString mode;
  QString snapshots;
};

CommandOptions parse_options(const QCoreApplication& app)
{
  QCommandLineParser parser;
  parser.addHelpOption();
  parser.addOptions({
    {"plugin", "Pfad zum regulären Bewegungs-Testplugin.", "file", plugin_file()},
    {
      "catalog",
      "Lokaler Szenariokatalog.",
      "file",
      QDir(QCoreApplication::applicationDirPath()).filePath("../share/sim/examples/scenario-ui.json"),
    },
    {"test-mode", "Oberflächentest: normal, close oder failure.", "mode"},
    {"snapshot-dir", "Testbilder in diesem Verzeichnis ablegen.", "directory"},
  });
  parser.process(app);
  const auto mode = parser.value("test-mode");
  if (!mode.isEmpty() && mode != "normal" && mode != "close" && mode != "failure")
  {
    throw std::invalid_argument("Unbekannter QML-Testmodus.");
  }
  sim::studio::DemoOptions options{parser.value("plugin"), parser.value("catalog"), mode.isEmpty() ? 100U : 50U};
  if (mode == "failure")
  {
    options.plugin += ".missing";
  }
  return {std::move(options), mode, parser.value("snapshot-dir")};
}

int run(QGuiApplication& app, CommandOptions options)
{
  sim::studio::DemoSession session(std::move(options.demo));
  QObject::connect(&session, &sim::studio::DemoSession::close_ready, &app, &QCoreApplication::quit);
  bool qml_warning = false;
  QQmlApplicationEngine engine;
  QObject::connect(&engine, &QQmlEngine::warnings, &app, [&](const auto&) {
    qml_warning = true;
  });
  QQmlEngine::setObjectOwnership(&session, QQmlEngine::CppOwnership);
  engine.setInitialProperties({{"sessionController", QVariant::fromValue(&session)}});
  engine.loadFromModule("Sim.Ui", "Main");
  if (engine.rootObjects().isEmpty())
  {
    return 1;
  }
  auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().front());
  if (window == nullptr)
  {
    throw std::runtime_error("QML-Wurzel ist kein Fenster.");
  }
  std::unique_ptr<sim::studio::SmokeTest> test;
  if (!options.mode.isEmpty())
  {
    test = std::make_unique<sim::studio::SmokeTest>(session, *window, options.mode, options.snapshots);
  }
  QTimer::singleShot(0, &session, &sim::studio::DemoSession::start_demo);
  const int result = QGuiApplication::exec();
  if (test)
  {
    if (!test->succeeded() || qml_warning)
    {
      return 1;
    }
    std::cout << "PASS: QML " << options.mode.toStdString() << "; actual bindings, rendering and lifecycle verified\n";
  }
  return result;
}
} // namespace

int main(int argc, char** argv)
{
  if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND"))
  {
    qputenv("QT_QUICK_BACKEND", "software");
  }
  QGuiApplication app(argc, argv);
  QCoreApplication::setApplicationName("SE Studio");
  QFont ui_font;
  // Lesbare Standards auf Windows und im Debian-Container. Schriften werden
  // vom System verwendet und nicht als zusätzliche Binärdateien mitgeliefert.
  ui_font.setFamilies({"Segoe UI", "DejaVu Sans", "Sans Serif"});
  ui_font.setPointSize(10);
  QGuiApplication::setFont(ui_font);
  QQuickStyle::setStyle("Basic");
  try
  {
    return run(app, parse_options(app));
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
