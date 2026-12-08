#include <QTemporaryDir>
#include <fstream>
#include <iostream>
#include <sim/catalog/ScenarioCatalog.hpp>
#include <string_view>

namespace
{
constexpr std::string_view VALID = R"json({
  "schema_version":1,"catalog":"test","revision":1,"run":"run",
  "entries":[{"id":"entry","entity":"e","label":"Aircraft",
  "motion":{"altitude_msl_m":1200,"ground_speed_mps":0}}]
})json";

void expect(bool condition, const char* message)
{
  if (!condition)
  {
    throw std::runtime_error(message);
  }
}

void write(const std::filesystem::path& path, std::string_view value)
{
  std::ofstream output(path, std::ios::binary);
  output << value;
  if (!output)
  {
    throw std::runtime_error("Testdatei konnte nicht geschrieben werden.");
  }
}

void exercise()
{
  QTemporaryDir directory;
  expect(directory.isValid(), "Temporärer Testordner.");
  const auto path = std::filesystem::u8path(directory.path().toStdString()) / "catalog.json";
  write(path, VALID);
  const auto entries = sim::catalog::read_scenario_catalog(path);
  expect(entries.size() == 1 && entries.front().plan.motion.altitude_msl_m == 1200 &&
           entries.front().plan.motion.ground_speed_mps == 0 && entries.front().plan.target.run == "run",
         "Eigene Werte samt Lauf und Version lesen.");
  const auto before = entries.front().plan;
  write(path, "{}");
  expect(before.motion.altitude_msl_m == 1200, "Dateiänderung verändert keinen übernommenen Wert.");
  const std::vector<std::string> invalid{
    "{}",
    "[]",
    "{",
    R"({"schema_version":2,"catalog":"c","revision":1,"run":"r","entries":[]})",
    R"({"schema_version":1,"catalog":"c","revision":1.5,"run":"r","entries":[]})",
    R"({"schema_version":1,"catalog":"c","revision":9007199254740992,"run":"r","entries":[]})",
    R"({"schema_version":1,"catalog":"c","revision":1,"run":"r","entries":[{"id":"i","entity":"e","label":"x","motion":{"ground_speed_mps":-1}}]})",
    R"({"schema_version":1,"catalog":"c","revision":1,"run":"r","entries":[{"id":"i","entity":"e","label":"x","motion":{"altitude_msl_m":"1200"}}]})",
    R"({"schema_version":1,"catalog":"c","revision":1,"run":"r","entries":[{"id":"i","entity":"e","label":"x","motion":{"typo":1}}]})",
    R"({"schema_version":1,"catalog":"c","revision":1,"run":"r","entries":[{"id":"a","entity":"e","label":"x","motion":{}},{"id":"b","entity":"e","label":"y","motion":{}}]})",
    std::string(1'048'577, ' '),
  };
  for (const auto& value : invalid)
  {
    write(path, value);
    bool rejected = false;
    try
    {
      static_cast<void>(sim::catalog::read_scenario_catalog(path));
    }
    catch (const sim::catalog::CatalogError&)
    {
      rejected = true;
    }
    expect(rejected, "Ungültigen Katalog vollständig abweisen.");
  }
}
} // namespace

int main()
{
  try
  {
    exercise();
    std::cout << "PASS: bounded JSON import, schema/field validation and owned catalog snapshots\n";
    return 0;
  }
  catch (const std::exception& error)
  {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
