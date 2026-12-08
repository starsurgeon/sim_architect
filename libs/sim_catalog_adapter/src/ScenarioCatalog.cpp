#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
#include <sim/catalog/ScenarioCatalog.hpp>
#include <sim/entities/MotionRules.hpp>
#include <string_view>
#include <type_traits>

namespace sim::catalog
{
namespace
{
constexpr std::streamoff MAX_CATALOG_BYTES = 1024LL * 1024LL;
constexpr qsizetype MAX_CATALOG_ENTRIES = 1000;
constexpr double MAX_EXACT_JSON_INTEGER = 9007199254740991.0;

void check_keys(const QJsonObject& object, std::initializer_list<std::string_view> names)
{
  for (auto item = object.begin(); item != object.end(); ++item)
  {
    const auto name = item.key().toStdString();
    if (std::find(names.begin(), names.end(), name) == names.end())
    {
      throw CatalogError("Unbekanntes Katalogfeld: " + name);
    }
  }
}

std::string text(const QJsonValue& value)
{
  if (!value.isString() || value.toString().isEmpty())
  {
    throw CatalogError("Katalogkennung und Anzeigename müssen nichtleere Texte sein.");
  }
  return value.toString().toStdString();
}

double number(const QJsonValue& value)
{
  if (!value.isDouble() || !std::isfinite(value.toDouble()))
  {
    throw CatalogError("Bewegungswert muss eine endliche Zahl sein.");
  }
  return value.toDouble();
}

std::uint64_t revision(const QJsonValue& value)
{
  const auto candidate = number(value);
  if (candidate < 1 || candidate > MAX_EXACT_JSON_INTEGER || std::floor(candidate) != candidate)
  {
    throw CatalogError("Katalogrevision muss eine exakt darstellbare positive Ganzzahl sein.");
  }
  return static_cast<std::uint64_t>(candidate);
}

template <class T> std::optional<T> field(const QJsonValue& value)
{
  if (value.isUndefined() || value.isNull())
  {
    return {};
  }
  if constexpr (std::is_same_v<T, double>)
  {
    return number(value);
  }
  else
  {
    static_assert(std::is_same_v<T, types::GeoPosition>);
    if (!value.isObject())
    {
      throw CatalogError("Position muss ein Objekt mit Breite und Länge sein.");
    }
    const auto position = value.toObject();
    check_keys(position, {"latitude_deg", "longitude_deg"});
    return types::GeoPosition{number(position.value("latitude_deg")), number(position.value("longitude_deg"))};
  }
}

entities::MotionState motion(const QJsonValue& value)
{
  if (!value.isObject())
  {
    throw CatalogError("motion muss ein Objekt sein.");
  }
  const auto object = value.toObject();
  // Restschlüssel liefern bei Tippfehlern einen konkreten Feldnamen, ohne
  // je Eingabefeld die gesamte Schemaliste erneut zu durchsuchen.
  std::set<std::string> unknown_fields;
  for (auto item = object.begin(); item != object.end(); ++item)
  {
    unknown_fields.insert(item.key().toStdString());
  }
  entities::MotionState result;
  entities::MotionRules::visit_values(result, [&](std::string_view name, auto& slot) {
    unknown_fields.erase(std::string(name));
    using Value = typename std::decay_t<decltype(slot)>::value_type;
    const auto key = QString::fromUtf8(name.data(), static_cast<qsizetype>(name.size()));
    slot = field<Value>(object.value(key));
  });
  if (!unknown_fields.empty())
  {
    throw CatalogError("Unbekanntes Bewegungsfeld: " + *unknown_fields.begin());
  }
  if (!entities::MotionRules::valid_values(result))
  {
    throw CatalogError("Geplante Bewegungswerte verletzen den eigenen Fachvertrag.");
  }
  return result;
}
} // namespace

std::vector<CatalogEntry> read_scenario_catalog(const std::filesystem::path& path)
{
  std::ifstream input(path, std::ios::binary | std::ios::ate);
  if (!input)
  {
    throw CatalogError("Katalogdatei kann nicht geöffnet werden.");
  }
  const std::streamoff size = input.tellg();
  if (size < 0 || size > MAX_CATALOG_BYTES)
  {
    throw CatalogError("Katalogdatei überschreitet das Limit von 1 MiB.");
  }
  input.seekg(0);
  std::string bytes(static_cast<std::size_t>(size), '\0');
  if (!input.read(bytes.data(), static_cast<std::streamsize>(size)))
  {
    throw CatalogError("Katalogdatei konnte nicht vollständig gelesen werden.");
  }
  QJsonParseError error{};
  const auto document = QJsonDocument::fromJson(QByteArray::fromStdString(bytes), &error);
  if (error.error != QJsonParseError::NoError || !document.isObject())
  {
    throw CatalogError("Katalogdatei enthält kein gültiges JSON-Objekt.");
  }
  const auto root = document.object();
  check_keys(root, {"schema_version", "catalog", "revision", "run", "entries"});
  if (number(root.value("schema_version")) != 1)
  {
    throw CatalogError("Nicht unterstützte Katalog-Schemaversion.");
  }
  const auto catalog = text(root.value("catalog"));
  const auto version = revision(root.value("revision"));
  const auto run = text(root.value("run"));
  if (!root.value("entries").isArray() || root.value("entries").toArray().size() > MAX_CATALOG_ENTRIES)
  {
    throw CatalogError("entries muss eine Liste mit höchstens 1000 Einträgen sein.");
  }
  const auto entries = root.value("entries").toArray();
  std::vector<CatalogEntry> result;
  result.reserve(static_cast<std::size_t>(entries.size()));
  std::set<std::string> identities;
  std::set<std::string> entry_ids;
  for (const auto& value : entries)
  {
    if (!value.isObject())
    {
      throw CatalogError("Katalogeintrag muss ein Objekt sein.");
    }
    const auto entry = value.toObject();
    check_keys(entry, {"id", "entity", "label", "motion"});
    const auto id = text(entry.value("id"));
    const auto entity = text(entry.value("entity"));
    if (!identities.insert(entity).second || !entry_ids.insert(id).second)
    {
      throw CatalogError("Mehrdeutige Entität oder doppelte Eintragskennung im Katalog.");
    }
    result.push_back(
      {text(entry.value("label")), {{run, {entity}}, {catalog, id, version}, motion(entry.value("motion"))}});
  }
  return result;
}
} // namespace sim::catalog
