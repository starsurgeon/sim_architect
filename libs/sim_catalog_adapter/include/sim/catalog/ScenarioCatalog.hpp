#ifndef SIM_CATALOG_SCENARIO_CATALOG_HPP
#define SIM_CATALOG_SCENARIO_CATALOG_HPP
#include <filesystem>
#include <sim/entities/MotionPlan.hpp>
#include <stdexcept>
#include <vector>

namespace sim::catalog
{
struct CatalogEntry
{
  std::string label;
  entities::MotionPlan plan;
};

class CatalogError final : public std::runtime_error
{
public:
  using std::runtime_error::runtime_error;
};

// Synchroner, begrenzter Dateiimport. Erst nach vollständiger Prüfung wird
// eine eigene Wertliste zurückgegeben. Keine Session und kein Callback werden
// dabei verändert. JSON-/Qt-Typen bleiben in der Adapterimplementierung.
[[nodiscard]] std::vector<CatalogEntry> read_scenario_catalog(const std::filesystem::path& path);
} // namespace sim::catalog
#endif
