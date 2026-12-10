#ifndef SIM_QT_PRESENTATION_MOTION_WORKSPACE_MODEL_HPP
#define SIM_QT_PRESENTATION_MOTION_WORKSPACE_MODEL_HPP
#include <QAbstractListModel>
#include <cstdint>
#include <memory>
#include <sim/presentation/MotionWorkspaceView.hpp>

namespace sim::qt_presentation
{
// Qt-seitige Kopie eigener Präsentationsansichten, kein Zugriff auf Application,
// Runtime oder Backend. Das Modell gehört in den späteren GUI-Thread.
class MotionWorkspaceModel final : public QAbstractListModel
{
  Q_OBJECT
  Q_PROPERTY(QString runId READ run_id CONSTANT)
  Q_PROPERTY(bool deliveryFailed READ delivery_failed NOTIFY delivery_failed_changed)
  Q_PROPERTY(bool inputFinished READ is_finished NOTIFY finished)
public:
  enum class Role : std::uint16_t
  {
    EntityIdRole = Qt::UserRole + 1,
    RunIdRole,
    LabelRole,
    ObservedRole,
    PlannedRole,
    HasPlanRole,
    PlanOriginRole,
    RevisionRole,
  };
  Q_ENUM(Role)

  explicit MotionWorkspaceModel(std::string run, QObject* parent = nullptr, std::size_t queue_capacity = 4096);
  ~MotionWorkspaceModel() override;
  MotionWorkspaceModel(const MotionWorkspaceModel&) = delete;
  MotionWorkspaceModel& operator=(const MotionWorkspaceModel&) = delete;
  MotionWorkspaceModel(MotionWorkspaceModel&&) = delete;
  MotionWorkspaceModel& operator=(MotionWorkspaceModel&&) = delete;

  [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
  [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

  [[nodiscard]] QVariant data(const QModelIndex& index, Role role) const
  {
    return data(index, static_cast<int>(role));
  }

  [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
  [[nodiscard]] QString run_id() const;
  [[nodiscard]] bool delivery_failed() const;
  [[nodiscard]] bool is_finished() const;

  // Im Modellthread holen, dann dem Anwendungskern übergeben. Die Senke nimmt
  // eigene Kopien aus dessen Thread an und darf das Modell überleben.
  [[nodiscard]] std::shared_ptr<presentation::IMotionWorkspaceSink> sink() const;
  // Erst alle Kern-Schreiber beenden. Asynchroner finaler Drain; finished ist
  // die Qt-Modell-Barriere. Destruktion dagegen verwirft wartende Ansichten.
  void finish();
signals:
  void delivery_failed_changed();
  void finished();

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
} // namespace sim::qt_presentation
#endif
