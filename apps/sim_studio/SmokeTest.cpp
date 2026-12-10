#include "SmokeTest.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QRawFont>
#include <iostream>
#include <sim/qt_presentation/MotionWorkspaceModel.hpp>
#include <stdexcept>

namespace sim::studio
{
SmokeTest::SmokeTest(DemoSession& session, QQuickWindow& window, QString mode, QString directory)
  : session_(session)
  , window_(window)
  , mode_(std::move(mode))
  , directory_(std::move(directory))
{
  const auto font = QRawFont::fromFont(QGuiApplication::font());
  if (!font.isValid() || !font.supportsCharacter(QChar(u'A')) || !font.supportsCharacter(QChar(u'ö')) ||
      !font.supportsCharacter(QChar(u'—')))
  {
    throw std::runtime_error("Die Offscreen-Anzeige benötigt eine lesbare Schrift mit deutschen Zeichen.");
  }
  QObject::connect(&poll_, &QTimer::timeout, this, [this] {
    tick();
  });
  QObject::connect(&session_, &DemoSession::close_ready, this, [this] {
    closing();
  });
  elapsed_.start();
  poll_.start(30);
}

bool SmokeTest::succeeded() const noexcept
{
  return passed_ && !failed_;
}

QObject* SmokeTest::object(const char* name) const
{
  auto* item = window_.findChild<QObject*>(QString::fromLatin1(name));
  if (item == nullptr)
  {
    throw std::runtime_error("QML-Testobjekt fehlt.");
  }
  return item;
}

QString SmokeTest::text(const char* name) const
{
  return object(name)->property("text").toString();
}

void SmokeTest::snapshot(const QString& name)
{
  if (directory_.isEmpty())
  {
    return;
  }
  if (!QDir().mkpath(directory_))
  {
    throw std::runtime_error("Bildverzeichnis konnte nicht erstellt werden.");
  }
  const auto image = window_.grabWindow();
  if (image.isNull() || image.width() < 900 || !image.save(QDir(directory_).filePath(name + ".png")))
  {
    throw std::runtime_error("QML-Fenster konnte nicht gerendert/gespeichert werden.");
  }
}

void SmokeTest::pass()
{
  passed_ = true;
  poll_.stop();
  QCoreApplication::quit();
}

void SmokeTest::fail(const QString& message)
{
  failed_ = true;
  poll_.stop();
  std::cerr << "QML test failed: " << message.toStdString() << '\n';
  QCoreApplication::exit(1);
}

void SmokeTest::closing()
try
{
  if (mode_ != "close" || phase_ != 1)
  {
    return;
  }
  using Model = qt_presentation::MotionWorkspaceModel;
  const auto* model = qobject_cast<Model*>(session_.motion_model());
  if (model == nullptr || !model->is_finished() || session_.running() || text("dataStateText") != "Veraltet")
  {
    fail("Fenster wurde vor dem Qt-Modellabschluss beendet.");
    return;
  }
  snapshot("closed-after-drain");
  pass();
}
catch (const std::exception& error)
{
  fail(QString::fromUtf8(error.what()));
}

void SmokeTest::tick()
{
  try
  {
    using Model = qt_presentation::MotionWorkspaceModel;
    const auto* model = qobject_cast<Model*>(session_.motion_model());
    if (model == nullptr || elapsed_.elapsed() > 12000)
    {
      fail("Oberflächen-/Modell-Timeout.");
      return;
    }
    if (model->rowCount() != 3 || !window_.isExposed())
    {
      return;
    }
    if (mode_ == "failure")
    {
      if (!session_.error_text().isEmpty() && model->is_finished() && !text("errorBanner").isEmpty())
      {
        snapshot("startup-failure");
        pass();
      }
      return;
    }
    const auto observed =
      model->data(model->index(0), Model::Role::ObservedRole).toMap().value("altitude_msl_m").toMap();
    if (phase_ == 0)
    {
      first_observation(observed);
    }
    else if (mode_ != "close")
    {
      if (phase_ <= 2)
      {
        selection();
      }
      else if (phase_ == 3)
      {
        completed(model->is_finished(), model->delivery_failed());
      }
      else
      {
        restarted(observed, model->is_finished());
      }
    }
  }
  catch (const std::exception& error)
  {
    fail(QString::fromUtf8(error.what()));
  }
}

void SmokeTest::first_observation(const QVariantMap& observed)
{
  if (observed.value("state") != "available" || observed.value("value").toDouble() < 1510)
  {
    return;
  }
  if (text("plannedAltitude") != "1.200" || text("observedAltitude") == "—")
  {
    fail("Live-/Planungsbindung fehlt.");
    return;
  }
  snapshot("workspace-live");
  phase_ = 1;
  if (mode_ == "close")
  {
    window_.close();
  }
  else
  {
    object("objectList")->setProperty("currentIndex", 1);
  }
}

void SmokeTest::selection()
{
  if (phase_ == 1)
  {
    if (text("observedAltitude") != "—" || text("plannedAltitude") != "1.750")
    {
      fail("Planung wurde als Beobachtung dargestellt.");
      return;
    }
    snapshot("planning-only");
    object("objectList")->setProperty("currentIndex", 0);
    window_.resize(980, 720);
    phase_ = 2;
  }
  else
  {
    snapshot("workspace-compact");
    window_.resize(1280, 820);
    phase_ = 3;
  }
}

void SmokeTest::completed(bool finished, bool delivery_failed)
{
  if (session_.running() || !finished)
  {
    return;
  }
  if (text("observedAltitude") != "1.570" || text("plannedAltitude") != "1.200" ||
      text("dataStateText") != "Veraltet" || delivery_failed)
  {
    fail("Letzter Anzeigezustand ist inkonsistent.");
    return;
  }
  snapshot("workspace-stale");
  phase_ = 4;
  // Das echte QML-onClicked wird ausgeführt: neuer Lauf, neues Modell.
  QMetaObject::invokeMethod(object("startDemo"), "clicked", Qt::DirectConnection);
}

void SmokeTest::restarted(const QVariantMap& observed, bool finished)
{
  if (phase_ == 4 && session_.running() && observed.value("state") == "available" &&
      observed.value("value").toDouble() >= 1510)
  {
    phase_ = 5;
    QMetaObject::invokeMethod(object("stopDemo"), "clicked", Qt::DirectConnection);
    return;
  }
  if (phase_ == 5 && !session_.running() && finished)
  {
    if (text("dataStateText") != "Veraltet" || text("plannedAltitude") != "1.200" ||
        observed.value("value").toDouble() >= 1570)
    {
      fail("Neustart/Anhalten hat nicht vorzeitig und geordnet abgeschlossen.");
      return;
    }
    snapshot("restarted-and-stopped");
    pass();
  }
}
} // namespace sim::studio
