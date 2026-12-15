#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <mutex>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace panel {
/// Sizes in pixels, shared by all cards
struct Style {
  uint16_t value_size = 44;   // numbers. Text values are drawn at 64% of this
  uint16_t label_size = 14;   // card titles. Units and headings scale with it
  uint16_t card_width = 240;  // minimum. Cards stretch to fill the row
  uint16_t card_padding = 20; // inside a card. The gap between cards scales too
  uint16_t page_width = 640;  // maximum. Wider pages fit more cards in a row
};

namespace detail {
/// What a card shows at one moment
struct Reading {
  enum class Kind : uint8_t { None, Number, Text };
  Kind kind = Kind::None; // None is drawn as "—"
  float number = 0.0f;
  std::string text;
};

template <class V> struct IsOptional : std::false_type {};
template <class V> struct IsOptional<std::optional<V>> : std::true_type {};

template <class V> Reading toNumber(const V &value) {
  if constexpr (IsOptional<V>::value) {
    return value ? toNumber(*value) : Reading{};
  } else {
    static_assert(std::is_convertible_v<const V &, float>,
                  "a number card must read a number or a std::optional of one");
    return Reading{Reading::Kind::Number, static_cast<float>(value), {}};
  }
}

template <class V> Reading toText(const V &value) {
  if constexpr (IsOptional<V>::value) {
    return value ? toText(*value) : Reading{};
  } else if constexpr (std::is_convertible_v<const V &, const char *>) {
    const char *text = value; // also a char array member
    if (text == nullptr) {
      return Reading{};
    }
    return Reading{Reading::Kind::Text, 0.0f, text};
  } else {
    static_assert(std::is_constructible_v<std::string, const V &>,
                  "a text card must read a const char *, a std::string or a "
                  "std::optional of one");
    return Reading{Reading::Kind::Text, 0.0f, std::string(value)};
  }
}

/// A card with its source type erased: what BoardBase stores
struct CardDef {
  using Read = Reading (*)(const CardDef &card, const void *source);

  const char *title;
  const char *unit;
  uint8_t decimals;
  Read read;
  // The data member pointer the card reads, when it reads one
  alignas(std::max_align_t) unsigned char member[2 * sizeof(void *)];
};

/// Turns a pointer to the board's T into a pointer to what a section's cards
/// read: the member the section names, or the T itself
struct Projection {
  using Fn = const void *(*)(const Projection &projection, const void *source);

  Fn fn = nullptr; // null: the cards read the T itself
  // The data member pointer the section names, when it names one
  alignas(std::max_align_t) unsigned char member[2 * sizeof(void *)] = {};

  const void *apply(const void *source) const {
    return fn != nullptr ? fn(*this, source) : source;
  }
};
} // namespace detail

/// A card that reads its value from a T. The source is a data member pointer
/// (&T::field) or a lambda that takes the T and returns the value; a lambda
/// must not capture anything. Return a std::optional to show "—" when empty.
template <class T> class Card : public detail::CardDef {
public:
  /// Number card: the source is anything convertible to float
  template <class S>
  Card(const char *title, const char *unit, uint8_t decimals, S source)
      : CardDef{title, unit, decimals, nullptr, {}} {
    bind<false>(source);
  }

  /// Text card: the source is a const char *, a char array or a std::string
  template <class S>
  Card(const char *title, S source) : CardDef{title, "", 0, nullptr, {}} {
    bind<true>(source);
  }

private:
  template <bool Text, class S> void bind(S source) {
    if constexpr (std::is_member_object_pointer_v<S>) {
      static_assert(std::is_invocable_v<S, const T &>,
                    "a card member must belong to the type it reads: the board's "
                    "type, or the member its section names");
      static_assert(sizeof(S) <= sizeof(member) &&
                    std::is_trivially_copyable_v<S>);
      std::memcpy(member, &source, sizeof(S));
      read = &readMember<Text, S>;
    } else {
      static_assert(std::is_empty_v<S> && std::is_default_constructible_v<S>,
                    "a card lambda must not capture: read values from the "
                    "board's type, set with update()");
      static_assert(std::is_invocable_v<const S &, const T &>,
                    "a card reads a member (&T::field) or calls a lambda "
                    "that takes the type it reads: [](auto &t)");
      read = &readLambda<Text, S>;
    }
  }

  template <bool Text, class V> static detail::Reading convert(const V &value) {
    if constexpr (Text) {
      return detail::toText(value);
    } else {
      return detail::toNumber(value);
    }
  }

  template <bool Text, class S>
  static detail::Reading readMember(const CardDef &card, const void *source) {
    S member;
    std::memcpy(&member, card.member, sizeof(S));
    return convert<Text>(static_cast<const T *>(source)->*member);
  }

  template <bool Text, class F>
  static detail::Reading readLambda(const CardDef &, const void *source) {
    return convert<Text>(F{}(*static_cast<const T *>(source)));
  }
};

