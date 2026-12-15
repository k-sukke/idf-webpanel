#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <vector>

namespace panel {
constexpr size_t MAX_CARDS = 32;

/// Sizes in pixels, shared by all cards
struct Style {
  uint16_t value_size = 44;   // numbers. Text values are drawn at 64% of this
  uint16_t label_size = 14;   // card titles. Units and headings scale with it
  uint16_t card_width = 240;  // minimum. Cards stretch to fill the row
  uint16_t card_padding = 20; // inside a card. The gap between cards scales too
  uint16_t page_width = 640;  // maximum. Wider pages fit more cards in a row
};

namespace detail {
/// A card with its source type erased: what BoardBase stores
struct CardDef {
  const char *title;
  const char *unit;
  uint8_t decimals;
  float (*number)(const void *source);     // set for a number card
  std::string (*text)(const void *source); // set for a text card
};
} // namespace detail

/// A card that reads its value from a T. Write a lambda that takes the T and
/// returns the value; it must not capture anything.
template <class T> class Card : public detail::CardDef {
public:
  /// Number card: the lambda returns anything convertible to float
  template <class F>
  Card(const char *title, const char *unit, uint8_t decimals, F)
      : CardDef{title, unit, decimals, &readNumber<F>, nullptr} {
    static_assert(std::is_empty_v<F> && std::is_default_constructible_v<F>,
                  "a card lambda must not capture: read values from update(t)");
    static_assert(std::is_invocable_v<const F &, const T &>,
                  "a card lambda must take the board's type: [](auto &t)");
  }

  /// Text card: the lambda returns a const char * or a std::string
  template <class F>
  Card(const char *title, F)
      : CardDef{title, "", 0, nullptr, &readText<F>} {
    static_assert(std::is_empty_v<F> && std::is_default_constructible_v<F>,
                  "a card lambda must not capture: read values from update(t)");
    static_assert(std::is_invocable_v<const F &, const T &>,
                  "a card lambda must take the board's type: [](auto &t)");
  }

private:
  template <class F> static float readNumber(const void *source) {
    return static_cast<float>(F{}(*static_cast<const T *>(source)));
  }
  template <class F> static std::string readText(const void *source) {
    return std::string(F{}(*static_cast<const T *>(source)));
  }
};

/// Cards shown together under a heading
template <class T> struct Section {
  // explicit: a bare {"title", {...}} could be confused with a Card
  explicit Section(const char *title, std::initializer_list<Card<T>> cards)
      : title(title), cards(cards) {}

  const char *title;
  std::vector<Card<T>> cards;
};

/// The part of a board that does not depend on T. panel::init takes this
class BoardBase {
public:
  BoardBase(const BoardBase &) = delete;
  BoardBase &operator=(const BoardBase &) = delete;

  /// JSON for the dashboard. Empty when the document could not be built
  std::string serializeLayout() const;
  std::string serializeValues() const;

protected:
  BoardBase(const char *title, Style style);
  void add(const detail::CardDef &card, const char *section);
  /// Call every card's lambda on source and keep the results
  void read(const void *source);

private:
  struct Slot {
    detail::CardDef card;
    const char *section;
    float value;
    std::string text;
  };

  const char *title;
  Style style;
  Slot slots[MAX_CARDS];
  size_t count;
};

/// A dashboard whose cards all read from one T, such as a telemetry struct
template <class T> class Board : public BoardBase {
public:
  using Card = panel::Card<T>;
  using Section = panel::Section<T>;

  Board(const char *title, std::initializer_list<Card> cards, Style style = {})
      : BoardBase(title, style) {
    for (const Card &card : cards) {
      add(card, nullptr);
    }
  }

  Board(const char *title, std::initializer_list<Section> sections,
        Style style = {})
      : BoardBase(title, style) {
    for (const Section &section : sections) {
      for (const Card &card : section.cards) {
        add(card, section.title);
      }
    }
  }

  /// Read every card from source. Safe to call from any task
  void update(const T &source) { read(&source); }
};
} // namespace panel
