# Architektur des Deutsch-Kompilers

Dieses Dokument beschreibt den geplanten Aufbau des Kompilers. Die
Detailplanung jeder Komponente steht als Kommentar in der jeweiligen
Quelldatei. Verbindlich sind `Spezifikationen.md` und `Synonyme.md`. Die Fragen
in `Fragen.txt` sind geklärt; ihre IDs (`F-xxx`) stehen in den Quelldateien
unter „Geklärte Fragen“.

**Stand:** Planungsphase – es ist noch keine Funktionalität implementiert.

## 1. Pipeline

```
 Kommandozeile ─► Vorprüfung ─► Lexer ─► Parser ─► Modulgraph ─► Semantik ─► Zwischencode ─► Maschinencode ─► Linker ─► Binärdatei
  (treiber)      (vorpruefung)  (lexer)  (parser)   (module)     (semantik)   (codegen)      (codegen/Werkzeugkette: x86-64, ELF)
                                   ▲         │                                                                   ▲
                                   └─────────┘                                                                   │
                         Sub-Lexing von Blöcken "..." / '...'                                   Laufzeitbibliothek (runtime/)
```

1. **Treiber** (`treiber/`): wertet die Kommandozeile aus (`deutsch <Hauptprogramm> <Bibliotheken…>`,
   `-z/--Ziel`, `-n/--Name`, `-h/--Hilfe`, `-v/--Version`) und ruft die Phasen nacheinander auf. Alle
   Dateien werden geprüft und geparst und ihre Meldungen gesammelt; erst danach werden sie ausgegeben.
   Liegen Fehler vor, entsteht kein Programm (REQ-FILE-04, NFR-03).
2. **Vorprüfung** (`vorpruefung/`): REQ-FILE-01 bis REQ-FILE-08 – Binärerkennung über Magic Bytes, danach
   UTF-8-Prüfung, BOM, Endung, fehlende, unlesbare und leere Dateien.
3. **Lexer** (`lexer/`): zerlegt UTF-8-Text in Wort-, Zahl-, Zitat- und Satzzeichen-Token
   (REQ-LEX-01 bis REQ-LEX-09). Großschreibung, Pronomen und Schlüsselwörter werden über den **Wortschatz**
   klassifiziert. Inhalte aller sechs Anführungszeichenarten werden als *rohe Zitat-Token* geliefert.
4. **Parser** (`parser/`): rekursiver Abstieg mit Dispatch über das Verb und begrenztem Backtracking
   (die EBNF ist nicht LL(1), Spezifikation 3.2). Mehrwortphrasen werden über den **Phrasenabgleich** erkannt.
   Ob ein Zitat-Token ein String oder ein Anweisungsblock ist, entscheidet der Parser aus dem Kontext;
   Blockinhalte werden mit einem Sub-Lexer im passenden Zitatmodus erneut gelext und geparst
   (Spezifikation 3.3).
5. **Module** (`module/`): ordnet `Das Modul X wird eingebunden.` den Kommandozeilendateien zu,
   baut den Abhängigkeitsgraphen und sortiert topologisch (REQ-FILE-03). Zyklische Einbindungen sind
   erlaubt; ihre Dateien folgen der Reihenfolge der Kommandozeile (REQ-MOD-10).
6. **Semantik** (`semantik/`): Pässe in fester Reihenfolge
   Pronomenauflösung (mit Plural-Subjekten) → Namensauflösung → Typprüfung/-inferenz → Konstantenfaltung →
   Dialog-Analyse (REQ-SEM-01) → Referenzanalyse (REQ-SYN-03).
   Ergebnis ist das *semantische Modell* (attributierter AST + Symboltabellen).
7. **Codegenerierung** (`codegen/`): baut aus dem semantischen Modell den eigenen **Zwischencode**
   im Speicher auf (`ZwischencodeGenerator`, `Zwischencode`). Die **Werkzeugkette** erzeugt daraus
   mit dem eigenen Codegenerator Maschinencode für x86-64 (`X86Codegenerator`) und verbindet ihn
   mit dem eigenen Linker (`ElfLinker`) und der **Laufzeitbibliothek** (`runtime/`) zu einer
   statisch gelinkten ELF-Datei. Der fertige Kompiler ruft kein externes Werkzeug auf und bindet
   keine fremde Bibliothek ein – weder LLVM noch `ld` noch einen C/C++-Compiler (NFR-01).

Querschnittlich: **Quelle** (`quelle/` – Dateiinhalt, Positionen, UTF-8) und **Diagnose**
(`diagnose/` – Fehler/Warnungen mit Datei, Zeile, Spalte; zentraler Meldungskatalog).

## 2. Wichtige Architekturentscheidungen

