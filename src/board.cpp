#include "board.hpp"

#include <cmath>

#include <ArduinoJson.h>

namespace panel {
namespace {
std::string toString(const JsonDocument &doc) {
  std::string json;
  if (!doc.overflowed()) {
    serializeJson(doc, json);
  }
  return json;
}

// The dashboard matches layout and values by this id
std::string idOf(size_t index) { return "c" + std::to_string(index); }
} // namespace

void BoardBase::add(const detail::CardDef &card, const char *section,
                    detail::Project project) {
  entries.push_back(Entry{card, section, project});
}

std::string BoardBase::serializeLayout() const {
  JsonDocument doc;
  doc["title"] = title;
  JsonObject sizes = doc["style"].to<JsonObject>();
  sizes["value-size"] = style.value_size;
  sizes["label-size"] = style.label_size;
  sizes["card-width"] = style.card_width;
  sizes["card-padding"] = style.card_padding;
  sizes["page-width"] = style.page_width;
  JsonArray arr = doc["metrics"].to<JsonArray>();
  for (size_t i = 0; i < entries.size(); ++i) {
    const Entry &entry = entries[i];
    JsonObject obj = arr.add<JsonObject>();
    obj["id"] = idOf(i);
    obj["title"] = entry.card.title;
    obj["unit"] = entry.card.unit;
    obj["decimals"] = entry.card.decimals;
    if (entry.section != nullptr) {
      obj["section"] = entry.section;
    }
  }
  return toString(doc);
}

std::string BoardBase::serializeValues() const {
  JsonDocument doc;
  JsonArray arr = doc["metrics"].to<JsonArray>();
  {
    std::lock_guard<std::mutex> lock(mutex);
    for (size_t i = 0; i < entries.size(); ++i) {
      const Entry &entry = entries[i];
      const void *from = entry.project ? entry.project(source) : source;
      const detail::Reading reading = entry.card.read(entry.card, from);
      JsonObject obj = arr.add<JsonObject>();
      obj["id"] = idOf(i);
      // A card with neither value nor text is drawn as "—"
      if (reading.kind == detail::Reading::Kind::Number &&
          std::isfinite(reading.number)) {
        obj["value"] = reading.number;
      } else if (reading.kind == detail::Reading::Kind::Text) {
        obj["text"] = reading.text;
      }
    }
  }
  return toString(doc);
}
} // namespace panel
