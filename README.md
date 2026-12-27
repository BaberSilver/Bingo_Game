# Bingo

Two-player Bingo with an SFML 3 GUI.

Each player gets an N x N card (3 to 10) with the numbers 1 to N x N in random order. Players take turns picking a number from their own card; it is crossed out on both cards. The first card with N complete lines (rows, columns, diagonals) wins.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/bin/main
```

SFML is downloaded automatically. On Linux install its dependencies first (X11, OpenGL, FreeType, HarfBuzz, FLAC, Vorbis, udev, MbedTLS and libssh2 dev packages; see the SFML docs).

## Controls

Menus, boards and settings work with the mouse, the keyboard, or both (Settings > Controls).
Keyboard: arrows / WASD to move, Enter or Space to select, Esc to go back or pause, F11 for fullscreen.

## Play modes

- Two players on one computer.
- Against the computer (Easy, Normal or Hard) from the New Game screen.
- Online: two machines on the same network (or over the internet), see below.

## Play online

1. One player: **Play Online > Host a game**. The screen shows an address like `192.168.1.5` and port 53000. Choose the board size there.
2. Other player: **Play Online > Join a game**. Games hosted on the same network are listed automatically (press **Search again** or F5 to refresh): pick one. Otherwise type or paste (Ctrl+V) the host's address and press Connect. Use `address:port` if the host changed the port.
3. The match starts as soon as the join succeeds. Each player clicks only on their own turn.

During an online match:
- **Chat**: press Tab (or click Chat), type, Enter to send, Esc to cancel. Messages appear under the last-pick ball and fade away.
- **Rematch**: after a match both players can press Rematch. When both have, the host deals a new game.
- **Dropped connection**: the game pauses with "Connection lost" while both machines retry for up to 60 seconds, then the host's copy of the game is sent over again so nothing is lost. Choosing Leave Game, or closing the window normally, ends the match for both.

Same Wi-Fi / LAN works straight away. Over the internet the host must forward TCP port 53000 on their router (or both players join a VPN such as Tailscale / ZeroTier and use the VPN address; the automatic search only works on the local network, it uses UDP port 53001). The first start may trigger a firewall prompt: allow it. Only small messages are sent (a number per turn, chat lines); there is no account or server, and nothing is encrypted.

## Music

Three tracks are built in (made by the game itself, no files needed): Calm Garden, Lucky Rush and Midnight. Change them in **Settings > Music track**.

**Add your own songs inside the game:** Settings > Your own music. Paste the full path of a `.ogg`, `.wav`, `.flac` or `.mp3` file and press Add. The game checks the file, copies it to its own music folder and plays it. The same screen lists your songs (click Play / Remove, or with the keyboard: Tab to the list, Up/Down to choose, Enter to play, Delete to remove) and has an "Open music folder" button; you can also drop files into that folder yourself. Removing a song deletes only the game's copy.

## Shipping music and sounds with the game

Developers can also copy files into the `assets` folder and build again (the build copies `assets` next to the game):

- `assets/music/` - any `.ogg`, `.wav`, `.flac` or `.mp3` file becomes an extra background track (Settings > Music track). The file name is shown as the track name. `.ogg` is recommended: small and it loops cleanly.
- `assets/sounds/` - `click`, `pick`, `error` and `win` (with `.ogg`, `.wav`, `.flac` or `.mp3`) replace the generated effects. Keep them short.

You can also put an `assets` folder next to the built game and edit it there without rebuilding. Only use files you have the right to use (for example CC0 sets from Kenney.nl or OpenGameArt.org).

## Tests

```
cmake -B build -DBINGO_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

They cover the board, the rules, the computer player, the save/network game text and the network messages (`tests/`). GitHub Actions (`.github/workflows/build.yml`) builds the game and runs them on Linux (gcc and clang), Windows and macOS for every push.

## If the game does not open

Start it from a terminal (`./build/bin/main`) and read the message. It reports a missing display, font or sound device. With no sound device the game still runs, silently.

## Layout

- `src/core` game rules and computer player (no I/O, unit tested)
- `src/net` TCP connection, messages and LAN discovery for online play
- `src/storage` settings, saved game, history, high scores
- `src/audio` sound effects, built-in tracks, your music library
- `src/ui` window, widgets and screens
- `assets` font, optional `music/` and `sounds/`
- `tests` unit tests
- `legacy` the original console version (not built)

Saved data lives in the per-user data folder (`%APPDATA%\BingoGame`, `~/Library/Application Support/BingoGame` or `~/.local/share/BingoGame`).
