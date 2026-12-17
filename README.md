# ChessEngine (v6.0.0)

[Francais](#francais) | [English](#english)

---

## Francais

Moteur de jeu d'echecs developpe en C++20 moderne, reposant sur une representation par Bitboards (`std::bitset<64>`), une architecture modulaire CMake, une intelligence artificielle Alpha-Beta avec tri des coups et Quiescence Search, une interface graphique interactive en C++ natif (SFML 2.6.2) et une suite de tests unitaires automatises avec GoogleTest.

### Specifications & Technologies

- **Version :** 6.0.0
- **Langage :** C++ (Standard C++20 strict)
- **Systeme de Build :** CMake (>= 3.20)
- **Interface Graphique :** SFML 2.6.2 (liaison statique automatique via `FetchContent`)
- **Tests Unitaires :** GoogleTest (v1.15.2 via `FetchContent`) & CTest (21 tests)
- **Architecture :** Separation stricte entre le coeur metier (`Chess::Core`), l'interface graphique (`GuiClient`), l'interface console (`Client`) et les tests (`unit_tests`)

### Nouveautes de la Version 6.0.0

- **Recherche & Elagage avances (`Engine`) :**
  - Approfondissement iteratif (*Iterative Deepening*) couple a l'elagage **Alpha-Beta** plafonne a **4 secondes** par coup.
  - Tri des coups (*Move Ordering*) : coup PV de l'iteration precedente, promotions, captures **MVV-LVA** et *Killer Moves*.
  - **Quiescence Search** sur les captures legales (`generateLegalCaptures`) pour eliminer l'effet d'horizon.
- **Evaluation positionnelle (*Tapered Evaluation*) :**
  - Interpolation progressive entre milieu de partie et finale selon la phase de jeu.
  - Tables de position par piece (*Piece-Square Tables* — PST) incluant deux tables distinctes pour le Roi (milieu de partie vs finale).
  - Structure de pions (penalites pour pions doubles et isoles, bonus croissant pour pions passes).
  - Bonus de paire de fous, tours sur colonnes ouvertes/semi-ouvertes, controle du centre et securite du roi (bouclier de pions et pression adverse).
- **Telemetrie & Logs IA en temps reel :**
  - Structure `SearchStats` (`getLastSearchStats()`) exposant la profondeur atteinte, le score, le nombre de noeuds (totaux et *Quiescence*), le taux de coupures Alpha-Beta, le temps ecoule et les `NPS`.
  - Trois niveaux de logs configurables (`LogLevel::Off`, `Summary`, `Detailed`) commutables en jeu via la touche **`L`**.
- **Performances & Qualite :**
  - ~450k–530k NPS en mode `Release` (profondeur 6–7 reguliere en 4 s), taux de coupures Alpha-Beta autour de 47–57 %.
  - Refactorisation de `Engine` et `GuiClient` (lisibilite accrue, facteurs communs extraits) et ajout d'un test unitaire pour `SearchStats` (21/21 tests valides).

### Etat Actuel du Projet

- **Types & Structures (`Types.hpp`) :** Representation des pieces, couleurs, cases (`a1`–`h8`), droits de roque, coups (`Move`) et historique d'annulation (`UndoState`).
- **Echiquier (`Board`) :**
  - Gestion de 13 Bitboards (12 par type/couleur de piece + cases vides).
  - Execution et annulation de coups (`makeMove` / `unmakeMove`) incluant roques, prise en passant, promotions et horloge des 50 coups.
  - Detection d'attaques et d'echec (`isSquareAttacked`, `isInCheck`).
  - Affichage console de la position et des metadonnees (`print`).
- **Generateur de Coups (`MoveGenerator`) :**
  - Generation modulaire des coups pseudo-legaux par type de piece avec extraction rapide via `std::countr_zero`.
  - Filtrage des coups 100 % legaux (`generateLegalMoves`) et generation dediee des captures (`generateLegalCaptures`).
  - Valide par tests unitaires GoogleTest et **Perft** sur la position initiale (profondeurs 1 a 3 : 20, 400 et 8 902 noeuds).
- **Interface Graphique Interactive (`GuiClient`) :**
  - Menu de configuration au demarrage (et touche `M`) : **Humain vs Humain**, **Humain (Blancs) vs IA**, **IA (Blancs) vs Humain** ou **IA vs IA**.
  - Calcul asynchrone des coups de l'IA (`std::async`) sans bloquer le rendu SFML a 60 FPS.
  - Rendu 2D du damier 8x8 (`800x800`) avec sprites PNG (`assets/pieces/`), indices des coups legaux et menu de promotion/sous-promotion.
  - Raccourcis : `Z` ou clic droit pour annuler, `R` pour reinitialiser, `1`–`4` pour changer de mode, `L` pour basculer le niveau de logs IA (`DETAILLE` / `RESUME` / `OFF`), mode `headless` teste via GoogleTest.
- **Module en cours de developpement :**
  - `Client` : Boucle interactive en console (squelette pret).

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
│   └── GuiClient.hpp
├── src/
│   ├── Board.cpp
│   ├── MoveGenerator.cpp
│   ├── Engine.cpp
│   ├── Client.cpp
│   ├── GuiClient.cpp
│   ├── main.cpp
│   └── gui_main.cpp
└── tests/
    ├── test_board.cpp
    ├── test_movegenerator.cpp
    ├── test_engine.cpp
    ├── test_client.cpp
    └── test_guiclient.cpp
```

### Compilation, Execution et Tests

#### Prerequis

- Un compilateur compatible C++20 (GCC 10+, Clang 12+, ou MSVC 2019+)
- CMake 3.20 ou superieur

#### Commandes rapides (MinGW / Windows)

```powershell
# 1. Configurer le projet en mode Release optimise (recommande pour l'IA)
cmake -G "MinGW Makefiles" -B build -DCMAKE_BUILD_TYPE=Release

# 2. Compiler tout le projet (Coeur, GUI, CLI et Tests)
cmake --build build --parallel

# 3. Lancer l'interface graphique SFML (depuis la racine du projet)
.\build\chess_gui.exe

# 4. Executer les tests unitaires
ctest --test-dir build --output-on-failure
```

Pour la liste complete des commandes de build et de tests par cible (`-DBUILD_GUI=OFF`, `-DBUILD_TESTS=OFF`, etc.), consulter [docs/BUILD_COMMANDS.md](docs/BUILD_COMMANDS.md).

---

## English

Chess engine developed in modern C++20, built on a Bitboard representation (`std::bitset<64>`), a modular CMake architecture, an Alpha-Beta artificial intelligence with move ordering and Quiescence Search, an interactive native C++ graphical interface (SFML 2.6.2), and an automated unit test suite powered by GoogleTest.

### Specifications & Technologies

- **Version:** 6.0.0
- **Language:** C++ (Strict C++20 standard)
- **Build System:** CMake (>= 3.20)
- **Graphical Interface:** SFML 2.6.2 (automatic static linking via `FetchContent`)
- **Unit Testing:** GoogleTest (v1.15.2 via `FetchContent`) & CTest (21 tests)
- **Architecture:** Strict separation between core engine logic (`Chess::Core`), graphical interface (`GuiClient`), console interface (`Client`), and unit tests (`unit_tests`)

### What's New in Version 6.0.0

- **Advanced Search & Pruning (`Engine`):**
  - Iterative Deepening paired with **Alpha-Beta** pruning, capped at **4 seconds** per move.
  - Move ordering: previous-iteration PV move, promotions, **MVV-LVA** captures, and Killer Moves.
  - **Quiescence Search** over legal captures (`generateLegalCaptures`) to eliminate the horizon effect.
- **Positional Evaluation (Tapered Evaluation):**
  - Smooth phase interpolation between middlegame and endgame.
  - Piece-Square Tables (PST) including separate middlegame and endgame tables for the King.
  - Pawn structure (doubled and isolated pawn penalties, rank-scaled passed pawn bonuses).
  - Bishop pair bonus, open/semi-open file rook bonuses, center control, and king safety (pawn shield and enemy pressure).
- **Real-Time AI Telemetry & Logging:**
  - `SearchStats` struct (`getLastSearchStats()`) exposing completed depth, score, nodes (total and quiescence), Alpha-Beta cutoff rate, elapsed time, and `NPS`.
  - Three configurable log levels (`LogLevel::Off`, `Summary`, `Detailed`), toggled live in-game with the **`L`** key.
- **Performance & Code Quality:**
  - ~450k–530k NPS in `Release` mode (consistent depth 6–7 in 4 s), with Alpha-Beta cutoff rates around 47–57%.
  - Refactored `Engine` and `GuiClient` for readability and maintainability, plus a new `SearchStats` unit test (21/21 tests passing).

### Current Project Status

- **Types & Structures (`Types.hpp`):** Representation of pieces, colors, squares (`a1`–`h8`), castling rights, moves (`Move`), and undo history (`UndoState`).
- **Board (`Board`):**
  - Management of 13 Bitboards (12 per piece type/color + empty squares).
  - Move execution and rollback (`makeMove` / `unmakeMove`) supporting castling, en passant, promotions, and the 50-move rule clock.
  - Attack and check detection (`isSquareAttacked`, `isInCheck`).
  - Console rendering of the board state and game metadata (`print`).
- **Move Generator (`MoveGenerator`):**
  - Modular pseudo-legal move generation per piece type using fast bit scanning via `std::countr_zero`.
  - Full legal move filtering (`generateLegalMoves`) and dedicated tactical capture generation (`generateLegalCaptures`).
  - Verified with GoogleTest unit tests and **Perft** on the starting position (depths 1 to 3: 20, 400, and 8,902 nodes).
- **Interactive Graphical Interface (`GuiClient`):**
  - Startup setup menu (and `M` shortcut): **Human vs Human**, **Human (White) vs AI**, **AI (White) vs Human**, or **AI vs AI**.
  - Asynchronous AI move computation (`std::async`) keeping the SFML 60 FPS render loop responsive.
  - 2D rendering of the 8x8 board (`800x800`) with PNG sprites (`assets/pieces/`), legal move hints, and an interactive promotion/underpromotion menu.
  - Shortcuts: `Z` or right-click to undo, `R` to reset, `1`–`4` to switch modes, `L` to cycle AI performance log levels (`Detailed` / `Summary` / `Off`), plus a `headless` mode tested with GoogleTest.
- **Module in progress:**
  - `Client`: Interactive console game loop (skeleton ready).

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
│   └── GuiClient.hpp
├── src/
│   ├── Board.cpp
│   ├── MoveGenerator.cpp
│   ├── Engine.cpp
│   ├── Client.cpp
│   ├── GuiClient.cpp
│   ├── main.cpp
│   └── gui_main.cpp
└── tests/
    ├── test_board.cpp
    ├── test_movegenerator.cpp
    ├── test_engine.cpp
    ├── test_client.cpp
    └── test_guiclient.cpp
```

### Build, Run & Test

#### Prerequisites

- A C++20-compliant compiler (GCC 10+, Clang 12+, or MSVC 2019+)
- CMake 3.20 or higher

#### Quick Start (MinGW / Windows)

```powershell
# 1. Configure the project in optimized Release mode (recommended for AI performance)
cmake -G "MinGW Makefiles" -B build -DCMAKE_BUILD_TYPE=Release

# 2. Build all targets (Core, GUI, CLI, and Tests)
cmake --build build --parallel

# 3. Launch the SFML graphical interface (from project root)
.\build\chess_gui.exe

# 4. Run unit tests
ctest --test-dir build --output-on-failure
```

For the complete list of build and per-target test commands (`-DBUILD_GUI=OFF`, `-DBUILD_TESTS=OFF`, etc.), see [docs/BUILD_COMMANDS.md](docs/BUILD_COMMANDS.md).