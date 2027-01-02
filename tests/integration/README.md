# Integrationstests (End-to-End) – geplanter Aufbau

Dieses Verzeichnis wird die dateibasierten End-to-End-Tests des
Deutsch-Kompilers enthalten. Ein Test übersetzt ein vollständiges
`.deu`-Programm mit dem echten Kompiler `deutsch`, führt die erzeugte
Binärdatei aus und vergleicht Ausgabe, Diagnosen und Exit-Codes mit
erwarteten Werten. Noch ist kein Test angelegt, weil weder Kompiler noch
Laufzeit implementiert sind.

## Verzeichnisstruktur

```text
tests/integration/
├── README.md                 (diese Datei)
└── beispiele/
    ├── B01_Name_ausgeben.deu       Quelltext (Hauptprogramm)
    ├── B01_Name_ausgeben.ausgabe   erwartete Standardausgabe des Programms
    ├── B01_Name_ausgeben.fehler    erwartete Kompilerdiagnosen (optional)
    ├── B01_Name_ausgeben.eingabe   Standardeingabe für das Programm (optional)
    ├── B24_Modul/                  Mehrdateien-Test: Verzeichnis statt Datei
    │   ├── Hauptprogramm.deu
    │   ├── Multiplikation.deu
    │   └── erwartet.ausgabe
    └── ...
```

Namenskonvention: `B<Nr>_<Kurzbeschreibung>` für Beispiele aus Abschnitt 6
der Spezifikation, `E<Nr>_<...>` für zusätzliche Fehlerfälle (z. B.
Dateiprüfung, Syntaxfehler, Laufzeitfehler).

## Dateiarten

| Datei       | Bedeutung |
|-------------|-----------|
| `.deu`      | Eingabe für den Kompiler |
| `.ausgabe`  | Erwartete stdout-Ausgabe der erzeugten Binärdatei, byte-genau (UTF-8, `\n`) |
| `.fehler`   | Erwartete Kompilermeldungen. Vergleich über Schwere, Datei, Zeile, Spalte und den Namen der Meldung in `Fehlermeldungen.hpp` – nicht über den vollen Text –, damit Formulierungsänderungen nicht alle Tests brechen. Existiert die Datei, darf keine Binärdatei entstehen, sofern sie Fehler enthält. |
| `.eingabe`  | Wird der Binärdatei als stdin übergeben (Beispiele 17–19) |
| `.exitcode` | Optional: erwarteter Exit-Code der Binärdatei (Standard 0; Laufzeitfehler 8, Dateifehler 3, Überlauf 7; REQ-SEM-06) |

## Ablauf eines Testfalls

1. `deutsch <Hauptprogramm> [<Bibliotheken>...]` in einem temporären
   Arbeitsverzeichnis aufrufen.
2. Kompilermeldungen (Fehler und Warnungen auf stderr, Hinweise auf
   stdout; NFR-03) und Exit-Code mit `.fehler` vergleichen.
3. Bei erfolgreicher Übersetzung die Binärdatei ggf. mit `.eingabe` als
   stdin ausführen. Einen festen Zufalls-Seed gibt es nicht
   (REQ-SEM-03).
4. stdout mit `.ausgabe` vergleichen, Exit-Code prüfen.
5. Für Dateioperationen (Beispiel 26) zusätzlich den Inhalt der
   erzeugten Datei im Ordner des erzeugten Programms prüfen (REQ-SYN-06) (`<Name>.datei.<Dateiname>`).

Umsetzung geplant als kleines CMake-Skript (`cmake -P`) oder Python-freier
Test-Treiber in C++, registriert über CTest (ein CTest-Eintrag je Testfall,
damit Fehlschläge einzeln sichtbar sind). Außer dem gebauten Kompiler
wird nichts benötigt – insbesondere kein Linker `ld` und kein
C++-Compiler, da der Kompiler Maschinencode und Binärdatei selbst erzeugt
(NFR-01).

Zufallsbeispiele (31–33) können nicht auf exakte Werte prüfen, da der
erste Index von der Systemzeit abhängt und es keinen festen Seed gibt
(REQ-SEM-03). Geprüft wird, dass die Ausgabe im effektiven Bereich liegt.
Beispiel 33 gibt nichts aus; für den Test wird eine Ausgabe des gewählten
Werts ergänzt, der ein Element der Liste sein muss.

## Erwartete Ergebnisse der Beispiele 1–46

Alle Beispiele sind gültige Programme. Steht im Beispiel ein Schrägstrich für
Alternativen (REQ-LEX-08), verwendet der Test je eine davon. „Keine“ heißt:
keine Ausgabe auf stdout.

