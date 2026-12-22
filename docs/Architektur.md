# Architektur des Deutsch-Kompilers

Dieses Dokument beschreibt den geplanten Aufbau des Kompilers. Die
Detailplanung jeder Komponente steht als Kommentar in der jeweiligen
Quelldatei. Offene Punkte der Spezifikation sind in `Fragen.txt` gesammelt
und werden dort mit IDs (`F-xxx`) referenziert.

**Stand:** Planungsphase – es ist noch keine Funktionalität implementiert.

## 1. Pipeline

```
 Kommandozeile ─► Vorprüfung ─► Lexer ─► Parser ─► Modulgraph ─► Semantik ─► LLVM-IR ─► LLVM-Backend/ld ─► Binärdatei
  (treiber)      (vorpruefung)  (lexer)  (parser)   (module)     (semantik)  (codegen)  (codegen/Werkzeugkette)
                                   ▲         │                                              ▲
                                   └─────────┘                                              │
                         Sub-Lexing von Blöcken "..." / '...'              Laufzeitbibliothek (runtime/)
```

1. **Treiber** (`treiber/`): wertet die Kommandozeile aus (`deutsch <Hauptprogramm> <Bibliotheken…>`,
   `-h/--Hilfe`, `-v/--Version`) und ruft die Phasen nacheinander auf. Nach jeder Phase wird
   abgebrochen, wenn Fehler vorliegen.
2. **Vorprüfung** (`vorpruefung/`): REQ-FILE-01/02/04/05 – Endung, Binärerkennung über Magic Bytes,
   UTF-8-Prüfung.
3. **Lexer** (`lexer/`): zerlegt UTF-8-Text in Wort-, Zahl-, Zitat- und Satzzeichen-Token
   (REQ-LEX-01…06). Großschreibung, Pronomen und Schlüsselwörter werden über den **Wortschatz**
   klassifiziert. Inhalte von `"…"` und `'…'` werden als *rohe Zitat-Token* geliefert.
4. **Parser** (`parser/`): rekursiver Abstieg mit Dispatch über das Verb und begrenztem Backtracking
   (die EBNF ist nicht LL(1), F-035). Mehrwortphrasen werden über den **Phrasenabgleich** erkannt.
   Ob ein Zitat-Token ein String oder ein Anweisungsblock ist, entscheidet der Parser aus dem Kontext;
   Blockinhalte werden mit einem Sub-Lexer im passenden Zitatmodus erneut gelext und geparst
   (Spezifikation 3.3).
5. **Module** (`module/`): ordnet `Das Modul X wird eingebunden.` den Kommandozeilendateien zu,
   baut den Abhängigkeitsgraphen und sortiert topologisch (REQ-FILE-03).
6. **Semantik** (`semantik/`): Pässe in fester Reihenfolge
   Pronomenauflösung → Namensauflösung (zweiphasig) → Typprüfung/-inferenz → Konstantenfaltung →
   Dialog-Analyse (REQ-SEM-01) → Referenzanalyse (REQ-SYN-03).
   Ergebnis ist das *semantische Modell* (attributierter AST + Symboltabellen).
7. **Codegenerierung** (`codegen/`): baut das LLVM-IR über die LLVM-C++-API im Speicher auf,
   optimiert es und erzeugt daraus mit den statisch eingebundenen LLVM-Bibliotheken eine
   Objektdatei. Anschließend wird der System-Linker `ld` – das einzige externe Werkzeug unter
   Linux (NFR-01) – aufgerufen; die **Laufzeitbibliothek** (`runtime/`) wird statisch dazugelinkt.
   Es wird weder `clang` noch ein anderer C/C++-Compiler aufgerufen.

Querschnittlich: **Quelle** (`quelle/` – Dateiinhalt, Positionen, UTF-8) und **Diagnose**
(`diagnose/` – Fehler/Warnungen mit Datei, Zeile, Spalte; zentraler Meldungskatalog).

## 2. Wichtige Architekturentscheidungen

| Entscheidung | Begründung | Abhängig von |
|---|---|---|
| Jede Komponente ist eine eigene statische Bibliothek mit festgelegten Abhängigkeiten | Komponenten unabhängig implementier- und testbar; Schichtverletzungen fallen beim Linken auf | – |
| Lexer liefert neutrale Wort-Token, der Parser entscheidet Schlüsselwort vs. Bezeichner | Großgeschriebene Schlüsselwörter und Satzanfänge widersprechen REQ-LEX-01 | F-014, F-015 |
| Pronomen werden als Token geliefert, nicht verworfen | EBNF benötigt sie an mehreren Stellen, sonst „wie Whitespace“ überspringbar | F-016 |
| Zitate als rohe Token + Sub-Parser | `"…"` ist je nach Kontext String oder Block | F-021, F-022 |
| Handgeschriebener Parser statt Generator | Natürlichsprachliche Phrasen, kontextabhängige Tokenbedeutung, gute deutsche Fehlermeldungen | F-035 |
| Kein eigenes Zwischenformat zwischen AST und LLVM-IR | Sprache ist klein; attributierter AST genügt – vermeidet Überentwicklung | – |
| LLVM-C++-API, LLVM-Bibliotheken statisch eingebunden; nur `ld` als externes Werkzeug | Eigenständiger Kompiler ohne Zwischenschritt über eine andere Sprache; Benutzer müssen nichts nachinstallieren | NFR-01, FF-044 |
| Kein bestimmter C++-Compiler vorausgesetzt | Kompiler und Laufzeit verwenden nur Standard-C++20 (keine Compiler-Erweiterungen, keine compilerspezifischen Builtins ohne Ersatz); die erzeugten Programme hängen nicht vom C++-Compiler ab, mit dem der Kompiler gebaut wurde | NFR-01 |
| Laufzeitbibliothek mit C-ABI (`deu_…`), Referenzzählung, ohne libc | Einfache Aufrufe aus generiertem IR; deterministische Freigabe; unabhängig von glibc/musl und vom C++-Compiler | F-059, NFR-01 |
| Header (`.hpp`) mit Include-Guards statt C++20-Modulen | Deklarationen (`.hpp`) und Definitionen (`.cpp`) sind schon am Dateinamen unterscheidbar; funktioniert mit jedem C++20-Compiler und jedem CMake-Generator | – |
| Eigenes Mini-Testframework | Keine externen Abhängigkeiten | – |
| Alle Meldungstexte zentral im Meldungskatalog | Spezifizierte Texte an einer Stelle, eindeutige Codes | F-010, F-072, F-073 |

