# Bingo

Two-player Bingo with an SFML 3 GUI.

Each player gets an N x N card (3 to 10) with the numbers 1 to N x N in random order. Players take turns picking a number from their own card; it is crossed out on both cards. The first card with N complete lines (rows, columns, diagonals) wins.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/bin/main
```

SFML is downloaded automatically. On Linux install its dependencies first (X11, OpenGL, FreeType, FLAC, Vorbis, udev dev packages; see the SFML docs).

## Controls

Menus, boards and settings work with the mouse, the keyboard, or both (Settings > Controls).
Keyboard: arrows / WASD to move, Enter or Space to select, Esc to go back or pause, F11 for fullscreen.

## Play modes

- Two players on one computer.
- Against the computer (Easy, Normal or Hard) from the New Game screen.

## Adding your own music and sounds

The game makes its own sounds, so no files are needed. To use real ones, copy them into the `assets` folder and build again (the build copies `assets` next to the game):

- `assets/music/` - any `.ogg`, `.wav`, `.flac` or `.mp3` file becomes an extra background track (Settings > Music track). The file name is shown as the track name. `.ogg` is recommended: small and it loops cleanly.
- `assets/sounds/` - `click`, `pick`, `error` and `win` (with `.ogg`, `.wav`, `.flac` or `.mp3`) replace the generated effects. Keep them short.

You can also put an `assets` folder next to the built game and edit it there without rebuilding. Only use files you have the right to use (for example CC0 sets from Kenney.nl or OpenGameArt.org).

## Tests

```
cmake -B build -DBINGO_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

They cover the board, the rules and the computer player (`tests/`). GitHub Actions (`.github/workflows/build.yml`) builds the game and runs them on Linux, Windows and macOS for every push.

## If the game does not open

Start it from a terminal (`./build/bin/main`) and read the message. It reports a missing display, font or sound device. With no sound device the game still runs, silently.

## Layout

- `src/core` game rules and computer player (no I/O, unit tested)
- `src/storage` settings, saved game, history, high scores
- `src/audio` generated sounds and music
- `src/ui` window, widgets and screens
- `assets` font, optional `music/` and `sounds/`
- `tests` unit tests
- `legacy` the original console version (not built)

Saved data lives in the per-user data folder (`%APPDATA%\BingoGame`, `~/Library/Application Support/BingoGame` or `~/.local/share/BingoGame`).
