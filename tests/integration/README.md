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
| `.fehler`   | Erwartete Kompilermeldungen. Vergleich über Schwere, Code, Zeile und Spalte – nicht über den vollen Text –, damit Formulierungsänderungen nicht alle Tests brechen. Existiert die Datei, darf keine Binärdatei entstehen, sofern sie Fehler enthält. |
| `.eingabe`  | Wird der Binärdatei als stdin übergeben (Beispiele 17–19) |
| `.exitcode` | Optional: erwarteter Exit-Code der Binärdatei (Standard 0; Laufzeitfehler, F-070) |

## Ablauf eines Testfalls

1. `deutsch <Hauptprogramm> [<Bibliotheken>...]` in einem temporären
   Arbeitsverzeichnis aufrufen.
2. Kompilermeldungen (stderr) und Exit-Code mit `.fehler` vergleichen.
3. Bei erfolgreicher Übersetzung die Binärdatei ggf. mit `.eingabe` als
   stdin ausführen. Einen festen Zufalls-Seed gibt es nicht
   (`DEUTSCH_ZUFALL_SEED` entfällt, FF-103).
4. stdout mit `.ausgabe` vergleichen, Exit-Code prüfen.
5. Für Dateioperationen (Beispiel 26) zusätzlich den Inhalt der
   erzeugten Datei im Arbeitsverzeichnis prüfen (`<Name>.datei.<Dateiname>`).

Umsetzung geplant als kleines CMake-Skript (`cmake -P`) oder Python-freier
Test-Treiber in C++, registriert über CTest (ein CTest-Eintrag je Testfall,
damit Fehlschläge einzeln sichtbar sind). Außer dem gebauten Kompiler
und dem Linker `ld` (NFR-01) wird nichts benötigt – insbesondere kein
bestimmter C++-Compiler und kein `clang`. Fehlt `ld`, werden die Tests,
die eine Binärdatei ausführen, als übersprungen gemeldet.

Zufallsbeispiele (31–33) können nicht auf exakte Werte prüfen, da der
erste Index von der Systemzeit abhängt und es keinen festen Seed gibt
(REQ-SEM-03, FF-090, FF-103). Geprüft wird, dass die Ausgabe im
effektiven Bereich liegt bzw. ein Element der Liste ist.

## Zuordnung der Beispiele 1–39 zu offenen Fragen

Ein Beispiel gilt als **blockiert**, solange die genannte Frage die
erwartete Ausgabe oder die Gültigkeit des Programms bestimmt. Erwartungen
blockierter Tests werden erst nach Klärung festgeschrieben.

| Beispiel | Inhalt | Blockiert durch |
|---|---|---|
| 1 | Name ausgeben | F-064 (Zeilenumbruch) |
| 2 | Zuweisung aus Variable | F-036, F-037 |
| 3, 4 | GROSS/klein | F-036 (`Paul heißt Paul`), F-065, F-027 |
| 5 | Wert ausgeben | F-046 |
| 6 | Wenn … gibt er … aus | F-031, F-016 |
| 7 | nachgestellte Bedingung | F-061 |
| 8 | Zählschleife | F-060 |
| 9 | Schleifenblock, befördert/verliert | F-021, F-068, F-014 („Das Auto“) |
| 10 | Endlosschleife | F-032, F-060 – Test nur auf Übersetzung, nicht Ausführung |
| 11–14 | Dialog-Interpolation | F-062, F-043 (14), F-064 (Zahlformat „1,25“) |
| 15, 16 | Produkt | F-044 |
| 17–19 | Eingabe | F-066 |
| 20 | Einstiegspunkt | F-006, F-069 |
| 21 | Funktion, „zwei Zahlen“ | F-019, F-050, F-052 |
| 22 | benannte Parameter | F-050 |
| 23 | `'Emma'` im Funktionskörper | F-022, F-052 |
| 24, 25 | Module | F-003, F-005, F-006, F-022 |
| 26 | Dateien | F-024, F-026, F-067 |
| 27 | Listen | F-018, F-023, F-048, F-057, F-058 |
| 28, 29 | Arrays | F-056, F-028, F-036 |
| 30 | Strukturen | F-028, F-036, F-040, F-053, F-045 |
| 31, 32 | Zufallszahl | F-063 |
| 33 | Zufallsauswahl | F-036, F-063, F-014 („Der Verkäufer“) |
| 34 | String → Zahl | F-042 |
| 35–39 | erweiterte Bedingungen | F-029, F-030, F-033, F-034 – bis zur Klärung als erwartete Syntaxfehler |

## Zusätzliche Fehlerfall-Tests (Auswahl)

- Dateiprüfung: falsche Endung, Latin-1-Datei, Binärdatei (REQ-FILE-01–05).
- Modulzyklus (F-004), fehlendes Modul (F-003).
- Zufallsgrenzen mit leerem Intervall (REQ-SEM-03).
- Implizite String→Zahl-Konvertierung erzeugt die Warnung aus REQ-SYN-02.
- Laufzeitfehler: Division durch null, leere Liste, fehlende Datei (F-070).
