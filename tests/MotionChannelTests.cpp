#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <iostream>
#include <sim/entities/MotionFeed.hpp>
#include <sim/qt_support/detail/TypedQueuedEventChannel.hpp>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace
{
using Channel =
  sim::qt_support::detail::TypedQueuedEventChannel<sim::entities::MotionFeedEvent, sim::entities::IMotionFeedSink>;

void require(bool condition, const char* message)
{
  if (!condition)
  {
    throw std::runtime_error(message);
  }
}

void ordered_delivery()
{
  QObject context;
  QEventLoop loop;
  const auto owner = std::this_thread::get_id();
  bool correct_thread = true;
  std::vector<std::uint64_t> sequences;
  auto channel = std::make_shared<Channel>(context, 100, [&](const auto& batch, bool overflow) {
    correct_thread = correct_thread && std::this_thread::get_id() == owner && !overflow;
    for (const auto& event : batch)
    {
      const auto* sample = std::get_if<sim::entities::MotionObservation>(&event);
      if (sample)
      {
        sequences.push_back(sample->sequence);
      }
    }
    if (sequences.size() == 70)
    {
      loop.quit();
    }
  });
  bool accepted = true;
  std::thread producer([&] {
    for (std::uint64_t i = 1; i <= 70; ++i)
    {
      sim::entities::MotionObservation sample{{{"source"}, 1, "object", 1}, i, {"run", 0}, {}};
      accepted = channel->publish(std::move(sample)) && accepted;
    }
  });
  producer.join();
  QTimer::singleShot(1000, &context, [&loop] {
    loop.exit(1);
  });
  require(loop.exec() == 0, "Typisierter Kanal wurde nicht vollständig zugestellt.");
  channel->close();
  require(accepted && correct_thread && sequences.size() == 70, "Datenverlust oder falscher Zielthread.");
  for (std::size_t i = 0; i < sequences.size(); ++i)
  {
    require(sequences.at(i) == i + 1, "Reihenfolge über zwei Zustellbudgets verändert.");
  }
}

void overflow_and_close()
{
  QObject context;
  QEventLoop loop;
  bool notified = false;
  auto channel = std::make_shared<Channel>(context, 2, [&](const auto& batch, bool overflow) {
    notified = overflow && batch.empty();
    loop.quit();
  });
  const sim::entities::MotionFeedEvent ready = sim::entities::MotionSourceReady{{"source"}, 1};
  require(channel->publish(ready) && channel->publish(ready), "Platz vor Überlast muss verfügbar sein.");
  require(!channel->publish(ready) && !channel->publish(ready), "Überlast muss weitere Annahme schließen.");
  QTimer::singleShot(1000, &context, [&loop] {
    loop.exit(1);
  });
  require(loop.exec() == 0 && notified, "Überlast darf nicht unbemerkt bleiben.");
  channel->close();

  // Ein später Producer darf einen bereits zerstörten QObject nicht benutzen.
  std::shared_ptr<Channel> retained;
  {
    QObject temporary;
    retained = std::make_shared<Channel>(temporary, 2, [](const auto& /*batch*/, bool /*overflow*/) {});
    retained->close();
  }
  require(!retained->publish(ready), "Veröffentlichung nach Kontextende muss abgewiesen werden.");
}
} // namespace

int main(int argc, char** argv)
{
  QCoreApplication application(argc, argv);
  try
  {
    ordered_delivery();
    overflow_and_close();
    std::cout << "PASS: typed motion delivery, order, owner thread, overflow and closed context\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
