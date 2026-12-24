# Chess with SFML

A two-player chess game for one computer, written in C++17 with SFML 3.

![Legal moves shown for the selected knight](docs/moves.png)

## Features

- All the chess rules, including castling, en passant and promotion
- Draws by stalemate, repetition, the fifty-move rule and insufficient material
- Premoves, drag-and-drop, legal-move dots and a move list
- Resizable window, board flipping and resignation

| Premove | Checkmate |
| --- | --- |
| ![A premove marked in red](docs/premove.png) | ![The checkmate screen](docs/checkmate.png) |

## Setup

First, get the code:

```bash
git clone https://github.com/OmKaran1111111/Chess-with-SFML.git
cd Chess-with-SFML
```

Then follow the steps for your system.

### Fedora

```bash
sudo dnf install gcc-c++ make cmake git libX11-devel libXrandr-devel libXcursor-devel libXi-devel systemd-devel mesa-libGL-devel freetype-devel
```

### Ubuntu or Debian

```bash
sudo apt update
sudo apt install g++ make cmake git libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev libgl1-mesa-dev libfreetype-dev
```

### Build SFML and the game (all Linux)

The libraries in `src/lib` are for Windows, and some distributions still ship SFML 2. This builds SFML 3 into your home folder:

```bash
git clone --depth 1 -b 3.0.0 https://github.com/SFML/SFML.git ~/SFML
cmake -S ~/SFML -B ~/SFML/build -DBUILD_SHARED_LIBS=ON -DSFML_BUILD_AUDIO=OFF -DSFML_BUILD_NETWORK=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$HOME/sfml3" -DCMAKE_INSTALL_LIBDIR=lib
cmake --build ~/SFML/build -j"$(nproc)"
cmake --install ~/SFML/build
```

Then, from the project folder:

```bash
make SFML_FLAGS="-I$HOME/sfml3/include -L$HOME/sfml3/lib -Wl,-rpath,$HOME/sfml3/lib"
./Chess
```

### Windows (MSYS2)

> These steps have not been tested yet.

Install [MSYS2](https://www.msys2.org/), open the **UCRT64** terminal and run:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-sfml git
```

In the same terminal, inside the project folder:

```bash
mingw32-make SFML_FLAGS=
./Chess.exe
```

Run the game from the UCRT64 terminal so it finds the SFML DLLs.

## How to play

Enter the two player names in the terminal (or press Enter to skip), then:

| Action | Control |
| --- | --- |
| Move | Drag a piece, or click it and then its target |
| Premove | Move your piece while it is your opponent's turn |
| Cancel a selection or premove | Right-click or Esc |
| Flip the board | F or **Flip board** |
| New game | Ctrl+N or **New game** |

A premove plays after your opponent's move if it is still legal. A pawn promoted by premove becomes a queen.

## Troubleshooting

- **Missing `data/` or `fonts/`:** run the game from the project folder.
- **SFML headers or libraries not found:** check that the SFML build finished, and pass `SFML_FLAGS` as shown above.

## Project layout

| Path | Contents |
| --- | --- |
| `Game.cpp`, `Game.h` | Chess rules, independent of SFML |
| `main.cpp` | Window, drawing and input |
| `tests/` | Rules tests (`make test`) |
| `data/`, `fonts/` | Piece images and the Inter font ([license](fonts/OFL.txt)) |
