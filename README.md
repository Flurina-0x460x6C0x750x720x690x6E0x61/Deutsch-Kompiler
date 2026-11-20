# Deutsch-Kompiler

Kompiler für eine Programmiersprache mit deutscher, natürlichsprachlicher Syntax
(Dateiendung `.deu`). Die Sprache ist in `Spezifikationen.md` beschrieben.

**Stand:** Planungs- und Gerüstphase. Die Quelldateien enthalten ausschließlich
Dokumentationskommentare, die die geplante Implementierung beschreiben; es ist noch
keine Funktionalität vorhanden.

- Architektur: [`docs/Architektur.md`](docs/Architektur.md)
- Offene Fragen zur Spezifikation: [`Fragen.txt`](Fragen.txt)

## Voraussetzungen

- Linux, GCC/G++ mit C++20-Unterstützung (getestet mit GCC 13)
- CMake ≥ 3.20
- Später für die Codeerzeugung: `clang` (siehe F-071 in `Fragen.txt`)

## Bauen

```
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
ctest --test-dir build/debug
```

Release-Build: `-DCMAKE_BUILD_TYPE=Release` und ein eigenes Build-Verzeichnis (z. B. `build/release`).