## 3. Verzeichnisstruktur

```
CMakeLists.txt                 Wurzelkonfiguration (Optionen, C++20, Unterverzeichnisse)
cmake/Compilerwarnungen.cmake  Warnungssatz und Sanitizer als INTERFACE-Ziele
include/deutsch/<komponente>/  öffentliche Header (*.hpp): nur Deklarationen
src/<komponente>/              Implementierung (*.cpp, Definitionen) und interne Header (*.hpp)
src/CMakeLists.txt             Komponentenbibliotheken und ihre Abhängigkeiten
apps/deutsch/                  Einstiegspunkt des Programms `deutsch`
runtime/                       Laufzeitbibliothek für erzeugte Programme
tests/support/                 Mini-Testframework
tests/unit/<komponente>/       Unit-Tests
tests/integration/             End-to-End-Tests (Beispiele der Spezifikation)
docs/                          Architekturdokumentation
Fragen.txt                     offene Fragen zur Spezifikation
Spezifikationen.md             Sprachspezifikation (wird nicht verändert)
```

## 4. Build

Benötigt werden:

- ein beliebiger C++-Compiler mit C++20-Unterstützung (z. B. GCC oder Clang; es gibt keine
  Abhängigkeit von einem bestimmten Compiler, NFR-01),
- CMake ≥ 3.20,
- die LLVM-Entwicklungsbibliotheken als statische Bibliotheken (Versionsbereich siehe NFR-01).
  Unter Linux verwenden GCC und Clang dieselbe C++-ABI, daher können die LLVM-Bibliotheken mit
  einem anderen Compiler gebaut worden sein als der Kompiler selbst.

Die Laufzeitbibliothek wird mit demselben Compiler gebaut wie der Kompiler. Sie verwendet weder
libc noch libstdc++ (NFR-01) und wird deshalb ohne Standardbibliothek übersetzt; die dafür nötigen
Schalter setzt CMake je nach erkanntem Compiler.

Zum Ausführen des fertigen Kompilers wird nur der Linker `ld` benötigt, kein C++-Compiler.

### Header-Dateien

Jede Header-Datei enthält nur Deklarationen und ist durch einen Include-Guard geschützt, dessen
Name der Dateiname in Großbuchstaben mit der Endung `_HPP` ist:

```
#ifndef UTF8_HPP
#define UTF8_HPP
…
#endif // UTF8_HPP
```

Die Definitionen stehen in der gleichnamigen `.cpp`-Datei, die ihren Header als Erstes einbindet.
Öffentliche Header werden mit dem Pfad ab `include/` eingebunden
(`#include "deutsch/quelle/Utf8.hpp"`), interne Header nur innerhalb ihrer Komponente mit dem
Dateinamen (`#include "Typpruefung.hpp"`).

```
cmake -S . -B build/debug   -DCMAKE_BUILD_TYPE=Debug
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/debug
ctest --test-dir build/debug
```

Optionen: `DEUTSCH_TESTS_BAUEN` (ON), `DEUTSCH_LAUFZEIT_BAUEN` (ON),
`DEUTSCH_TREIBER_BAUEN` (OFF, bis `main` implementiert ist),
`DEUTSCH_WARNUNGEN_ALS_FEHLER` (OFF), `DEUTSCH_SANITIZER` (OFF).

## 5. Empfohlene Implementierungsreihenfolge

1. `quelle`, `diagnose`, Testframework
2. `vorpruefung`, `lexer` (mit Unit-Tests)
3. `ast`, `parser` – zuerst die Beispiele, die eindeutig zur EBNF passen (1, 2, 5, 7, 8, 15–19, 21, 22, 26, 31)
4. `module`, `semantik`
5. `runtime`, `codegen`, `treiber`, Programm `deutsch`, Integrationstests

Vor Schritt 3 sollten mindestens F-014, F-016, F-021, F-029, F-035 und F-036 beantwortet sein,
da sie den Lexer-/Parser-Entwurf grundlegend beeinflussen.
