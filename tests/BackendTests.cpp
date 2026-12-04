#include <iostream>
#include <sim/plugin_host/PluginHost.hpp>
#include <thread>
#include <vector>
using namespace sim;

namespace
{
int checks = 0;

void check(bool value, const char* text)
{
  ++checks;
  if (!value)
    throw std::runtime_error(text);
}

template <class F> void rejects(F&& operation, const char* text)
{
  bool rejected = false;
  try
  {
    operation();
  }
  catch (const std::exception&)
  {
    rejected = true;
  }
  check(rejected, text);
}

class Observer : public source::IBackendObserver
{
public:
  std::vector<source::SourceStatus> statuses;
  std::vector<source::Diagnostic> diagnostics;
  bool throw_now = false;
  std::thread::id called_on;

  void on_status(const source::SourceStatus& s) override
  {
    called_on = std::this_thread::get_id();
    if (throw_now)
      throw std::runtime_error("observer failure");
    statuses.push_back(s);
  }

  void on_diagnostic(const source::Diagnostic& d) override
  {
    called_on = std::this_thread::get_id();
    if (throw_now)
      throw std::runtime_error("observer failure");
    diagnostics.push_back(d);
  }
};
} // namespace

int main(int argc, char** argv)
{
  try
  {
    check(argc == 11, "fixture arguments");
    plugin_host::PluginHost host;
    Observer observer;
    auto backend = host.create(std::filesystem::u8path(argv[1]), {{"alpha"}, {}});
    check(backend->descriptor().plugin_id == "sim.backend.test", "descriptor copied");
    check(backend->status().state == source::SourceState::Created, "initial state");
    rejects(
      [&] {
        backend->poll();
      },
      "poll before start rejected");
    backend->start(observer);
    check(observer.statuses.empty(), "start does not callback");
    check(backend->status().state == source::SourceState::Starting, "starting state");
    rejects(
      [&] {
        backend->start(observer);
      },
      "duplicate start rejected");
    rejects(
      [&] {
        backend->poll(0);
      },
      "zero budget rejected");
    rejects(
      [&] {
        backend->poll(257);
      },
      "large budget rejected");
    check(backend->poll(1) == 1, "budget respected");
    check(observer.statuses.size() == 1, "one initial callback");
    check(observer.statuses.back().state == source::SourceState::Starting, "first status retained");
    check(backend->poll(1) == 1, "second budget respected");
    check(backend->status().state == source::SourceState::Ready, "ready state");
    check(backend->poll(8) == 1, "one heartbeat per tick");
    check(observer.diagnostics.size() == 1, "diagnostic delivered");
    check(observer.diagnostics[0].source.value == "alpha", "source id mapped by host");
    check(observer.diagnostics[0].sequence == 3, "source order maintained");
    const auto copy = observer.diagnostics[0].detail;
    backend->poll(8);
    check(copy == observer.diagnostics[0].detail, "callback strings copied");
    check(observer.called_on == std::this_thread::get_id(), "callbacks stay on owner thread");
    bool wrong_thread = false;
    std::thread other([&] {
      try
      {
        backend->poll();
      }
      catch (const source::BackendError&)
      {
        wrong_thread = true;
      }
    });
    other.join();
    check(wrong_thread, "cross-thread use rejected");
    const auto count = plugin_host::PluginHost::loaded_library_count();
    Observer second;
    {
      auto b = host.create(std::filesystem::u8path(argv[1]), {{"beta"}, {}});
      b->start(second);
      b->poll(4);
      check(second.diagnostics[0].source.value == "beta", "independent session");
    }
    check(plugin_host::PluginHost::loaded_library_count() == count, "library cached and pinned");
    const auto before = observer.statuses.size() + observer.diagnostics.size();
    backend->stop();
    backend->stop();
    check(backend->status().state == source::SourceState::Stopped, "stop idempotent and terminal");
    check(observer.statuses.size() + observer.diagnostics.size() == before, "stop emits no callback");
    rejects(
      [&] {
        backend->poll();
      },
      "poll after stop rejected");
    rejects(
      [&] {
        backend->start(observer);
      },
      "restart rejected");
    rejects(
      [&] {
        host.create(std::filesystem::u8path(argv[1]), {{""}, {}});
      },
      "empty source rejected");
    rejects(
      [&] {
        host.create(std::filesystem::u8path(argv[1]), {{"invalid"}, {{"unknown", "value"}}});
      },
      "invalid configuration reported");
    {
      auto b = host.create(std::filesystem::u8path(argv[1]), {{"bad-start"}, {{"fail_start", "true"}}});
      rejects(
        [&] {
          b->start(observer);
        },
        "start error crosses as host error");
      check(b->status().state == source::SourceState::Failed, "failed start isolated");
    }
    {
      Observer throwing;
      throwing.throw_now = true;
      auto b = host.create(std::filesystem::u8path(argv[1]), {{"throwing"}, {}});
      b->start(throwing);
      rejects(
        [&] {
          b->poll();
        },
        "observer exception contained");
      check(b->status().state == source::SourceState::Failed, "observer failure stops session");
    }
    {
      Observer o;
      auto b = host.create(std::filesystem::u8path(argv[1]), {{"stop-before-start"}, {}});
      b->stop();
      check(b->status().state == source::SourceState::Stopped, "stop before start supported");
      rejects(
        [&] {
          b->start(o);
        },
        "stopped session cannot start");
    }
    {
      class Reentrant final : public Observer
      {
      public:
        source::IBackendSession* target{};

        void on_status(const source::SourceStatus&) override
        {
          target->poll();
        }
      } o;

      auto b = host.create(std::filesystem::u8path(argv[1]), {{"reentrant"}, {}});
      o.target = b.get();
      b->start(o);
      rejects(
        [&] {
          b->poll();
        },
        "reentrant callback contained");
      check(b->status().state == source::SourceState::Failed, "reentrant session isolated");
    }
    rejects(
      [&] {
        host.create(std::filesystem::u8path(argv[1]), {{std::string("bad\0id", 6)}, {}});
      },
      "embedded null in source rejected");
    rejects(
      [&] {
        host.create(std::filesystem::u8path(argv[1]).parent_path() / "absent-library", {{"missing"}, {}});
      },
      "missing file rejected");
    for (int i = 2; i <= 5; ++i)
      rejects(
        [&] {
          host.create(std::filesystem::u8path(argv[i]), {{"bad-plugin"}, {}});
        },
        "incompatible real module rejected");
    for (int i = 6; i <= 8; ++i)
    {
      Observer o;
      auto b = host.create(std::filesystem::u8path(argv[i]), {{"bad-message"}, {}});
      b->start(o);
      rejects(
        [&] {
          b->poll(1);
        },
        "invalid message/budget rejected");
      check(b->status().state == source::SourceState::Failed, "protocol failure isolated");
    }
    {
      Observer o;
      auto b = host.create(std::filesystem::u8path(argv[9]), {{"old-sequence"}, {}});
      b->start(o);
      check(b->poll(1) == 1, "initial sequence accepted");
      rejects(
        [&] {
          b->poll(1);
        },
        "duplicate source sequence rejected");
    }
    {
      Observer o;
      auto b = host.create(std::filesystem::u8path(argv[10]), {{"terminal"}, {}});
      b->start(o);
      check(b->poll(1) == 1, "terminal callback delivered");
      check(b->status().state == source::SourceState::Stopped, "backend terminal state stops host");
      rejects(
        [&] {
          b->poll(1);
        },
        "terminal backend cannot be polled again");
    }
    std::cout << checks << " backend contract checks passed\n";
  }
  catch (const std::exception& e)
  {
    std::cerr << "FAILED: " << e.what() << '\n';
    return 1;
  }
}
