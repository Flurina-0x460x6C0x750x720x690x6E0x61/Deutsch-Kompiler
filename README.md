# Deutsch-Kompiler

Kompiler für eine Programmiersprache mit deutscher, natürlichsprachlicher Syntax
(Dateiendung `.deu`). Die Sprache ist in `Spezifikationen.md` beschrieben.

**Stand:** Planungs- und Gerüstphase. Die Quelldateien enthalten ausschließlich
Dokumentationskommentare, die die geplante Implementierung beschreiben; es ist noch
keine Funktionalität vorhanden.

- Architektur: [`docs/Architektur.md`](docs/Architektur.md)
- Offene Fragen zur Spezifikation: [`Fragen.txt`](Fragen.txt)

## Voraussetzungen

Zum Bauen:

- Linux (x86-64)
- ein beliebiger C++-Compiler mit C++20-Unterstützung, z. B. GCC/G++ oder Clang
  (das Projekt hängt von keinem bestimmten Compiler ab; bisher getestet mit GCC 13)
- CMake ≥ 3.20
- LLVM-Entwicklungsbibliotheken (statisch, Versionsbereich siehe NFR-01 in `Spezifikationen.md`)

Zum Ausführen des Kompilers:

- nur der Linker `ld` (Paket `binutils`); weder `clang` noch ein anderer C/C++-Compiler wird benötigt

## Bauen

```
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
ctest --test-dir build/debug
```

Einen bestimmten Compiler wählt man wie bei CMake üblich, z. B.
`-DCMAKE_CXX_COMPILER=g++` oder `-DCMAKE_CXX_COMPILER=clang++`.

Release-Build: `-DCMAKE_BUILD_TYPE=Release` und ein eigenes Build-Verzeichnis (z. B. `build/release`).
