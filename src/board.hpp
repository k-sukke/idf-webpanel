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

/// Sizes in pixels, shared by all cards
struct Style {
  uint16_t value_size = 44;   // numbers. Text values are drawn at 64% of this
  uint16_t label_size = 14;   // card titles. Units and headings scale with it
  uint16_t card_width = 240;  // minimum. Cards stretch to fill the row
  uint16_t card_padding = 20; // inside a card. The gap between cards scales too
  uint16_t page_width = 640;  // maximum. Wider pages fit more cards in a row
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
  Board(const char *title, std::initializer_list<Card> cards, Style style = {})
      : title(title), cards(cards), style(style) {}
  Board(const char *title, std::initializer_list<Section> sections,
        Style style = {})
      : title(title), cards(sections), style(style) {}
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
  Style style;
};
} // namespace panel
