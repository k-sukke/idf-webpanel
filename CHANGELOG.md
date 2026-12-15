# Changelog

## Unreleased

### Changed

- `panel::Board<T>` replaces the string-id `Board`. Each card takes a lambda that reads its value from a `T`, and `Board::update(t)` refreshes every card at once. Card ids are gone, so a mistyped id can no longer slip through.
- `Board::updateCard` and `Board::updateCardText` are removed. A card with only a title and a lambda shows text.
- `panel::Section` is now `panel::Section<T>`, also available as `panel::Board<T>::Section`.
- `panel::init` takes a `panel::BoardBase`, which every `panel::Board<T>` is.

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
