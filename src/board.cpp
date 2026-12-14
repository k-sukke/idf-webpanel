#include "board.hpp"

#include <cstring>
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
}

Cards::Cards(std::initializer_list<Card> items) : cards{}, count(0) {
  for (const Card &card : items) {
    add(card, nullptr);
  }
}

Cards::Cards(std::initializer_list<Section> sections) : cards{}, count(0) {
  for (const Section &section : sections) {
    for (const Card &card : section.cards) {
      add(card, section.title);
    }
  }
}

void Cards::add(const Card &card, const char *section) {
  if (count >= MAX_CARDS) {
    return;
  }
  cards[count] = card;
  cards[count].value = 0.0f;
  cards[count].section = section;
  ++count;
}

bool Cards::update(const char *id, float value, const char *text) {
  if (id == nullptr || text == nullptr) {
    return false;
  }

  std::lock_guard<std::mutex> lock(s_mutex);
  for (size_t i = 0; i < count; ++i) {
    if (cards[i].id != nullptr && std::strcmp(cards[i].id, id) == 0) {
      cards[i].value = value;
      cards[i].text = text;
      return true;
    }
  }
  return false;
}

bool Board::updateCard(const char *id, float value) {
  return cards.update(id, value, "");
}

bool Board::updateCardText(const char *id, const char *text) {
  return cards.update(id, 0.0f, text);
}

std::string Board::serializeLayout() const {
  JsonDocument doc;
  doc["title"] = title;
  JsonObject sizes = doc["style"].to<JsonObject>();
  sizes["value-size"] = style.value_size;
  sizes["label-size"] = style.label_size;
  sizes["card-width"] = style.card_width;
  sizes["card-padding"] = style.card_padding;
  sizes["page-width"] = style.page_width;
  JsonArray arr = doc["metrics"].to<JsonArray>();
  for (size_t i = 0; i < cards.count; ++i) {
    const Card &card = cards.cards[i];
    JsonObject obj = arr.add<JsonObject>();
    obj["id"] = card.id;
    obj["title"] = card.title;
    obj["unit"] = card.unit;
    obj["decimals"] = card.decimals;
    if (card.section != nullptr) {
      obj["section"] = card.section;
    }
  }
  return toString(doc);
}

std::string Board::serializeValues() const {
  JsonDocument doc;
  JsonArray arr = doc["metrics"].to<JsonArray>();
  {
    std::lock_guard<std::mutex> lock(s_mutex);
    for (size_t i = 0; i < cards.count; ++i) {
      const Card &card = cards.cards[i];
      JsonObject obj = arr.add<JsonObject>();
      obj["id"] = card.id;
      if (card.text.empty()) {
        obj["value"] = card.value;
      } else {
        obj["text"] = card.text;
      }
    }
  }
  return toString(doc);
}
} // namespace panel
