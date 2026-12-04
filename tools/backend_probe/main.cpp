#include <chrono>
#include <iostream>
#include <sim/plugin_host/PluginHost.hpp>
#include <thread>

namespace
{
const char* name(sim::source::SourceState value)
{
  using S = sim::source::SourceState;
  switch (value)
  {
  case S::Created:
    return "Created";
  case S::Starting:
    return "Starting";
  case S::Ready:
    return "Ready";
  case S::Stopped:
    return "Stopped";
  case S::Failed:
    return "Failed";
  }
  return "Unknown";
}

class Console final : public sim::source::IBackendObserver
{
public:
  void on_status(const sim::source::SourceStatus& s) override
  {
    std::cout << "status " << s.sequence << " " << name(s.state) << " | " << s.detail << '\n';
  }

  void on_diagnostic(const sim::source::Diagnostic& d) override
  {
    std::cout << "diagnostic " << d.sequence << " " << d.code << " | " << d.detail << '\n';
  }
};
} // namespace

int main(int argc, char** argv)
{
  try
  {
    std::filesystem::path library;
    int polls = 5;
    for (int i = 1; i < argc; ++i)
    {
      const std::string arg = argv[i];
      if (arg == "--plugin" && i + 1 < argc)
        library = std::filesystem::u8path(argv[++i]);
      else if (arg == "--polls" && i + 1 < argc)
      {
        std::size_t used = 0;
        const std::string value = argv[++i];
        polls = std::stoi(value, &used);
        if (used != value.size() || polls < 1 || polls > 10000)
          throw std::runtime_error("polls: 1..10000 erwartet");
      }
      else
        throw std::runtime_error("Aufruf: sim-backend-probe --plugin <Bibliothek> [--polls 5]");
    }
    if (library.empty())
      throw std::runtime_error("--plugin fehlt.");
    sim::plugin_host::PluginHost host;
    // Der Observer wird vor der Session angelegt und deshalb nach ihr
    // zerstört. Diese umgekehrte Reihenfolge lokaler Variablen ist RAII.
    Console console;
    auto backend = host.create(library, {{"probe-source"}, {}});
    std::cout << "plugin " << backend->descriptor().plugin_id << '\n';
    backend->start(console);
    for (int i = 0; i < polls; ++i)
    {
      backend->poll(4);
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    backend->stop();
    std::cout << "final " << name(backend->status().state) << '\n';
    return 0;
  }
  catch (const std::exception& e)
  {
    std::cerr << "backend error: " << e.what() << '\n';
    return 1;
  }
}
