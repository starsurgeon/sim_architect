#ifndef SIM_PLUGIN_HOST_HPP
#define SIM_PLUGIN_HOST_HPP
#include <filesystem>
#include <memory>
#include <sim/source/Backend.hpp>

namespace sim::plugin_host
{
// Der Host ist Infrastruktur. Sein öffentlicher Header exportiert weder den
// C-ABI-Tabellenaufbau noch Betriebssystem-, Qt- oder SEN-Header.
class PluginHost
{
public:
  std::unique_ptr<source::IBackendSession> create(const std::filesystem::path& library,
                                                  const source::BackendConfig&) const;
  // Diagnose für Tests und späteres Monitoring; pro kanonischem Pfad wird eine
  // Bibliothek prozessweit genau einmal geladen und bis Prozessende gehalten.
  static std::size_t loaded_library_count();
};
} // namespace sim::plugin_host

#endif // SIM_PLUGIN_HOST_HPP
