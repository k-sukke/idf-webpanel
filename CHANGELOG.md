# Changelog

## Unreleased

### Changed

- `panel::Board<T>` replaces the string-id `Board`. The board keeps one `T`, and each card reads its value from it through a data member pointer (`&T::field`) or a lambda. Card ids are gone, so a mistyped card is a compile error.
- `Board::update` takes a lambda that changes part of the `T`, or a whole new `T`. Cards read the `T` only when the page asks for values.
- `Board::updateCard` and `Board::updateCardText` are removed. A card with only a title and a source shows text.
- `panel::Section` is now `panel::Board<T>::Section`. `Section{"Title", &T::member, {cards}}` reads its cards from a member of the `T`, so cards of a nested struct take its fields: `&Member::field`.
- `panel::init` takes a `panel::BoardBase`, which every `panel::Board<T>` is.
- A board holds any number of cards. `panel::MAX_CARDS` is removed.
- Boards cannot be copied, because `panel::init` keeps a pointer to the board.
- Lambda sources need C++20.

### Added

- A card source may return a `std::optional`; the card shows "—" while it is empty. A null `const char *` or a number that is not finite also shows "—".

## 0.0.4

### Added

- `panel::Section` groups cards under headings.
- `Board::updateCardText` shows a text instead of a number.
- `panel::Style` sets the text, card and page sizes of a board.

### Changed

- A board holds up to 32 cards (was 10). Long titles no longer make the API return 500.
- `Board::serializeLayout` and `Board::serializeValues` return a `std::string` instead of filling a buffer.
- A board without cards (`Board{"title", {}}`) no longer compiles because it is ambiguous.

### Fixed

- The package no longer contains the `.git` and `dist` directories.
- `examples/panel` builds wherever the repository is cloned.
