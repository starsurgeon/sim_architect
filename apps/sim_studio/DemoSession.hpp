#ifndef SIM_STUDIO_DEMO_SESSION_HPP
#define SIM_STUDIO_DEMO_SESSION_HPP
#include <QAbstractItemModel>
#include <QObject>
#include <QString>
#include <memory>

namespace sim::studio
{
struct DemoOptions
{
  QString plugin;
  QString catalog;
  unsigned interval_ms{100};
};

// App-spezifische Composition Root. QML erhält nur Anzeigezustand und
// Demo-Lebenszyklusaktionen; keine Backend-Session und keinen Fachkern.
class DemoSession final : public QObject
{
  Q_OBJECT
  Q_PROPERTY(QAbstractItemModel* motionModel READ motion_model NOTIFY motion_model_changed)
  Q_PROPERTY(bool running READ running NOTIFY state_changed)
  Q_PROPERTY(QString statusText READ status_text NOTIFY state_changed)
  Q_PROPERTY(QString errorText READ error_text NOTIFY state_changed)
public:
  explicit DemoSession(DemoOptions options, QObject* parent = nullptr);
  ~DemoSession() override;
  DemoSession(const DemoSession&) = delete;
  DemoSession& operator=(const DemoSession&) = delete;
  DemoSession(DemoSession&&) = delete;
  DemoSession& operator=(DemoSession&&) = delete;
  [[nodiscard]] QAbstractItemModel* motion_model() const;
  [[nodiscard]] bool running() const;
  [[nodiscard]] QString status_text() const;
  [[nodiscard]] QString error_text() const;
  Q_INVOKABLE void start_demo();
  Q_INVOKABLE void stop_demo();
  Q_INVOKABLE void request_close();
signals:
  void motion_model_changed();
  void state_changed();
  void close_ready();

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
} // namespace sim::studio
#endif
