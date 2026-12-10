#ifndef SIM_STUDIO_SMOKE_TEST_HPP
#define SIM_STUDIO_SMOKE_TEST_HPP
#include "DemoSession.hpp"

#include <QElapsedTimer>
#include <QQuickWindow>
#include <QTimer>
#include <QVariantMap>

namespace sim::studio
{
// Testtreiber für die tatsächlich geladene und gerenderte QML-Oberfläche.
// Er gehört zum Executable, nicht zu Fachkern oder wiederverwendbarem Modell.
class SmokeTest final : public QObject
{
public:
  SmokeTest(DemoSession& session, QQuickWindow& window, QString mode, QString directory);
  [[nodiscard]] bool succeeded() const noexcept;

private:
  void tick();
  void closing();
  void first_observation(const QVariantMap& observed);
  void selection();
  void completed(bool finished, bool delivery_failed);
  void restarted(const QVariantMap& observed, bool finished);
  [[nodiscard]] QObject* object(const char* name) const;
  void snapshot(const QString& name);
  void pass();
  void fail(const QString& message);
  [[nodiscard]] QString text(const char* name) const;
  DemoSession& session_;
  QQuickWindow& window_;
  QString mode_, directory_;
  QTimer poll_;
  QElapsedTimer elapsed_;
  int phase_{};
  bool passed_{}, failed_{};
};
} // namespace sim::studio
#endif
