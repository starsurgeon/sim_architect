#ifndef SIM_SEN_DEMO_FIXTURE_HPP
#define SIM_SEN_DEMO_FIXTURE_HPP
#include <memory>
#include <sim/entities/MotionFeed.hpp>

namespace sim::sen_demo
{
class IMotionFixture
{
public:
  IMotionFixture() = default;
  virtual ~IMotionFixture() = default;
  IMotionFixture(const IMotionFixture&) = delete;
  IMotionFixture& operator=(const IMotionFixture&) = delete;
  IMotionFixture(IMotionFixture&&) = delete;
  IMotionFixture& operator=(IMotionFixture&&) = delete;
  // Zustandslos/reentrant: darf im Testworker aufgerufen werden, obwohl das
  // Qt-Wurzelobjekt der Pluginbibliothek im Loader-Thread lebt.
  virtual void run(const std::shared_ptr<entities::IMotionFeedSink>& sink) const = 0;
};

// Endlicher Integrationstest, kein Produktadapter: startet einen eingebetteten
// SEN-TestKernel mit getrennter Testquelle und lesendem Adapter. Erzeugt,
// ändert und entfernt echte Testobjekte und wartet auf den vollständigen Shutdown.
// Im Worker aufrufen. Der Sink muss Übergaben aus SEN-Threads unterstützen.
// Nur eigene Werte verlassen diese Bibliothek; SEN-Header bleiben privat.
void run_motion_fixture(const std::shared_ptr<entities::IMotionFeedSink>& sink);

// Zusätzlicher Testfall mit zwei Bussen und unabhängig beendeter Datenversorgung.
// Derselbe endliche Testport; kein neuer produktiver Plugin-Vertrag.
void run_multibus_fixture(const std::shared_ptr<entities::IMotionFeedSink>& sink);
} // namespace sim::sen_demo
#endif
