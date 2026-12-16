# ChessEngine (v5.0.0)

[Francais](#francais) | [English](#english)

---

## Francais

Moteur de jeu d'echecs developpe en C++20 moderne, reposant sur une representation par Bitboards (`std::bitset<64>`), une architecture modulaire CMake, une intelligence artificielle Min-Max avec elagage Alpha-Beta, une interface graphique interactive en C++ natif (SFML 2.6.2) et une suite de tests unitaires automatises avec GoogleTest.

### Specifications & Technologies

- **Version :** 5.0.0
- **Langage :** C++ (Standard C++20 strict)
- **Systeme de Build :** CMake (>= 3.20)
- **Interface Graphique :** SFML 2.6.2 (liaison statique automatique via `FetchContent`)
- **Tests Unitaires :** GoogleTest (v1.15.2 via `FetchContent`) & CTest (17 tests)
- **Architecture :** Separation stricte entre le coeur metier (`Chess::Core`), l'interface graphique (`GuiClient`), l'interface console (`Client`) et les tests (`unit_tests`)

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
  - Support complet des regles speciales (double poussee, prise en passant, promotions et sous-promotions en 4 pieces, petit et grand roque) et generation dediee des captures (`generateLegalCaptures`).
  - Valide par tests unitaires GoogleTest et **Perft** sur la position initiale (profondeurs 1 a 3 : 20, 400 et 8 902 noeuds).
- **Intelligence Artificielle (`Engine`) :**
  - Recherche du meilleur coup (`findBestMove`) par approfondissement iteratif (*Iterative Deepening*) et algorithme Min-Max avec elagage **Alpha-Beta** (`alphabeta`), plafonnee a **4 secondes** par coup.
  - Detection des nœuds terminaux (echec et mat avec preference pour les mats rapides, et pat).
  - Fonction d'evaluation modulaire (`evaluatePosition`) combinant le bilan materiel en centipions (`evaluateMaterial`), le controle du centre et du centre elargi (`evaluateCenterControl`) et la securite du roi (`evaluateKingSafety`).
- **Interface Graphique Interactive (`GuiClient`) :**
  - Menu de configuration au demarrage (et touche `M`) permettant de choisir le mode et les couleurs : **Humain vs Humain**, **Humain (Blancs) vs IA**, **IA (Blancs) vs Humain** ou **IA vs IA**.
  - Calcul asynchrone des coups de l'IA (`std::async`) sans bloquer le rendu SFML a 60 FPS.
  - Rendu 2D du damier 8x8 (`800x800`) avec sprites PNG des 12 pieces (`assets/pieces/`), indices des coups legaux et menu contextuel de promotion et sous-promotion.
  - Arbitrage en temps reel dans la barre de titre (trait actif, reflexion de l'IA, echec, echec et mat, pat), raccourcis (`Z` ou clic droit pour annuler un coup, `R` pour reinitialiser, `1`–`4` pour changer de mode) et mode `headless` testable via GoogleTest (`test_guiclient.cpp`).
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
# 1. Configurer le projet (telecharge SFML 2.6.2 et GoogleTest automatiquement)
cmake -G "MinGW Makefiles" -B build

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

Chess engine developed in modern C++20, built on a Bitboard representation (`std::bitset<64>`), a modular CMake architecture, a Min-Max Alpha-Beta artificial intelligence, an interactive native C++ graphical interface (SFML 2.6.2), and an automated unit test suite powered by GoogleTest.

### Specifications & Technologies

- **Version:** 5.0.0
- **Language:** C++ (Strict C++20 standard)
- **Build System:** CMake (>= 3.20)
- **Graphical Interface:** SFML 2.6.2 (automatic static linking via `FetchContent`)
- **Unit Testing:** GoogleTest (v1.15.2 via `FetchContent`) & CTest (17 tests)
- **Architecture:** Strict separation between core engine logic (`Chess::Core`), graphical interface (`GuiClient`), console interface (`Client`), and unit tests (`unit_tests`)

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
  - Complete support for special rules (double pawn push, en passant, 4-piece promotions and underpromotions, kingside/queenside castling) and dedicated tactical capture generation (`generateLegalCaptures`).
  - Verified with GoogleTest unit tests and **Perft** on the starting position (depths 1 to 3: 20, 400, and 8,902 nodes).
- **Artificial Intelligence (`Engine`):**
  - Best move search (`findBestMove`) using Iterative Deepening and Min-Max with **Alpha-Beta** pruning (`alphabeta`), capped at **4 seconds** per move.
  - Terminal node detection (checkmate preferring faster mates, and stalemate).
  - Modular evaluation function (`evaluatePosition`) combining centipawn material balance (`evaluateMaterial`), core and extended center control (`evaluateCenterControl`), and king safety (`evaluateKingSafety`).
- **Interactive Graphical Interface (`GuiClient`):**
  - Startup setup menu (and `M` shortcut) to select game mode and colors: **Human vs Human**, **Human (White) vs AI**, **AI (White) vs Human**, or **AI vs AI**.
  - Asynchronous AI move computation (`std::async`) keeping the SFML 60 FPS render loop responsive.
  - 2D rendering of the 8x8 board (`800x800`) with PNG sprites for all 12 pieces (`assets/pieces/`), legal move hints, and an interactive promotion/underpromotion menu.
  - Real-time game state status in the window title (active turn, AI thinking status, check, checkmate, stalemate), shortcuts (`Z` or right-click to undo, `R` to reset, `1`–`4` to switch modes), and a `headless` mode tested with GoogleTest (`test_guiclient.cpp`).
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
# 1. Configure the project (automatically fetches SFML 2.6.2 and GoogleTest)
cmake -G "MinGW Makefiles" -B build

# 2. Build all targets (Core, GUI, CLI, and Tests)
cmake --build build --parallel

# 3. Launch the SFML graphical interface (from project root)
.\build\chess_gui.exe

# 4. Run unit tests
ctest --test-dir build --output-on-failure
```

For the complete list of build and per-target test commands (`-DBUILD_GUI=OFF`, `-DBUILD_TESTS=OFF`, etc.), see [docs/BUILD_COMMANDS.md](docs/BUILD_COMMANDS.md).