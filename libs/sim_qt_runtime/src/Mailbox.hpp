#ifndef SIM_QT_RUNTIME_MAILBOX_HPP
#define SIM_QT_RUNTIME_MAILBOX_HPP
#include <QMetaObject>
#include <QObject>
#include <deque>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <sim/source/Backend.hpp>

namespace sim::qt_runtime::detail
{
// Qt übernimmt das Wecken, diese Mailbox begrenzt den Speicher. Es wird nur
// ein Drain-Aufruf eingeplant, nicht ein Qt-Event pro einzelner Nachricht.
class Mailbox final : public source::IBackendEventSink, public std::enable_shared_from_this<Mailbox>
{
public:
  using Delivery = std::function<void(source::EventBatch, bool)>;

  Mailbox(QObject& context, std::size_t capacity, Delivery delivery)
    : context_(&context)
    , capacity(capacity)
    , delivery_(std::move(delivery))
  {}

  bool publish(source::BackendEvent event) noexcept override
  {
    try
    {
      const std::scoped_lock lock(mutex_);
      if (closed_)
      {
        return false;
      }
      bool accepted = queue_.size() < capacity;
      if (accepted)
      {
        queue_.push_back(std::move(event));
      }
      else
      {
        // Status/Diagnosen werden nicht unbemerkt überschrieben. Überlast
        // beendet diesen Kanal und wird im Empfängerthread gemeldet.
        queue_.clear();
        overflow_ = true;
        closed_ = true;
      }
      if (!scheduled_)
      {
        scheduled_ = true;
        if (!post_locked())
        {
          return false;
        }
      }
      return accepted;
    }
    catch (...)
    {
      return false;
    } // Keine Exception in einen fremden Producer.
  }

  void close() noexcept
  {
    try
    {
      const std::scoped_lock lock(mutex_);
      closed_ = true;
      overflow_ = false;
      scheduled_ = false;
      queue_.clear();
    }
    catch (...)
    {
      std::terminate();
    }
  }

  source::EventBatch close_and_take()
  {
    const std::scoped_lock lock(mutex_);
    closed_ = true;
    overflow_ = false;
    scheduled_ = false;
    source::EventBatch pending;
    while (!queue_.empty())
    {
      pending.push_back(std::move(queue_.front()));
      queue_.pop_front();
    }
    return pending;
  }

private:
  bool post_locked()
  {
    // Der Lock schützt auch das Einplanen gegen close_and_take(). Nach dessen
    // Rückkehr kann ein verspäteter Producer den QObject-Kontext nicht nutzen.
    auto self = shared_from_this();
    if (QMetaObject::invokeMethod(
          context_,
          [self] {
            self->drain();
          },
          Qt::QueuedConnection))
    {
      return true;
    }
    closed_ = true;
    scheduled_ = false;
    queue_.clear();
    return false;
  }

  void drain()
  {
    source::EventBatch batch;
    bool overflow = false;
    {
      const std::scoped_lock lock(mutex_);
      if (!scheduled_)
      {
        return;
      }
      overflow = overflow_;
      overflow_ = false;
      if (overflow)
      {
        scheduled_ = false;
      }
      else
      {
        constexpr std::size_t budget = 64;
        while (!queue_.empty() && batch.size() < budget)
        {
          batch.push_back(std::move(queue_.front()));
          queue_.pop_front();
        }
      }
    }
    delivery_(std::move(batch), overflow);
    const std::scoped_lock lock(mutex_);
    if (overflow_)
    {
      post_locked();
      return;
    }
    if (closed_)
    {
      scheduled_ = false;
      return;
    }
    if (queue_.empty())
    {
      scheduled_ = false;
    }
    else
    {
      post_locked();
    }
  }

  QObject* context_;
  const std::size_t capacity;
  Delivery delivery_;
  std::mutex mutex_;
  std::deque<source::BackendEvent> queue_;
  bool closed_ = false, overflow_ = false, scheduled_ = false;
};
} // namespace sim::qt_runtime::detail
#endif
