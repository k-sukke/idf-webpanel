#include "board.hpp"

#include <mutex>

#include <ArduinoJson.h>

namespace panel {
namespace {
std::mutex s_mutex;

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

BoardBase::BoardBase(const char *title, Style style)
    : title(title), style(style), slots{}, count(0) {}

void BoardBase::add(const detail::CardDef &card, const char *section) {
  if (count >= MAX_CARDS) {
    return;
  }
  slots[count] = Slot{card, section, 0.0f, {}};
  ++count;
}

void BoardBase::read(const void *source) {
  std::lock_guard<std::mutex> lock(s_mutex);
  for (size_t i = 0; i < count; ++i) {
    Slot &slot = slots[i];
    if (slot.card.number != nullptr) {
      slot.value = slot.card.number(source);
    } else {
      slot.text = slot.card.text(source);
    }
  }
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
  for (size_t i = 0; i < count; ++i) {
    const Slot &slot = slots[i];
    JsonObject obj = arr.add<JsonObject>();
    obj["id"] = idOf(i);
    obj["title"] = slot.card.title;
    obj["unit"] = slot.card.unit;
    obj["decimals"] = slot.card.decimals;
    if (slot.section != nullptr) {
      obj["section"] = slot.section;
    }
  }
  return toString(doc);
}

std::string BoardBase::serializeValues() const {
  JsonDocument doc;
  JsonArray arr = doc["metrics"].to<JsonArray>();
  {
    std::lock_guard<std::mutex> lock(s_mutex);
    for (size_t i = 0; i < count; ++i) {
      const Slot &slot = slots[i];
      JsonObject obj = arr.add<JsonObject>();
      obj["id"] = idOf(i);
      if (slot.card.number != nullptr) {
        obj["value"] = slot.value;
      } else {
        obj["text"] = slot.text;
      }
    }
  }
  return toString(doc);
}
} // namespace panel
