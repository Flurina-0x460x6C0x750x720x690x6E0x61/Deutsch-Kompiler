# Deutsch-Kompiler

Kompiler für eine Programmiersprache mit deutscher, natürlichsprachlicher Syntax
(Dateiendung `.deu`). Die Sprache ist in `Spezifikationen.md` beschrieben.

Der Kompiler übersetzt `.deu`-Programme direkt in eigenständige Programme für Linux (x86-64).

```
Anna ist 20.
Paula multipliziert Anna und 25.
Paula sagt ihren Wert.
Das Programm endet hier.
```

```
deutsch Beispiel.deu      # erzeugt das Programm "Beispiel"
./Beispiel                # gibt 500 aus
```

Alle Optionen zeigt `deutsch --Hilfe`. Weitere Beispiele stehen in Abschnitt 6 der
Spezifikation und in [`tests/integration/beispiele`](tests/integration/beispiele).

- Sprache: [`Spezifikationen.md`](Spezifikationen.md), [`Synonyme.md`](Synonyme.md)
- Annahmen zu offenen Stellen der Spezifikation: [`Annahmen.md`](Annahmen.md)
- Fehler, Warnungen und Hinweise: [`Fehlermeldungen.md`](Fehlermeldungen.md)
- Aufbau des Kompilers: [`docs/Architektur.md`](docs/Architektur.md)

## Installieren

```
./install.sh
```

Das Skript baut den Kompiler, installiert ihn nach `~/.local` (als root nach `/usr/local`) und
ergänzt bei Bedarf `PATH`. Mit `--Praefix <Ordner>` lässt sich der Ordner ändern, mit
`--ohne-Pfad` bleibt `PATH` unverändert.

Ein vollständig statisches Paket (musl), das sich ohne Compiler installieren lässt, entsteht mit Docker:

```
docker build -f docker/Dockerfile --output veroeffentlichung .
```

## Voraussetzungen

Zum Bauen:

- Linux (x86-64)
- ein beliebiger C++-Compiler mit C++20-Unterstützung, z. B. GCC/G++ oder Clang
  (das Projekt hängt von keinem bestimmten Compiler ab; bisher getestet mit GCC 13)
- CMake ≥ 3.20

Werkzeuge zum Bauen (C++-Compiler, Linker `ld`, CMake) dürfen beliebig lizenziert sein; sie
werden nicht mit dem Kompiler mitgeliefert (NFR-01 in `Spezifikationen.md`).

Zum Ausführen des Kompilers:

- nichts weiter: Der Kompiler erzeugt Maschinencode und Binärdatei selbst (eigener Codegenerator
  für x86-64, eigener Linker für ELF). Weder `ld` noch LLVM noch ein C/C++-Compiler wird benötigt.

## Lizenz

Der Kompiler wird unter der MIT-Lizenz veröffentlicht. Der fertige Kompiler verwendet nur
Werkzeuge und Bibliotheken, die selbst unter der MIT-Lizenz stehen; alles andere wird im Projekt
selbst umgesetzt (NFR-01).

## Bauen

```
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
ctest --test-dir build/debug
```

Einen bestimmten Compiler wählt man wie bei CMake üblich, z. B.
`-DCMAKE_CXX_COMPILER=g++` oder `-DCMAKE_CXX_COMPILER=clang++`.

Release-Build: `-DCMAKE_BUILD_TYPE=Release` und ein eigenes Build-Verzeichnis (z. B. `build/release`).

Speicherfehler und undefiniertes Verhalten prüft ein Build mit `-DDEUTSCH_SANITIZER=ON`.
