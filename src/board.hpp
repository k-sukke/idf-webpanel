#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

namespace panel {
constexpr size_t MAX_CARDS = 32;

struct Card {
  const char *id;
  const char *title;
  const char *unit;
  uint8_t decimals;
  float value = 0.0f;
  std::string text = {}; // shown instead of value unless empty
  const char *section = nullptr; // set by Board from Section::title
};

/// Cards shown together under a heading
struct Section {
  // explicit: a bare {"title", {...}} could be confused with a Card
  explicit Section(const char *title, std::initializer_list<Card> cards)
      : title(title), cards(cards) {}

  const char *title;
  std::vector<Card> cards;
};

class Cards {
  friend class Board;

public:
  Cards(std::initializer_list<Card> cards);
  Cards(std::initializer_list<Section> sections);
  bool update(const char *id, float value, const char *text);

private:
  void add(const Card &card, const char *section);

  Card cards[MAX_CARDS];
  size_t count;
};

class Board {
public:
  Board(const char *title, std::initializer_list<Card> cards)
      : title(title), cards(cards) {}
  Board(const char *title, std::initializer_list<Section> sections)
      : title(title), cards(sections) {}
  /// Show a number, formatted with the card's decimals
  bool updateCard(const char *id, float value);
  /// Show a text (e.g. "OK") instead of a number. The text is copied
  bool updateCardText(const char *id, const char *text);
  /// JSON for the dashboard. Empty when the document could not be built
  std::string serializeLayout() const;
  std::string serializeValues() const;

private:
  const char *title;
  Cards cards;
};
} // namespace panel
