#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>

namespace panel {
constexpr size_t MAX_CARDS = 32;

struct Card {
  const char *id;
  const char *title;
  const char *unit;
  uint8_t decimals;
  float value = 0.0f;
  std::string text = {}; // shown instead of value unless empty
};

class Cards {
  friend class Board;

public:
  Cards(std::initializer_list<Card> cards);
  bool update(const char *id, float value, const char *text);

private:
  Card cards[MAX_CARDS];
  size_t count;
};

class Board {
public:
  Board(const char *title, std::initializer_list<Card> cards)
      : title(title), cards(cards) {}
  /// Show a number, formatted with the card's decimals
  bool updateCard(const char *id, float value);
  /// Show a text (e.g. "OK") instead of a number. The text is copied
  bool updateCardText(const char *id, const char *text);
  /// JSON for the dashboard. Empty when out of memory
  std::string serializeLayout() const;
  std::string serializeValues() const;

private:
  const char *title;
  Cards cards;
};
} // namespace panel