/// The part of a board that does not depend on T. panel::init takes this
class BoardBase {
public:
  BoardBase(const BoardBase &) = delete;
  BoardBase &operator=(const BoardBase &) = delete;

  /// JSON for the dashboard. Empty when the document could not be built
  std::string serializeLayout() const;
  /// Reads every card from the board's T, so it runs only when asked for
  std::string serializeValues() const;

protected:
  /// source is the board's T. It is read only by serializeValues
  BoardBase(const char *title, Style style, const void *source)
      : title(title), style(style), source(source) {}
  /// projection turns source into what the card reads
  void add(const detail::CardDef &card, const char *section,
           const detail::Projection &projection);

  /// Guards the board's T
  mutable std::mutex mutex;

private:
  struct Entry {
    detail::CardDef card;
    const char *section;
    detail::Projection projection;
  };

  const char *title;
  Style style;
  const void *source;
  std::vector<Entry> entries;
};

/// A dashboard whose cards all read from one T, such as a struct of readings.
/// The board keeps a copy of the T; cards read it when the page asks.
template <class T> class Board : public BoardBase {
  static_assert(std::is_default_constructible_v<T> &&
                    std::is_copy_assignable_v<T>,
                "a board's type must be default-constructible and copyable");

public:
  using Card = panel::Card<T>;

  /// Cards shown together under a heading
  class Section {
  public:
    /// Cards that read the T
    explicit Section(const char *title, std::initializer_list<Card> cards)
        : title(title), cards(cards.begin(), cards.end()) {}

    /// Cards that read a member of the T: {"Title", &T::member, {cards}}.
    /// They name the member's fields: &Member::field
    template <class U, class C>
    explicit Section(const char *title, U C::*member,
                     std::initializer_list<panel::Card<U>> cards)
        : title(title), cards(cards.begin(), cards.end()) {
      using Member = U C::*;
      static_assert(!std::is_function_v<U> && std::is_base_of_v<C, T>,
                    "a section reads a data member of the board's type: "
                    "{\"Title\", &T::member, {cards}}");
      static_assert(sizeof(Member) <= sizeof(projection.member) &&
                    std::is_trivially_copyable_v<Member>);
      std::memcpy(projection.member, &member, sizeof(Member));
      projection.fn = &project<Member>;
    }

  private:
    friend class Board;

    template <class M>
    static const void *project(const detail::Projection &projection,
                               const void *source) {
      M member;
      std::memcpy(&member, projection.member, sizeof(M));
      return &(static_cast<const T *>(source)->*member);
    }

    const char *title;
    detail::Projection projection;
    std::vector<detail::CardDef> cards;
  };

  Board(const char *title, std::initializer_list<Card> cards, Style style = {})
      : BoardBase(title, style, &value) {
    for (const Card &card : cards) {
      add(card, nullptr, {});
    }
  }

  Board(const char *title, std::initializer_list<Section> sections,
        Style style = {})
      : BoardBase(title, style, &value) {
    for (const Section &section : sections) {
      for (const detail::CardDef &card : section.cards) {
        add(card, section.title, section.projection);
      }
    }
  }

  /// Replace the whole T. Safe to call from any task
  void update(const T &next) {
    std::lock_guard<std::mutex> lock(mutex);
    value = next;
  }

  /// Change part of the T: update([&](T &t) { t.field = x; }). The lambda runs
  /// with the board locked, so keep it short and do not call update from it
  template <class F,
            std::enable_if_t<std::is_invocable_v<F &, T &>, int> = 0>
  void update(F &&change) {
    std::lock_guard<std::mutex> lock(mutex);
    change(value);
  }

private:
  T value{};
};
} // namespace panel
