# Annahmen

Verbindlich sind `Spezifikationen.md` und `Synonyme.md`. Diese Datei sammelt die Entscheidungen, die dort
nicht oder nicht eindeutig geregelt sind. Jede Annahme steht auch als Kommentar an der passenden Stelle im
Code. Herkunft und Abwägung: `docs/Auswertung_Fragen.md` und `docs/Auswertung_Sonderfaelle.md`.

## Rückfragen, die eine Entscheidung brauchen

1. **Wertebereich der Ganzzahlen.** REQ-SYN-01 spricht von „256 Bit mit Vorzeichen“, nennt in den Meldungen aber
   `-2^{128}` bis `2^{128} - 1`. Umgesetzt: gerechnet wird mit 256 Bit, gültig sind nur `-2^{128}` bis
   `2^{128} - 1`. Die Grenze steht an einer Stelle (`imWertebereich` in `runtime/src/Zahl.cpp`).

## Kommandozeile, Dateien, Bibliotheken

- Der Hilfetext geht bei `--Hilfe` nach stdout, bei falschen Argumenten nach stderr.
- Unbekannte oder doppelte Optionen, fehlende Optionswerte und ein Programmname mit `/` sind falsche Argumente.
- Ein fehlender Zielordner wird angelegt. Eine übergebene Quelldatei wird nie mit dem erzeugten Programm überschrieben.
- Die Master-Tabellen liegen nach der Installation in `../share/deutsch` neben dem Ordner des Kompilers.
- Bindet eine Datei sich selbst ein, gilt das als Zyklus: keine Meldung, keine Wirkung.
- „Kein Aufruf vor der Definition“ (REQ-SYN-07) gilt innerhalb einer Datei, nicht zwischen Dateien eines Zyklus.

## Lexer und Parser

- REQ-LEX-02a nimmt nur die Einrückung in Anführungszeichen aus. Auf oberster Ebene sind führende Tabulatoren und
  mehrere führende Leerzeichen ein Fehler.
- Ein kleingeschriebenes Wort am Satzanfang wird nur bei Artikeln, Pronomen und Schlüsselwörtern bzw. mit Warnung angenommen.
- Zahlwörter sind überall erlaubt, wo eine Zahl stehen darf.
- Zusätzlich zur EBNF angenommen, weil der Text der Spezifikation sie vorsieht: `Anna sagt 5.`, `ruft: "…"`,
  `flüstert: "…"`, `gibt aus: "…"`, Bezeichner bei `fügt der Liste … hinzu`, `Paul ist eine Person.`.
- Umgestellte Satzstellung (`Solange …, sagt Anna …`) gilt wie nach `Wenn …,` auch nach `Solange …,`.

## Typen und Semantik

- Mehrere `gibt … zurück` mit verschiedenen Typen: Die erste Rückgabe legt den Typ fest, spätere werden umgewandelt.
- `gleich` und `ungleich` zwischen Text und Zahl wandeln den Text um; Text mit Text wird Zeichen für Zeichen verglichen.
- `länger` und `kürzer` vergleichen bei Texten die Anzahl der Zeichen (Codepoints).
- Ganze Listen, Arrays und Strukturen können nicht verglichen, ganze Arrays und Strukturen nicht ausgegeben werden.
- Ein Strukturname darf nicht zugleich Variable oder Funktion derselben Datei sein.

## Laufzeit

- Kommazahlen werden immer ohne Exponent ausgegeben.
- stdout wird vor jeder Laufzeitmeldung und vor jeder Eingabe geleert.

## Architektur

- Die Semantik liefert statt eines annotierten AST ein eigenes, vollständig aufgelöstes Modell
  (`include/deutsch/semantik/Modell.hpp`).

## Ergänzte Meldungen

Die Spezifikation verlangt diese Meldungen oder setzt sie voraus, legt aber keinen Wortlaut fest. Die Texte stehen
in `include/deutsch/diagnose/Fehlermeldungen.hpp`, Abschnitt „Ergänzte Meldungen“.
