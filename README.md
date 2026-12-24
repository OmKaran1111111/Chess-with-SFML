# Chess-with-SFML

Two-player chess in C++ and SFML 3.

## Build
    mingw32-make          (Windows, uses the SFML in src/)
    make SFML_FLAGS=      (Linux/macOS with SFML 3 installed)
    make test             (rules tests)

Run from the project folder so `data/` and `fonts/` are found.

## Controls
- Click a piece then a square, or drag it.
- Premove: move a piece while it is the other side's turn. One at a time; it promotes to a queen.
- Right-click or Esc cancels. F flips the board. Ctrl+N starts a new game.

## Upgrading from the old layout
Delete Board.*, Piece.*, Square.*, Coordinate.h, Move.h, Player.h, the old *.o files, Chess.exe and assets/.

Font: Inter (SIL Open Font License, see fonts/OFL.txt).
