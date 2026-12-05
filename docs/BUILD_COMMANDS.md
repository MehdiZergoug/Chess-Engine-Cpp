# Commandes de Build, Tests et Execution

## Configuration & Nettoyage

* **Premiere configuration (MinGW)**
```powershell
cmake -G "MinGW Makefiles" -B build
```

* **Reinitialisation complete du dossier build**
```powershell
Remove-Item -Recurse -Force build
cmake -G "MinGW Makefiles" -B build
```

* **Purge des fichiers compiles sans retelecharger GoogleTest**
```powershell
cmake --build build --clean-first
```

* **Configurer sans les tests unitaires**
```powershell
cmake -G "MinGW Makefiles" -B build -DBUILD_TESTS=OFF
```

## Compilation (Globale & Par Cible)

* **Compiler tout le projet**
```powershell
cmake --build build
```

* **Compiler en parallele (multi-coeur)**
```powershell
cmake --build build --parallel
```

* **Rebuild uniquement le coeur du moteur (`Board`, `MoveGenerator`, `Engine`)**
```powershell
cmake --build build --target chess_core
```

* **Rebuild uniquement le client et l'executable (`Client`, `main`)**
```powershell
cmake --build build --target chess_engine
```

* **Rebuild uniquement les tests unitaires**
```powershell
cmake --build build --target unit_tests
```

## Execution

* **Lancer l'application**
```powershell
.\build\chess_engine.exe
```

* **Compiler et lancer l'application**
```powershell
cmake --build build --target chess_engine; if ($?) { .\build\chess_engine.exe }
```

## Tests Unitaires (CTest & GoogleTest)

* **Lancer tous les tests (affiche les erreurs si echec)**
```powershell
ctest --test-dir build --output-on-failure
```

* **Lancer tous les tests en mode detaille**
```powershell
ctest --test-dir build -V
```

* **Lancer les tests d'une seule classe (ex. `BoardTest`)**
```powershell
ctest --test-dir build -R BoardTest --output-on-failure
```

* **Compiler et lancer toute la suite de tests**
```powershell
cmake --build build --target unit_tests; if ($?) { ctest --test-dir build --output-on-failure }
```