| Entscheidung | Begründung | Grundlage |
|---|---|---|
| Jede Komponente ist eine eigene statische Bibliothek mit festgelegten Abhängigkeiten | Komponenten unabhängig implementier- und testbar; Schichtverletzungen fallen beim Linken auf | – |
| Lexer liefert neutrale Wort-Token, der Parser entscheidet Schlüsselwort vs. Bezeichner | Großgeschriebene Schlüsselwörter und Satzanfänge widersprechen REQ-LEX-01 | REQ-LEX-01, REQ-LEX-01a |
| Pronomen werden als Token geliefert, nicht verworfen | EBNF benötigt sie an mehreren Stellen, sonst „wie Whitespace“ überspringbar | REQ-LEX-02 |
| Zitate als rohe Token + Sub-Parser | Ein Anführungszeichenpaar ist je nach Kontext String oder Block; bis zu sechs Ebenen | REQ-LEX-03, Abschnitt 3.3 |
| Handgeschriebener Parser statt Generator | Natürlichsprachliche Phrasen, kontextabhängige Tokenbedeutung, gute deutsche Fehlermeldungen | Abschnitt 3.2 |
| Ein einfacher eigener Zwischencode (Drei-Adress-Code) zwischen AST und Maschinencode | Trennt die Sprachsemantik von der Befehlskodierung für x86-64; als Text prüfbar | NFR-01 |
| Eigener Codegenerator für x86-64 und eigener Linker für ELF statt LLVM und `ld` | Der fertige Kompiler darf nur Werkzeuge und Bibliotheken unter der MIT-Lizenz verwenden; LLVM/LLD (Apache-2.0) und GNU `ld` (GPL) scheiden aus, die Funktion wird selbst umgesetzt. Benutzer müssen nichts nachinstallieren | NFR-01 |
| Codegenerator und Linker decken nur ab, was der Kompiler braucht | Erste Fassung ohne Optimierung und mit einfacher Registerzuteilung; der Linker verarbeitet nur eigene Objektmodule und die eigene Laufzeitbibliothek | NFR-01 |
| Externe Werkzeuge nur zum Bauen | C++-Compiler, `ld` und CMake dürfen beim Bauen des Kompilers unabhängig von ihrer Lizenz verwendet werden; mitgeliefert werden sie nicht | NFR-01 |
| Kein bestimmter C++-Compiler vorausgesetzt | Kompiler und Laufzeit verwenden nur Standard-C++20 (keine Compiler-Erweiterungen, keine compilerspezifischen Builtins ohne Ersatz); die erzeugten Programme hängen nicht vom C++-Compiler ab, mit dem der Kompiler gebaut wurde | NFR-01 |
| Laufzeitbibliothek mit C-ABI (`deu_…`), Garbage Collector, ohne libc | Einfache Aufrufe aus generiertem Code; automatische Speicherverwaltung, auch bei Referenzen; unabhängig von glibc/musl und vom C++-Compiler | REQ-SYN-03, NFR-01 |
| Header (`.hpp`) mit Include-Guards statt C++20-Modulen | Deklarationen (`.hpp`) und Definitionen (`.cpp`) sind schon am Dateinamen unterscheidbar; funktioniert mit jedem C++20-Compiler und jedem CMake-Generator | – |
| Eigenes Mini-Testframework | Keine externen Abhängigkeiten | – |
| Alle Meldungstexte zentral in `Fehlermeldungen.hpp`, Fehler- und Exit-Codes in `Fehlercodes.hpp` | Spezifizierte Texte an einer Stelle; der Meldungskatalog ordnet Text, Schwere und Fehlercode zu | NFR-03, NFR-04 |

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
Spezifikationen.md             Sprachspezifikation (verbindlich)
Synonyme.md                    zulässige Alternativen je Phrase, reservierte Wörter (verbindlich)
Fragen.txt                     geklärte Fragen zur Spezifikation
Sonderfälle.txt                Entscheidungen zu den Sonderfällen der Sprache
Blacklist.txt                  bei automatischen Parameternamen übersprungene Namen (REQ-SYN-07)
Mastertabelle_*.txt            Master-Tabellen des Zufallsgenerators (REQ-SEM-03)
```

## 4. Build

Benötigt werden:

- ein beliebiger C++-Compiler mit C++20-Unterstützung (z. B. GCC oder Clang; es gibt keine
  Abhängigkeit von einem bestimmten Compiler, NFR-01),
- CMake ≥ 3.20.

Weitere Bibliotheken werden nicht benötigt. Die Werkzeuge zum Bauen (C++-Compiler, Linker `ld`,
CMake) dürfen beliebig lizenziert sein, da sie nicht Teil des fertigen Kompilers sind (NFR-01).
Für veröffentlichte Binärdateien wird der Kompiler vollständig statisch gelinkt, mit musl (MIT)
als C-Standardbibliothek (NFR-01).

Die Laufzeitbibliothek wird mit demselben Compiler gebaut wie der Kompiler. Sie verwendet weder
libc noch libstdc++ (NFR-01) und wird deshalb ohne Standardbibliothek übersetzt; die dafür nötigen
Schalter setzt CMake je nach erkanntem Compiler.

Zum Ausführen des fertigen Kompilers wird nichts weiter benötigt – weder ein Linker noch ein
C++-Compiler.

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
3. `ast`, `parser` – zuerst die einfachen Beispiele (1, 2, 5, 7, 8, 15–19, 21, 22, 26, 31)
4. `module`, `semantik`
5. `runtime`, `codegen`, `treiber`, Programm `deutsch`, Integrationstests
