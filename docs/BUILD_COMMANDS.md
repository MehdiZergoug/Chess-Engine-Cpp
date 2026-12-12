# Commandes de Build, Tests et Execution

## Configuration & Nettoyage

- **Premiere configuration (MinGW)**
```powershell
cmake -G "MinGW Makefiles" -B build
```

- **Reinitialisation complete du dossier build**
```powershell
Remove-Item -Recurse -Force build
cmake -G "MinGW Makefiles" -B build
```

- **Purge des fichiers compiles sans retelecharger SFML ni GoogleTest**
```powershell
cmake --build build --clean-first
```

- **Configurer sans l'interface graphique SFML**
```powershell
cmake -G "MinGW Makefiles" -B build -DBUILD_GUI=OFF
```

- **Configurer sans les tests unitaires**
```powershell
cmake -G "MinGW Makefiles" -B build -DBUILD_TESTS=OFF
```

## Compilation (Globale & Par Cible)

- **Compiler tout le projet (Coeur, CLI, GUI et Tests)**
```powershell
cmake --build build
```

- **Compiler en parallele (multi-coeur)**
```powershell
cmake --build build --parallel
```

- **Rebuild uniquement le coeur du moteur (`Board`, `MoveGenerator`, `Engine`)**
```powershell
cmake --build build --target chess_core
```

- **Rebuild uniquement le client console (`Client`, `main`)**
```powershell
cmake --build build --target chess_engine
```

- **Rebuild uniquement l'interface graphique SFML (`GuiClient`, `gui_main`)**
```powershell
cmake --build build --target chess_gui
```

- **Rebuild uniquement les tests unitaires**
```powershell
cmake --build build --target unit_tests
```

## Execution

- **Lancer l'interface graphique SFML (depuis la racine du projet)**
```powershell
.\build\chess_gui.exe
```

- **Compiler et lancer l'interface graphique SFML**
```powershell
cmake --build build --target chess_gui; if ($?) { .\build\chess_gui.exe }
```

- **Lancer l'application console (CLI)**
```powershell
.\build\chess_engine.exe
```

- **Compiler et lancer l'application console (CLI)**
```powershell
cmake --build build --target chess_engine; if ($?) { .\build\chess_engine.exe }
```

## Tests Unitaires (CTest & GoogleTest)

- **Lancer tous les tests (affiche les erreurs si echec)**
```powershell
ctest --test-dir build --output-on-failure
```

- **Lancer tous les tests en mode detaille**
```powershell
ctest --test-dir build -V
```

- **Lancer les tests d'une seule suite (ex. `GuiClientTest`, `MoveGeneratorTest` ou `BoardTest`)**
```powershell
ctest --test-dir build -R GuiClientTest --output-on-failure
```

- **Compiler et lancer toute la suite de tests**
```powershell
cmake --build build --target unit_tests; if ($?) { ctest --test-dir build --output-on-failure }
```