| Beispiel | Inhalt | Erwartung | Grundlage |
|---|---|---|---|
| 1 | Name ausgeben | `Flurina` | REQ-SYN-18 |
| 2 | Zuweisung aus Variable | `55`, mit Warnung zu `heißt` | REQ-SYN-01 |
| 3, 4 | GROSS/klein | `PAUL` bzw. `paul` | REQ-SYN-04 |
| 5 | Wert ausgeben | `20` | REQ-SYN-10 |
| 6 | Wenn … gibt er … aus | keine (20 ist nicht größer als 25) | REQ-LEX-02 |
| 7 | nachgestellte Bedingung | `-8` | REQ-SEM-04 |
| 8 | Zählschleife (do-while) | `-8` bis `6`, je eine Zeile | REQ-SEM-02 |
| 9 | Schleifenblock, befördert/verliert | `-8` bis `6`, je eine Zeile; Warnung zu `2 km` in `Emma` | REQ-SEM-02, REQ-SYN-16 |
| 10 | Endlosschleife | nur Übersetzung mit Warnung, keine Ausführung | REQ-SEM-02, REQ-SEM-07 |
| 11, 12 | Dialog ohne Rechnung | Texte unverändert | REQ-SEM-01 |
| 13 | `rechnet es aus` | Frage, dann Antwort mit `5` | REQ-SEM-01 |
| 14 | Rechnung im Platzhalter | Frage, dann Antwort mit `1,25` | REQ-SEM-01, REQ-SYN-18 |
| 15, 16 | Produkt | `500` | REQ-SYN-14 |
| 17, 18 | Eingabe | keine, außer Hinweisen bei leerer oder ungültiger Eingabe | REQ-SYN-18 |
| 19 | Eingabe mit Aufforderung | Aufforderung mit Zeilenumbruch | REQ-SYN-18 |
| 20 | Einstiegspunkt | keine | REQ-MOD-06 |
| 21–23 | Funktionen | keine (Ergebnis wird verworfen) | REQ-SYN-07 |
| 24, 25 | Module, in beiden Reihenfolgen übergeben | keine | REQ-MOD-05, REQ-MOD-08 |
| 26 | Dateien | keine; Dateiinhalt: Milch-Zeile, Fleisch-Zeile | REQ-SYN-06 |
| 27 | Listen | keine; Warnungen zu gemischter Liste und `8` | REQ-SYN-01, REQ-SYN-13 |
| 28, 29, 40 | Arrays | keine | REQ-SYN-12 |
| 30 | Strukturen | keine | REQ-SYN-11 |
| 31, 32 | Zufallszahl | Ganzzahl von 6 bis 99 bzw. Gleitkommazahl zwischen 5,0 und 100,0 | REQ-SEM-03 |
| 33 | Zufallsauswahl | keine (siehe oben) | REQ-SEM-03 |
| 34 | String → Zahl | keine; Warnung zur UTF-8-Byte-Summe | REQ-SYN-02 |
| 35, 36 | größer, `sonst`, `die zwei` | je `55` | REQ-SEM-05, REQ-LEX-09 |
| 37, 38, 39 | gleich, ungleich, oder | `gleich`, `ungleich`, `stimmt` | REQ-SYN-15 |
| 41 | Quotient in `int`-Variable | Frage, dann Antwort mit `1`; Warnung zur Rundung | REQ-SYN-02, REQ-SYN-14 |
| 42 | durch Ergebnis teilen | keine | REQ-SYN-14 |
| 43 | `continue` | 55, 90, 54, 90, 53, 90, 52, 51, 90 (je eine Zeile) | REQ-SEM-02 |
| 44 | `break` | 55, 90, 54, 90, 53, 90, 52 (je eine Zeile) | REQ-SEM-02 |
| 45 | do-while mit `größer als` | `0` | REQ-SEM-02 |
| 46 | leerer Funktionskörper | keine, ohne Warnung | REQ-LEX-06a |

## Zusätzliche Fehlerfall-Tests (Auswahl)

- Dateiprüfung: falsche Endung, Latin-1-Datei, Binärdatei (REQ-FILE-01–05).
- Zyklische Einbindung ohne Meldung, Aufruf über einen Zyklus als Fehler
  (REQ-MOD-10), nicht übergebene Bibliothek (REQ-MOD-02).
- Hauptprogramm ohne `Das Programm endet hier.` (REQ-SEM-07).
- Antwort wie in Beispiel 13, aber ohne Namen vor `antwortet:` →
  Syntaxfehler (EBNF `io_statement`).
- Zufallsgrenzen mit leerem Intervall (REQ-SEM-03).
- Implizite String→Zahl-Konvertierung erzeugt die Warnung aus REQ-SYN-02.
- Laufzeitfehler: Division durch null, leere Liste, fehlende Datei (REQ-SEM-06).
