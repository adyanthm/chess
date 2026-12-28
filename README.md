# Chess

A lightweight, cross-platform chess game written in C with Raylib and ENet. You can play locally on one PC or host a direct 1v1 match over the internet without needing any third-party servers.

Because it supports **IPv6**, direct peer-to-peer hosting works even if you're behind CGNAT.

<p align="center">
  <img src="https://github.com/user-attachments/assets/30ccaf82-7d90-464f-b695-17ef15c62361" alt="Gameplay demo" width="700" />
</p>

## Features

- **Cross-platform:** Builds and works with no issues on Windows, Linux, and macOS.
- **Local & Online 1v1:** Play with yourself on the same PC, or host/join directly over **UDP** port `1234` using ENet.
- **IPv6 & CGNAT-friendly:** Binds and connects using IPv4 or IPv6 addresses, letting you bypass CGNAT issues when playing over IPv4. The host screen shows your address which you can click to copy and share.
- **Supports all chess rules:** Handles castling, en passant, pawn promotion, check, checkmate, stalemate, 50-move rule, threefold repetition, and insufficient material.
- **Custom Themes:** It has three themes: tournament green, wooden brown and arctic blue. You can even customize or add your own themes at `themes.h`.
- **Lightweight:** Since its powered by raylib and built with size optimizations, it ships with a lightweight binary.

## How to Play Online

1. One player clicks **Host a game**. Your IPv6 address will appear on screen—click it to copy it to your clipboard and send it to your opponent.
2. The other player clicks **Join a game**, pastes the address (Ctrl+V works), and hits **Connect** (or `Enter`).
3. The host plays as **White** and the joining player plays as **Black** (with the board automatically flipped)

*Note: You can cancel or go back at any time with `Esc`.*

## Controls

- **Left Click:** Select a piece and move it.
- **1, 2, 3...:** Switch between available board color themes.
- **Ctrl + V:** Paste an IP address on the Join screen.
- **Enter / Esc:** Confirm connection or cancel/back out of menus.

## Building from Source

You'll need **CMake (3.16+)** and a C11 compiler (GCC, Clang, or MSVC). Raylib 5.5 is fetched automatically by CMake, and ENet is bundled in `third_party/`. Everything is linked statically to ensure it works everywhere.

```bash
git clone https://github.com/adyanthm/chess.git 
cd chess

cmake -B build -DCMAKE_BUILD_TYPE=MinSizeRel
cmake --build build --config MinSizeRel
```

The executable will be at build/chess (or build/chess.exe on Windows). CMake also builds a small console utility called nettest for testing networking without the GUI.

## Debug Build & Sanitizers

If you want debug symbols (and a console window on Windows) or Address/Undefined Behavior sanitizers on Linux/macOS:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_SANITIZERS=ON
cmake --build build
```

## Todo

- Random sides (white / black) instead of host always playing white.
- Resign optimizations
- Draw offer / accept flow
- Move & Game history UI (Moves are already recorded internally, but just not displayed)
