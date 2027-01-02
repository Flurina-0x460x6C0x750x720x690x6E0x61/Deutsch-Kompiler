# Integrationstests (End-to-End)

Ein Test übersetzt ein vollständiges `.deu`-Programm mit dem echten Kompiler
`deutsch`, führt die erzeugte Binärdatei aus und vergleicht Ausgaben,
Diagnosen und Exit-Codes mit erwarteten Werten.

```text
tests/integration/
├── README.md               diese Datei
├── CMakeLists.txt          registriert jeden Testfall bei CTest
├── Testlauf.cpp            führt einen Testfall aus
├── PruefeMeldungen.cmake   prüft Meldungskatalog und Fehlermeldungen.md auf Vollständigkeit
└── beispiele/
    ├── B01_Name_ausgeben.deu       Quelltext (Hauptprogramm)
    ├── B01_Name_ausgeben.ausgabe   erwartete Standardausgabe des Programms
    ├── B24_Modul/                  Mehrdateien-Test: Ordner statt Datei
    │   ├── Hauptprogramm.deu
    │   ├── Multiplikation.deu
    │   └── erwartet.aufruf
    └── …
```

Namen: `B<Nr>_…` für die Beispiele aus Abschnitt 6 der Spezifikation (mit
Buchstaben hinter der Nummer für Abwandlungen), `E<Nr>_…` für Fehlerfälle und
Grenzfälle, `U1_…`/`U2_…` für Fälle, die unabhängig nur aus der Spezifikation
entstanden sind, `R_…` für Regressionstests zu behobenen Fehlern. Neue Dateien in `beispiele/` werden automatisch registriert.

Aufruf: `ctest --test-dir <Build-Ordner> -L integration`; ein einzelner Test mit
`-R integration.B01`.

## Begleitdateien

Sie heißen `<Name>.<Endung>`, bei einem Ordner `erwartet.<Endung>`. Alle sind
optional.

| Endung | Bedeutung | Ohne die Datei |
|---|---|---|
| `ausgabe` | stdout des Programms, byte-genau | leer |
| `muster` | regulärer Ausdruck für die ganze stdout, statt `ausgabe` (Zufallszahlen) | |
| `fehlerausgabe` | stderr des Programms, byte-genau | leer |
| `eingabe` | stdin des Programms; es liest sie aus der Datei `eingabe.txt` | `/dev/null` |
| `exitcode` | Exit-Code des Programms | `0` |
| `datei.<Name>` | Inhalt einer Datei, die das Programm in seinem Ordner anlegt | |
| `fehler` | Meldungen des Kompilers, je Zeile eine | keine Meldung |
| `kompilercode` | Exit-Code des Kompilers; ungleich 0 heißt, dass kein Programm entstehen darf | `0` |
| `nurbau` | Das Programm wird übersetzt, aber nicht ausgeführt | |
| `aufruf` | nur bei Ordnern: übergebene Dateien | `Hauptprogramm.deu` |

Eine Zeile in `fehler` lautet `<Datei>:<Zeile>:<Spalte>: <MELDUNGSNAME>`, bei
Meldungen ohne Stelle `<Datei>: <MELDUNGSNAME>` oder nur `<MELDUNGSNAME>`. Der
Name ist der des Makros in `Fehlermeldungen.hpp`; der Wortlaut wird nicht
verglichen, damit geänderte Texte nicht alle Tests brechen. `*` steht für
beliebigen Text, z. B. bei einer Spalte, die die Spezifikation nicht festlegt.
Die Reihenfolge der Meldungen wird nicht geprüft.

## Ablauf

1. Die Quelldateien werden in einen leeren Arbeitsordner im Build-Verzeichnis
   kopiert und dort übersetzt.
2. Alle Meldungen und der Exit-Code des Kompilers werden verglichen.
3. Das Programm wird aus einem anderen Arbeitsverzeichnis gestartet, damit
   auffällt, wenn Dateien nicht im Ordner des Programms landen (REQ-SYN-06).
4. stdout, stderr, Exit-Code und angelegte Dateien werden verglichen.

Nach einem Fehlschlag bleibt der Arbeitsordner zur Untersuchung stehen. Jeder
Lauf endet spätestens nach 60 Sekunden.

Zufallszahlen lassen sich nicht auf feste Werte prüfen, da der erste Index von
der Systemzeit abhängt (REQ-SEM-03); geprüft wird ihr Bereich.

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
| 33 | Zufallsauswahl | keine; im Test um eine Ausgabe ergänzt, die ein Element der Liste sein muss | REQ-SEM-03 |
| 34 | String → Zahl | keine; Warnung zur UTF-8-Byte-Summe | REQ-SYN-02 |
| 35, 36 | größer, `sonst`, `die zwei` | je `55` | REQ-SEM-05, REQ-LEX-09 |
| 37, 38, 39 | gleich, ungleich, oder | `gleich`, `ungleich`, `stimmt` | REQ-SYN-15 |
| 41 | Quotient in `int`-Variable | Frage, dann Antwort mit `1`; Warnung zur Rundung | REQ-SYN-02, REQ-SYN-14 |
| 42 | durch Ergebnis teilen | keine; Warnung zur Speicherung von `1,0` in `Flurina` | REQ-SYN-14 |
| 43 | `continue` | 55, 90, 54, 90, 53, 90, 52, 51, 90 (je eine Zeile) | REQ-SEM-02 |
| 44 | `break` | 55, 90, 54, 90, 53, 90, 52 (je eine Zeile) | REQ-SEM-02 |
| 45 | do-while mit `größer als` | `0` | REQ-SEM-02 |
| 46 | leerer Funktionskörper | keine, ohne Warnung | REQ-LEX-06a |
