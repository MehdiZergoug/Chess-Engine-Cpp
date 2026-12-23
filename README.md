# ChessEngine (v8.0.0)

[Francais](#francais) | [English](#english)

---

## Francais

Moteur de jeu d'echecs developpe en C++20 moderne, reposant sur une representation par Bitboards (`std::bitset<64>`), une architecture CMake modulaire et strictement isolee, un moteur de recherche avance (Alpha-Beta, Table de Transposition Zobrist, *Null Move Pruning*, *PVS/LMR*, *Quiescence Search*), un **module UCI complet** compatible avec CuteChess / Arena, une interface graphique interactive en C++ natif (SFML 2.6.2) et une suite de **26 tests unitaires** automatises avec GoogleTest.

### Specifications & Technologies

- **Version :** 8.0.0
- **Langage :** C++ (Standard C++20 strict)
- **Systeme de Build :** CMake (>= 3.20)
- **Protocole UCI :** Module statique isole `Chess::Uci` & binaire `chess_uci.exe` (aucune dependance externe)
- **Interface Graphique :** SFML 2.6.2 (liaison statique automatique via `FetchContent`)
- **Tests Unitaires :** GoogleTest (v1.15.2 via `FetchContent`) & CTest (26 tests)
- **Architecture :** Separation stricte entre le coeur metier (`Chess::Core`), le protocole UCI (`Chess::Uci`), l'interface graphique (`GuiClient`), l'interface console (`Client`) et les tests (`unit_tests`)

### Nouveautes de la Version 8.0.0

- **Module UCI Encapsule & Isole (`Chess::Uci`) :**
  - Nouvelle bibliotheque statique `chess_uci_lib` (alias `Chess::Uci`) et binaire `chess_uci.exe`, pilotables independamment via l'option CMake `BUILD_UCI`.
  - Support des commandes UCI standard : `uci`, `isready`, `ucinewgame`, `position startpos/fen ... moves ...`, `go movetime/wtime/btime/winc/binc/movestogo/depth/infinite`, `stop` et `quit`.
  - Logs console IA automatiquement desactives (`LogLevel::Off`) en mode UCI pour garantir une sortie `stdout` strictement conforme au protocole.
- **Chargement FEN (`Board::loadFromFEN`) :**
  - Prise en charge complete du parsing FEN (placement des pieces, trait, droits de roque, case en passant, demi-coups et numero du tour) avec validation stricte qui preserve la position courante en cas de chaine invalide.
- **Gestion dynamique du temps :**
  - Suppression de la bride artificielle de 4 secondes dans `Engine` et `UciClient` : l'interface SFML conserve un temps par defaut de 4 s (`DEFAULT_SEARCH_TIME_MS`), tandis que CuteChess pilote librement le temps de reflexion jusqu'a un plafond de securite d'1 heure (`MAX_SEARCH_TIME_MS = 3600000`).
- **Moteur de Recherche Avance (`Engine`) :**
  - **Table de Transposition Zobrist** (1 048 576 entrees, ~24 Mo) avec stockage des bornes exactes/inferieures/superieures et du meilleur coup.
  - **Null Move Pruning**, **Principal Variation Search (PVS)** et **Late Move Reductions (LMR)** (incluant la correction critique de recursion a `depth=1`).
  - **Quiescence Search** avec **Delta Pruning** et detection des repetitions de position.
  - **Evaluation positionnelle (*Tapered Evaluation*) :** interpolation milieu de partie/finale, PST (dont deux tables pour le Roi), structure de pions, paire de fous, tours sur colonnes ouvertes/semi-ouvertes, controle du centre et securite du roi.
- **Performances & Tests :**
  - ~500k–600k NPS en mode `Release` (~2,0 a 2,4 millions de noeuds en ~4 s ; profondeur 12–16 en finale).
  - 26/26 tests unitaires GoogleTest valides, incluant la nouvelle suite `tests/test_uci.cpp` (protocole UCI, parsing FEN et mat en 1).
  - **Resultat d'etalonnage CuteChess (`1 min + 1 s`) :** **10 - 0 - 0** face a `Stockfish 2000` (1 mat avec les Noirs et 9 victoires par adjudication), situant **ChessEngine 8** probablement au-dela de ~2350 Elo sur cette echelle.

### Structure du Projet

```text
.
├── CMakeLists.txt
├── README.md
├── assets/
│   └── pieces/
│       ├── w_pawn.png   ... w_king.png
│       └── b_pawn.png   ... b_king.png
├── docs/
│   └── BUILD_COMMANDS.md
├── include/
│   ├── Types.hpp
│   ├── Board.hpp
│   ├── MoveGenerator.hpp
│   ├── Engine.hpp
│   ├── Client.hpp
│   ├── GuiClient.hpp
│   └── UciClient.hpp
├── src/
│   ├── Board.cpp
│   ├── MoveGenerator.cpp
│   ├── Engine.cpp
│   ├── Client.cpp
│   ├── GuiClient.cpp
│   ├── UciClient.cpp
│   ├── main.cpp
│   ├── gui_main.cpp
│   └── uci_main.cpp
└── tests/
    ├── test_board.cpp
    ├── test_movegenerator.cpp
    ├── test_engine.cpp
    ├── test_client.cpp
    ├── test_guiclient.cpp
    └── test_uci.cpp
```

### Compilation, Execution et Tests

#### Prerequis

- Un compilateur compatible C++20 (GCC 10+, Clang 12+, ou MSVC 2019+)
- CMake 3.20 ou superieur

#### Commandes rapides (MinGW / Windows)

```powershell
# 1. Configurer le projet en mode Release optimise (recommande pour l'IA et UCI)
cmake -G "MinGW Makefiles" -B build -DCMAKE_BUILD_TYPE=Release

# 2. Compiler tout le projet (Coeur, CLI, UCI, GUI et Tests)
cmake --build build --parallel

# 3. Lancer l'interface graphique SFML (depuis la racine du projet)
.\build\chess_gui.exe

# 4. Lancer le binaire UCI (pour test manuel ou connexion dans CuteChess / Arena)
.\build\chess_uci.exe

# 5. Executer la suite de tests unitaires (26 tests)
ctest --test-dir build --output-on-failure
```

Pour la liste complete des commandes de build et de tests par cible (`-DBUILD_UCI=OFF`, `-DBUILD_GUI=OFF`, `-DBUILD_TESTS=OFF`, etc.), consulter [docs/BUILD_COMMANDS.md](docs/BUILD_COMMANDS.md).

---

## English

Chess engine developed in modern C++20, built on a Bitboard representation (`std::bitset<64>`), a strictly isolated modular CMake architecture, an advanced search engine (Alpha-Beta, Zobrist Transposition Table, Null Move Pruning, PVS/LMR, Quiescence Search), a full **UCI protocol module** compatible with CuteChess / Arena, an interactive native C++ graphical interface (SFML 2.6.2), and an automated **26-test** GoogleTest suite.

### Specifications & Technologies

- **Version:** 8.0.0
- **Language:** C++ (Strict C++20 standard)
- **Build System:** CMake (>= 3.20)
- **UCI Protocol:** Isolated static library `Chess::Uci` & executable `chess_uci.exe` (no external dependencies)
- **Graphical Interface:** SFML 2.6.2 (automatic static linking via `FetchContent`)
- **Unit Testing:** GoogleTest (v1.15.2 via `FetchContent`) & CTest (26 tests)
- **Architecture:** Strict separation between core engine logic (`Chess::Core`), UCI protocol (`Chess::Uci`), graphical interface (`GuiClient`), console interface (`Client`), and unit tests (`unit_tests`)

### What's New in Version 8.0.0

- **Encapsulated & Isolated UCI Module (`Chess::Uci`):**
  - New `chess_uci_lib` static library (alias `Chess::Uci`) and `chess_uci.exe` executable, independently toggleable via the `BUILD_UCI` CMake option.
  - Supports standard UCI commands: `uci`, `isready`, `ucinewgame`, `position startpos/fen ... moves ...`, `go movetime/wtime/btime/winc/binc/movestogo/depth/infinite`, `stop`, and `quit`.
  - Automatically disables AI console logging (`LogLevel::Off`) in UCI mode to keep `stdout` strictly protocol-compliant.
- **FEN Loading (`Board::loadFromFEN`):**
  - Full FEN parsing (piece placement, side to move, castling rights, en passant square, half-move clock, and full-move number) with strict validation that preserves the previous board state on invalid input.
- **Dynamic Time Management:**
  - Removed the hard-coded 4-second cap in `Engine` and `UciClient`: the SFML GUI keeps a 4 s default (`DEFAULT_SEARCH_TIME_MS`), while CuteChess can dynamically control search time up to a 1-hour safety ceiling (`MAX_SEARCH_TIME_MS = 3600000`).
- **Advanced Search Engine (`Engine`):**
  - **Zobrist Transposition Table** (1,048,576 entries, ~24 MB) storing exact/lower/upper bounds and best moves.
  - **Null Move Pruning**, **Principal Variation Search (PVS)**, and **Late Move Reductions (LMR)** (including the critical `depth=1` recursion fix).
  - **Quiescence Search** with **Delta Pruning** and repetition detection.
  - **Positional Evaluation (Tapered Evaluation):** middlegame/endgame phase interpolation, PST (including separate middlegame and endgame King tables), pawn structure, bishop pair, open/semi-open file rook bonuses, center control, and king safety.
- **Performance & Testing:**
  - ~500k–600k NPS in `Release` mode (~2.0M to 2.4M nodes in ~4 s; depth 12–16 in endgames).
  - 26/26 GoogleTest unit tests passing, including the new `tests/test_uci.cpp` suite (UCI handshake, FEN validation, and mate-in-1 detection).
  - **CuteChess Calibration Result (`1 min + 1 s`):** **10 - 0 - 0** against `Stockfish 2000` (1 checkmate as Black and 9 adjudication wins), placing **ChessEngine 8** likely above ~2350 Elo on this scale.

### Project Structure

```text
.
├── CMakeLists.txt
├── README.md
├── assets/
│   └── pieces/
│       ├── w_pawn.png   ... w_king.png
│       └── b_pawn.png   ... b_king.png
├── docs/
│   └── BUILD_COMMANDS.md
├── include/
│   ├── Types.hpp
│   ├── Board.hpp
│   ├── MoveGenerator.hpp
│   ├── Engine.hpp
│   ├── Client.hpp
│   ├── GuiClient.hpp
│   └── UciClient.hpp
├── src/
│   ├── Board.cpp
│   ├── MoveGenerator.cpp
│   ├── Engine.cpp
│   ├── Client.cpp
│   ├── GuiClient.cpp
│   ├── UciClient.cpp
│   ├── main.cpp
│   ├── gui_main.cpp
│   └── uci_main.cpp
└── tests/
    ├── test_board.cpp
    ├── test_movegenerator.cpp
    ├── test_engine.cpp
    ├── test_client.cpp
    ├── test_guiclient.cpp
    └── test_uci.cpp
```

### Build, Run & Test

#### Prerequisites

- A C++20-compliant compiler (GCC 10+, Clang 12+, or MSVC 2019+)
- CMake 3.20 or higher

#### Quick Start (MinGW / Windows)

```powershell
# 1. Configure the project in optimized Release mode (recommended for AI and UCI)
cmake -G "MinGW Makefiles" -B build -DCMAKE_BUILD_TYPE=Release

# 2. Build all targets (Core, CLI, UCI, GUI, and Tests)
cmake --build build --parallel

# 3. Launch the SFML graphical interface (from project root)
.\build\chess_gui.exe

# 4. Launch the UCI executable (for manual testing or CuteChess / Arena integration)
.\build\chess_uci.exe

# 5. Run the unit test suite (26 tests)
ctest --test-dir build --output-on-failure
```

For the complete list of build and per-target test commands (`-DBUILD_UCI=OFF`, `-DBUILD_GUI=OFF`, `-DBUILD_TESTS=OFF`, etc.), see [docs/BUILD_COMMANDS.md](docs/BUILD_COMMANDS.md).