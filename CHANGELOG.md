# Changelog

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
