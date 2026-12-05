#include <QObject>
#include <sim/qt_plugin/BackendPlugin.hpp>

class WrongPlugin final : public QObject
{
  Q_OBJECT
#if defined(SIM_FIXTURE_wrong_iid)
  Q_PLUGIN_METADATA(IID "org.simarchitect.Unrelated/1.0" FILE "compatible.json")
#elif defined(SIM_FIXTURE_wrong_version)
  Q_PLUGIN_METADATA(IID SIM_BACKEND_FACTORY_IID FILE "incompatible.json")
#else
  // Passende Metadaten allein reichen nicht: das Interface fehlt absichtlich.
  Q_PLUGIN_METADATA(IID SIM_BACKEND_FACTORY_IID FILE "compatible.json")
#endif
};

#include "WrongPlugin.moc"
