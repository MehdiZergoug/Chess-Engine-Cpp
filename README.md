# ChessEngine

[Francais](#francais) | [English](#english)

---

## Francais

Moteur de jeu d'echecs en console developpe en C++20 moderne, reposant sur une representation par Bitboards (`std::bitset<64>`), une architecture modulaire CMake et une suite de tests unitaires automatises avec GoogleTest.

### Specifications & Technologies

- **Langage :** C++ (Standard C++20 strict)
- **Systeme de Build :** CMake (>= 3.20)
- **Tests Unitaires :** GoogleTest (v1.15.2 via `FetchContent`) & CTest (12 tests)
- **Architecture :** Separation entre le coeur metier (`Chess::Core`), l'interface console (`Client`) et les tests (`unit_tests`)

### Etat Actuel du Projet

- **Types & Structures (`Types.hpp`) :** Representation des pieces, couleurs, cases (`a1`–`h8`), droits de roque, coups (`Move`) et historique d'annulation (`UndoState`).
- **Echiquier (`Board`) :**
  - Gestion de 13 Bitboards (12 par type/couleur de piece + cases vides).
  - Execution et annulation de coups (`makeMove` / `unmakeMove`) incluant roques, prise en passant, promotions et horloge des 50 coups.
  - Detection d'attaques et d'echec (`isSquareAttacked`, `isInCheck`).
  - Affichage console de la position et des metadonnees (`print`).
- **Generateur de Coups (`MoveGenerator`) :**
  - Generation modulaire des coups pseudo-legaux par type de piece (pions, cavaliers, fous, tours, dames, roi, roques) avec extraction rapide via `std::countr_zero`.
  - Filtrage des coups 100 % legaux (`generateLegalMoves`) garantissant la securite du roi (gestion des clouages et sorties d'echec).
  - Support complet des regles speciales (double poussee, prise en passant, promotions en 4 pieces, petit et grand roque) et generation dediee des captures (`generateLegalCaptures`).
  - Valide par tests unitaires GoogleTest et **Perft** sur la position initiale (profondeurs 1 a 3 : 20, 400 et 8 902 noeuds).
- **Modules en cours de developpement :**
  - `Engine` : Recherche du meilleur coup (squelette pret).
  - `Client` : Boucle interactive en console (squelette pret).

### Structure du Projet

```text
.
├── CMakeLists.txt
├── README.md
├── docs/
│   └── BUILD_COMMANDS.md
├── include/
│   ├── Types.hpp
│   ├── Board.hpp
│   ├── MoveGenerator.hpp
│   ├── Engine.hpp
│   └── Client.hpp
├── src/
│   ├── Board.cpp
│   ├── MoveGenerator.cpp
│   ├── Engine.cpp
│   ├── Client.cpp
│   └── main.cpp
└── tests/
    ├── test_board.cpp
    ├── test_movegenerator.cpp
    ├── test_engine.cpp
    └── test_client.cpp
```

### Compilation, Execution et Tests

#### Prerequis

- Un compilateur compatible C++20 (GCC 10+, Clang 12+, ou MSVC 2019+)
- CMake 3.20 ou superieur

#### Commandes rapides (MinGW / Windows)

```powershell
cmake -G "MinGW Makefiles" -B build

cmake --build build

.\build\chess_engine.exe

ctest --test-dir build --output-on-failure
```

Pour la liste complete des commandes de build et de tests par cible, consulter [docs/BUILD_COMMANDS.md](docs/BUILD_COMMANDS.md).

---

## English

Console chess engine developed in modern C++20, built on a Bitboard representation (`std::bitset<64>`), a modular CMake architecture, and an automated unit test suite powered by GoogleTest.

### Specifications & Technologies

- **Language:** C++ (Strict C++20 standard)
- **Build System:** CMake (>= 3.20)
- **Unit Testing:** GoogleTest (v1.15.2 via `FetchContent`) & CTest (12 tests)
- **Architecture:** Separation between core engine logic (`Chess::Core`), console interface (`Client`), and unit tests (`unit_tests`)

### Current Project Status

- **Types & Structures (`Types.hpp`):** Representation of pieces, colors, squares (`a1`–`h8`), castling rights, moves (`Move`), and undo history (`UndoState`).
- **Board (`Board`):**
  - Management of 13 Bitboards (12 per piece type/color + empty squares).
  - Move execution and rollback (`makeMove` / `unmakeMove`) supporting castling, en passant, promotions, and the 50-move rule clock.
  - Attack and check detection (`isSquareAttacked`, `isInCheck`).
  - Console rendering of the board state and game metadata (`print`).
- **Move Generator (`MoveGenerator`):**
  - Modular pseudo-legal move generation per piece type (pawns, knights, bishops, rooks, queens, king, castling) using fast bit scanning via `std::countr_zero`.
  - Full legal move filtering (`generateLegalMoves`) ensuring king safety (pins and check evasions).
  - Complete support for special rules (double pawn push, en passant, 4-piece promotions, kingside/queenside castling) and dedicated tactical capture generation (`generateLegalCaptures`).
  - Verified with GoogleTest unit tests and **Perft** on the starting position (depths 1 to 3: 20, 400, and 8,902 nodes).
- **Modules in progress:**
  - `Engine`: Best move search algorithm (skeleton ready).
  - `Client`: Interactive console game loop (skeleton ready).

### Project Structure

```text
.
├── CMakeLists.txt
├── README.md
├── docs/
│   └── BUILD_COMMANDS.md
├── include/
│   ├── Types.hpp
│   ├── Board.hpp
│   ├── MoveGenerator.hpp
│   ├── Engine.hpp
│   └── Client.hpp
├── src/
│   ├── Board.cpp
│   ├── MoveGenerator.cpp
│   ├── Engine.cpp
│   ├── Client.cpp
│   └── main.cpp
└── tests/
    ├── test_board.cpp
    ├── test_movegenerator.cpp
    ├── test_engine.cpp
    └── test_client.cpp
```

### Build, Run & Test

#### Prerequisites

- A C++20-compliant compiler (GCC 10+, Clang 12+, or MSVC 2019+)
- CMake 3.20 or higher

#### Quick Start (MinGW / Windows)

```powershell
cmake -G "MinGW Makefiles" -B build

cmake --build build

.\build\chess_engine.exe

ctest --test-dir build --output-on-failure
```

For the complete list of build and per-target test commands, see [docs/BUILD_COMMANDS.md](docs/BUILD_COMMANDS.md).