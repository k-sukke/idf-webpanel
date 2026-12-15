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

/// Turns a pointer to the board's T into a pointer to what a section reads
using Project = const void *(*)(const void *source);

/// A section with its source type erased: what Board's constructor takes
class SectionDef {
public:
  // Only Board::Section makes one, not a braced list meant for a Card
  struct Key {
    explicit Key() = default;
  };

  SectionDef(Key, const char *title, Project project,
             std::vector<CardDef> cards)
      : title(title), project(project), cards(std::move(cards)) {}

  const char *title;
  Project project;
  std::vector<CardDef> cards;
};

/// What the cards of a section read: T itself, or the member M points to
template <class T, class M> struct SectionSource {
  static_assert(std::is_null_pointer_v<M>,
                "a section reads a data member of the board's type: "
                "Section<&T::member>");
  using Type = T;
};

template <class T, class U, class C> struct SectionSource<T, U C::*> {
  static_assert(!std::is_function_v<U> && std::is_base_of_v<C, T>,
                "a section reads a data member of the board's type: "
                "Section<&T::member>");
  using Type = U;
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
                    "a card member must belong to the board's type");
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
                    "that takes the board's type: [](auto &t)");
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
  /// project, when not null, turns source into what the card reads
  void add(const detail::CardDef &card, const char *section,
           detail::Project project);

  /// Guards the board's T
  mutable std::mutex mutex;

private:
  struct Entry {
    detail::CardDef card;
    const char *section;
    detail::Project project;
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

  /// Cards shown together under a heading. Section<&T::member> reads its
  /// cards from that member, so they name its fields: &Member::field
  template <auto Member = nullptr> class Section : public detail::SectionDef {
  public:
    /// What the cards read: T, or the type of the member
    using Source = typename detail::SectionSource<T, decltype(Member)>::Type;

    // explicit: a bare {"title", {...}} could be confused with a Card
    explicit Section(const char *title,
                     std::initializer_list<panel::Card<Source>> cards)
        : SectionDef(Key{}, title, &project, {cards.begin(), cards.end()}) {}

  private:
    static const void *project(const void *source) {
      if constexpr (std::is_null_pointer_v<decltype(Member)>) {
        return source;
      } else {
        return &(static_cast<const T *>(source)->*Member);
      }
    }
  };

  // Section{...} without a member reads T. Compilers do not take the default
  // argument when the cards' type depends on it, so say it here
  explicit Section(const char *, std::initializer_list<Card>)
      -> Section<nullptr>;

  Board(const char *title, std::initializer_list<Card> cards, Style style = {})
      : BoardBase(title, style, &value) {
    for (const Card &card : cards) {
      add(card, nullptr, nullptr);
    }
  }

  /// Sections may read different members: {Section{...}, Section<&T::a>{...}}
  Board(const char *title,
        std::initializer_list<detail::SectionDef> sections, Style style = {})
      : BoardBase(title, style, &value) {
    for (const detail::SectionDef &section : sections) {
      for (const detail::CardDef &card : section.cards) {
        add(card, section.title, section.project);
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
