# Auswertung von `Fragen.txt`

Diese Datei enthält nur, was **über** `Spezifikationen.md` und `Synonyme.md` hinaus hilft. Verbindlich
bleiben diese beiden Dateien; `Fragen.txt` dient nur zur Auslegung offener Stellen. Gelesen wurden alle
Fragen von F-001 bis FF-291.

Kennzeichnung:

- **[Antwort]** – ausdrücklich so beantwortet.
- **[Vorschlag angenommen]** – die Person hat einem Vorschlag zugestimmt.
- **[Ableitung]** – Schluss aus Antworten oder Spezifikation, nicht ausdrücklich entschieden.

Hinweis zum Lesen: Ab Iteration 17 (FF-145) steht im Feld `Status` meist `OFFEN`, obwohl jede Frage eine
Antwort hat. Die Antwort zählt, nicht der Status. Spätere Antworten ersetzen frühere.

---

## 1. Präzisierungen nach Komponenten

### 1.1 Kommandozeile, Dateien, Bibliotheken

- **Keine Entwickleroptionen zugesagt** (F-001, REQ-CLI-02): `--ast` u. Ä. waren nur ein Vorschlag ohne
  Bestätigung. Nicht in Hilfetext oder öffentliche Optionen aufnehmen.
- **Dieselbe Datei** (FF-003, FF-237, REQ-MOD-07): Eine relativ und eine absolut übergebene Datei ist
  dieselbe Datei. Vor dem Vergleich also auflösen. [Antwort]
- **Name Mangling** (F-005, F-007, REQ-MOD-05/06/09): Zweck ist auch, Reverse Engineering zu erschweren.
  Der Code nach dem Marker einer Bibliothek darf deshalb gar nicht in der Binärdatei landen. [Antwort]
- **Zyklus** (FF-045, FF-174 (3), FF-177, REQ-MOD-10): `A` und `B` dürfen einander direkt über `B.f` und
  `A.f` aufrufen, auch eine Bibliothek das Hauptprogramm. Nur der Umweg `A.B.f` ist verboten. [Antwort]
- **Reservierte Namen** (FF-218, REQ-LEX-01): `Liste.f` ist zulässig, weil der Punkt ohne Leerraum den Namen
  eindeutig macht. Der Lexer muss `Name.Name` also vor der Prüfung auf reservierte Wörter zusammenfassen.
  [Ableitung]
- **Fremde Dateifehler halten die Analyse nicht auf** (FF-189 (5), NFR-03): Intakte Dateien werden trotz eines
  Dateifehlers in einer anderen Datei geparst, und ihre Fehler werden mit ausgegeben. [Antwort]

### 1.2 Lexer

- **Aufteilung Lexer/Parser** (F-014, F-016, F-035, REQ-LEX-01/02): Der Lexer liefert neutrale Wort- und
  Pronomen-Token. Der Parser wählt die Regel über das Verb. [Vorschlag angenommen]
- **Dateinamen** (FF-017, REQ-LEX-05): Das einzige nötige Escape in Pfaden ist das Leerzeichen. [Antwort]
- **Listen** (FF-012, FF-018): `1,2,4, 5` ohne `und` ist keine gültige Liste. `1,2,4` bleibt darin ein
  Zahl-Token mit Warnung. [Antwort]
- **Tabulator nach dem Punkt** (FF-265): Der Satz ist trotzdem beendet. Nur die Tabulator-Meldung erscheint,
  kein Folgefehler. Das Muster „eine Ursache, eine Meldung“ gilt auch sonst. [Antwort / Ableitung]

### 1.3 Parser

- **Tippfehler** (FF-020): Nie erraten oder akzeptieren. Abweichungen in Beispielen sind Versehen. [Antwort]
- **Beispiele** (F-029, F-036, FF-020, Abschnitt 6): Jedes Beispiel ist unabhängig. Die Python- und
  C++-Äquivalente dürfen im Verhalten nicht vom Kompilat abweichen und eignen sich daher als Testerwartung.
  Die Laufzeitprüfungen darin sind Absicht (FF-176, FF-228): Sie zeigen, was das Programm unter der Haube tut.
- **Pronomen + Wort** (F-017, REQ-LEX-02): Das Wort ist ein Feld *oder* meint die ganze Variable. Erst das Feld
  suchen, dann die Variable. [Antwort]
- **Feldzuordnung** (F-040, REQ-SYN-11): Strukturname + Zuweisungsverb + nächstes großgeschriebenes Wort. Das
  grammatische Geschlecht spielt keine Rolle. [Antwort]
- **`zählt … zusammen`** (F-052, FF-127): Alles zwischen den beiden Wörtern wird summiert, auch mehr als zwei
  Werte (`zählt A, B und C zusammen`). [Antwort]
- **Subjekt im Funktionskörper** (F-049): Nach dem angenommenen Vorschlag ist das Subjekt der Funktionsname,
  außer bei lokalen Variablen. Beispiele der Spezifikation verwenden aber Parameter als Subjekt
  (`Anna sagt ihren Wert.`). Empfehlung: Den Funktionsnamen nur bei Parameter-Phrase, `gibt … zurück` und
  `diese … Zahlen` verlangen, sonst jedes sichtbare Subjekt zulassen. [Ableitung]

### 1.4 Typen und Semantik

- **Parametertypen** (F-051, FF-028, REQ-SYN-07): Ein Typ gilt von Beginn der Funktion an. `wird um 5 erhöht`
  zählt als erste Zuweisung. [Antwort]
- **Kein Typ aus Laufzeitwerten** (FF-258 (3), FF-270, REQ-SYN-01): Die Auffangregel `str` greift nur, wo keine
  andere Regel passt. Die drei `double`-Fälle (`Zahl`-Deklaration, Parameterart `Zahl`, Zahlenabfrage) bleiben.
  [Antwort]
- **Rückgabetyp** (FF-244, REQ-SYN-07): Ohne typisiertes Ziel entscheidet das geschriebene Wort:
  `multipliziert diese … Texte` ergibt einen Text. [Antwort]
- **Garbage Collector** (F-058, F-059, REQ-SYN-03): Gewünscht ist ein echter Garbage Collector, keine reine
  Referenzzählung. Referenzen sollen später auf weitere Typen erweiterbar sein. [Antwort]
- **Rekursionsprüfung** (FF-029, REQ-SYN-07): Gesucht wird rückwärts vom eigenen Aufruf bis zum
  Funktionsanfang, wie in REQ-SYN-07 beschrieben. Das ist eine reine Syntaxprüfung, kein Terminierungsbeweis.

### 1.5 Rechnen

- **Zweck der Umwandlung** (FF-149): String → Zahl gilt nur *während* der Rechnung. Zurück in eine
  Textvariable wird wieder ein Text gespeichert. [Antwort]
- **Gleitkomma** (F-062, REQ-SYN-01): Verglichen werden die ersten 70 signifikanten Stellen, nachstehende
  Nullen werden ignoriert. [Antwort]
- **Erhöhen mit Einheit** (FF-268, REQ-SYN-16/17): `Emma` als `int` um `2 km` ergibt die Double→Int-Warnung,
  obwohl `2,0` ganzzahlig ist. [Antwort]

### 1.6 Listen, Arrays, Strukturen

- **Strukturfelder** (F-040, REQ-SYN-01): Der Feldtyp entsteht nur innerhalb der definierenden Datei. [Antwort]
- **Referenz auf lokale Variable** (F-059, FF-036, REQ-SYN-03): Die tiefe Kopie entsteht *vor* dem Ende des
  Gültigkeitsbereichs, erst danach wird freigegeben. [Antwort]
- **`'…'`-Platzhalter in Meldungen** (FF-208, FF-228): Die Textteile „im Array“ und „in der Struktur“ gehören zu
  `liest aus …`; jeweils nur den passenden Teil ausgeben. [Antwort]

### 1.7 Funktionen

- **`die Texte` im Aufruf** (FF-066, REQ-SYN-07): Optional. `"eins"` ist ein Text (Byte-Summe), das Zahlwort
  `eins` ohne Anführungszeichen eine Zahl, auch bei `wird um eins erhöht`. [Antwort]
- **`Die Funktion endet hier.`** (FF-287 (1)): Keine Pflicht. [Antwort]

### 1.8 Schleifen und Zufall

- **`wenn dies …` + `solange, bis …`** (F-061, REQ-SEM-04): Die Bedingung wird in jedem Durchlauf vor der
  Ausgabe geprüft; die Schleife umschließt sie. [Antwort]
- **Modulo-Bias** (F-063, FF-070, REQ-SEM-03): Bekannt und akzeptiert, nicht „verbessern“. [Vorschlag angenommen]
- **Genau zwei Anwendungen** (FF-230): „Dieser Check“ meint beide Anwendungen der Formel, jeweils mit Prüfung der
  Obergrenze. [Antwort]
- **Robuste Tabellenprüfung** (FF-261 (6)): Auch Fälle prüfen, die in den mitgelieferten Tabellen nicht
  vorkommen, da unter MIT jede Person die Tabellen austauschen kann. [Antwort]

### 1.9 Ein- und Ausgabe, Laufzeit

- **Eingabe** (FF-026, REQ-SYN-18): Nach der ersten Zeile wird der *Tastaturpuffer* verworfen. Für Dateien und
  Pipes siehe 4.5. [Antwort]
- **EOF** (FF-057, FF-082): Vorbild ist C++; das Programm läuft weiter. [Antwort]
- **Klammern in Eingaben** (FF-112, FF-123): Nur intern geschützt, der gespeicherte Wert bleibt `<Paul>`. Am
  einfachsten: Platzhalter nur beim Kompilieren auflösen. [Antwort / Ableitung]
- **Schreiben** (FF-109, FF-121, REQ-SYN-06): Fehlende Dateien und Verzeichnisse nur beim Schreiben anlegen und
  das Ergebnis prüfen. [Antwort]
- **`ß` → `ẞ`** (F-065): Bewusst, nicht `SS`. Standardfunktionen für Großschreibung liefern das nicht. [Antwort]

### 1.10 Diagnose

- **Keine Fehlergrenze** (F-074, NFR-03): Der Parser läuft vollständig durch. Wiederaufsetzen am nächsten
  Satzende war der Vorschlag dazu. [Antwort / Vorschlag]
- **Namen in Meldungen** (FF-179, FF-215 (6)): Der Kompiler nennt Variablennamen, das Programm zur Laufzeit
  nicht. Dateinamen nennt auch die Laufzeit, weil die bedienende Person sie braucht. [Antwort]
- **Wortwahl** (FF-179 (7), FF-215 (1)): `Kompiler` für dieses Produkt; technische Begriffe wie `Compilezeit`
  bleiben englisch. [Antwort]
- **Stil neuer Texte** (FF-234, FF-215): „Es wird versucht, …“ mit Komma, eingesetzte Namen und Werte in `'…'`,
  ganze Sätze mit Artikel und Punkt am Ende. [Antwort]

---

## 2. Entscheidungsmuster der Person

1. **Umwandeln mit Warnung statt ablehnen**, solange ein sinnvoller Wert entsteht.
2. **Zeitpunkt entscheidet:** beim Kompilieren feststellbar → `[FEHLER]`, sonst Prüfung zur Laufzeit mit
   `[LAUFZEITFEHLER]`.
3. **Unbemerktes Fehlverhalten ist ein Fehler** (FF-192 (4): keine Standardwerte für fehlende Argumente;
   FF-188 (5): keine stille Reparatur der Tabellen).
4. **Typen stehen beim Kompilieren fest**, per Backtracking aus der ersten Zuweisung, nie aus Eingaben.
5. **Das geschriebene Wort zählt:** `Zahlen`/`Texte`, `heißt`/`ist`, Anführungszeichen bestimmen den Typ.
6. **Vorbilder:** Python für Module, Marker und leere Listen; C/C++ für do-while, `srand`, EOF und
   Include-Guards.
7. **Natürliches Deutsch vor Programmierkonvention**, aber keine Tippfehler. Genus und Kasus werden nicht geprüft.
8. **Alle Fehler sammeln**, jede betroffene Stelle zeigen, aber nicht doppelt für dieselbe Ursache.
9. **Mathematik gilt:** `minus -3` ist `+3`, Punkt vor Strich, Runden zur geraden Zahl.
10. **Gleichbedeutende Schreibweisen werden meist zugelassen** (FF-223, FF-241, FF-257), sofern eindeutig.
11. **Eigenständig und einfach:** keine Abhängigkeiten, Korrektheit vor Geschwindigkeit, später erweiterbar.
12. Bei Auswahlfragen wird meist die erste, konkret ausgearbeitete Option gewählt.

---

## 3. Widersprüche zwischen `Fragen.txt` und Spezifikation (Spezifikation gilt)

### 3.1 Wertebereich der Ganzzahlen

| Stelle | Aussage |
|---|---|
| FF-205 (1), FF-174 (9) | `-2^{255}` bis `2^{255} - 1` (FF-174 mit Vorzeichenfehler) |
| REQ-SYN-01, Meldungstexte (Z. 1107, 1109) | `-2^{128}` bis `2^{128} - 1` |
| REQ-SYN-01, Speicherung | „256 Bit mit Vorzeichen“, rechnerisch `-2^{255}` bis `2^{255} - 1` |
| REQ-SEM-03, FF-248 | Werte der Ganzzahl-Tabelle bis `2^{255} - 1` |
| `Fehlermeldungen.hpp` Z. 138 / Z. 310 | `[FEHLER]` nennt `2^{128}`, `[LAUFZEITFEHLER]` nennt `2^{255}` |

Die Spezifikation nannte bis Commit `b6be223` (Iteration 26) ebenfalls `2^{255}`. Eine Frage oder Antwort, die
die Änderung auf `2^{128}` begründet, gibt es nicht. Behandlung: siehe 4.1.

### 3.2 Inhaltliche Abweichungen in späten Antworten

- FF-142, FF-144: `und` hängt nach `heißt` Texte an → Spezifikation: `und` verbindet nur Anweisungen.
- FF-137, FF-139: `"Anna"` + 3 ist `"Anna3"`; Subtraktion und Division ergeben einen Text → `385`, Ergebnis ist eine
  Zahl. Nur Text + Text wird angehängt.
- FF-131 (1): `Paul hat den Wert von <Emma>.` gültig → Fehler ohne Rechnung im Platzhalter.
- FF-128 (3): `./` verhindert den Namenskonflikt → `./` wird vor dem Vergleich entfernt.
- FF-188 (4): nennt `Mastertabelle_Ganzzahlen.txt` und `Mastertabelle_Gleitkommazahlen.txt` → ohne `en`, wie
  FF-214 (5) selbst klarstellt.
- FF-165, FF-174 (1), FF-189 (1): eigener Fehler und Exit-Code `3` für ein leeres Hauptprogramm → fehlender
  Endpunkt, Exit-Code `6`.

### 3.3 Überholte frühe Antworten (Kurzliste)

| Thema | Alte Antwort | Heute |
|---|---|---|
| F-071, FF-044 | LLVM statisch, `ld`, Windows | eigener Codegenerator und Linker, nur Linux |
| F-003, FF-002, FF-003 | fehlende Bibliothek, Zyklus, doppelte Übergabe: Warnung | Fehler, keine Meldung, Fehler |
| F-005, FF-088, FF-100, FF-111 | Top-Level-Variablen nicht exportiert; `A.B.f` gültig | exportiert mit Standardwert; `A.B.f` Fehler |
| F-008, FF-098, FF-110 | Dateifehler nicht eingebundener Dateien: Warnung | immer Fehler |
| FF-006, FF-048, FF-075, FF-093, FF-107, FF-118, FF-129 | Parser-Probe der ersten 100 Bytes | nur Magic Bytes |
| F-023, FF-094, FF-050, FF-077 | Zeilenumbruch im Satz; Einrückung modulo 4 | Umbruch ist Fehler; Einrückung beliebig |
| F-026, FF-010, FF-060 | fehlender Punkt, ungültiger Satz: Warnung; Punkt nach Anmerkung optional | Fehler; Pflicht |
| F-031 | `sonst` nur mit `falls` | auch ohne |
| F-032 | `älter` usw. nur für Zahlen | auch Texte, mit Umwandlung |
| F-043 | Nachkommastellen abschneiden | zur geraden Zahl runden |
| F-054, F-055, FF-033, FF-072 | Einzelwert füllt erstes Feld | Fehler |
| F-056, FF-067 | Array aus `Zahlen` ist `int` | `double` |
| FF-035 | Text für leere Liste | leere Zeile |
| F-068, FF-040, FF-068 | `befördert` hängt an; ganze Liste vermindern | nur einzelne Elemente, als Zahl |
| FF-013, FF-059, FF-084, FF-105, FF-115 | Überlauf läuft um | Fehler bzw. Laufzeitfehler |
| FF-014, FF-037, FF-082 | `""` ist ein NUL-Zeichen, Länge 1 | Länge 0 |
| FF-058, FF-083 | eigener Buchstabentyp | String |
| FF-059 (3) | `Anna ist minus Paula` rechnet | nur `minus <Zahl>` |
| FF-070, FF-090, FF-103 | Abstand 0,1; `DEUTSCH_ZUFALL_SEED` | Abstand `10^{-70}`; kein Seed |
| FF-081 | `berechnet … zwischen … aus` gültig | ungültig |
| FF-101, FF-089, FF-112, FF-130 | `[[` als Escape; automatische Ersetzung | `\[`; keine Ersetzung |
| FF-049 | kleinster interner Code als Exit-Code | Code der Familie, gemischt `1` |

---

## 4. Verbleibende Lücken und Annahme-Vorschläge

Alle Vorschläge sind Ableitungen und gehören bei Verwendung in `Annahmen.md`.

### 4.1 Wertebereich der Ganzzahlen – Rückfrage empfohlen

Siehe 3.1. **Vorschlag:** Der Spezifikation folgen: gespeichert und gerechnet wird mit 256 Bit, als gültig gelten nur
`-2^{128}` bis `2^{128} - 1`, geprüft bei Literal, Eingabe und jedem Ergebnis. Die Grenzen stehen an *einer* Stelle
für Prüfung und Meldung, damit eine Umstellung auf `2^{255}` eine einzeilige Änderung bleibt. Das Laufzeitmakro
(Z. 310) an die Spezifikation angleichen. Tabellenwerte bis `2^{255} - 1` bleiben zulässig, weil sie nur intern
modulo verwendet werden (in der mitgelieferten Tabelle sind alle kleiner als `2^{128}`).

### 4.2 Kommandozeile, Dateien, Bibliotheken

| Lücke | Vorschlag |
|---|---|
| Kanal des Hilfetexts | stdout bei `--Hilfe`, stderr bei Aufruffehlern |
| Unbekannte oder doppelte Option, fehlender Optionswert | Hilfetext, Exit-Code `2` |
| `-h`/`-v` zusammen mit Dateien | Option ausführen, nicht kompilieren, Exit-Code `0` |
| `--Ziel` fehlt oder ist nicht beschreibbar | fehlende Ordner anlegen (wie REQ-SYN-06), sonst Dateifehler, Exit-Code `3` |
| `--Name` enthält `/` oder ist leer | Aufruffehler, Exit-Code `2` |
| Hauptprogramm ohne Endung: Ausgabe hätte den Namen der Quelldatei | Fehler, Quelldatei nie überschreiben |
| Suchort der Master-Tabellen nach der Installation | Ordner relativ zur Programmdatei des Kompilers |
| Datei bindet sich selbst ein (F-004, unbeantwortet) | wie ein Zyklus: keine Meldung, keine Wirkung |
| Marker mehrfach oder in einem Block (F-006, unbeantwortet) | erster gilt, weitere ohne Wirkung mit Hinweis; im Block Syntaxfehler |
| Bibliotheksname passt nicht zu `identifier` (`mathe.deu`, `a-b.deu`) | Übergabe erlaubt, Einbindung nicht möglich |
| Aufruf vor Definition (REQ-SYN-07) gegen gegenseitige Aufrufe im Zyklus (REQ-MOD-10) | Die Regel gilt nur innerhalb einer Datei; erst alle Signaturen sammeln, dann Körper prüfen |

### 4.3 Lexer und Parser

- **Einrückung außerhalb von Anführungszeichen:** REQ-LEX-02a nimmt Leerzeichen am Zeilenanfang nur in Blöcken aus.
  Vorschlag: Auf oberster Ebene sind mehrere führende Leerzeichen und führende Tabulatoren ein Fehler.
- **Paarweises Zählen im ignorierten Text** (REQ-SEM-07, FF-290): Ungeklärt sind Apostrophe und `"` in einzeiligen
  Anmerkungen. Vorschlag: streng zählen, `\`-Escapes überspringen, Anmerkungen nicht gesondert behandeln.
- **Strukturtyp und Variable mit gleichem Namen** (F-040, unbeantwortet): Fehler, wie bei Funktion und Variable.
- **`zwischen … und …` mit Variablen:** Die EBNF erlaubt nur Zahl-Literale. Bezeichner sind daher ein Syntaxfehler.

### 4.4 Typen, Listen, Arrays, Strukturen

| Lücke | Vorschlag |
|---|---|
| Verschiedene Rückgabetypen in mehreren `gibt … zurück` (F-050, unbeantwortet) | erste Rückgabe legt den Typ fest, spätere werden mit Warnung umgewandelt |
| `gleich`/`ungleich` zwischen Text und Zahl | Text mit Warnung in eine Zahl umwandeln; Text mit Text zeichenweise |
| Vergleich ganzer Listen, Arrays, Strukturen (F-032, unbeantwortet) | Fehler (Typen und Semantik) |
| `länger`/`kürzer`: Bytes oder Zeichen | Unicode-Codepoints, wie Spalten in NFR-02 |
| Ausgabe ganzer Arrays oder Strukturen (F-064, unbeantwortet) | Fehler mit Hinweis, ein Feld anzugeben |
| Arraygröße 0, negativ oder Kommazahl (F-056, unbeantwortet) | Fehler |
| `zeigt … diese Liste` (F-057, unbeantwortet) | die Liste des Subjekts |
| Umwandlung Double → Int außerhalb des Ganzzahlbereichs | Wertebereichsfehler der Ganzzahlrechnung, Exit-Code `7` |

### 4.5 Ein- und Ausgabe

- **Sehr große und kleine Gleitkommazahlen:** Nur „kürzeste exakte Darstellung“ ist vorgegeben. Vorschlag: immer
  ausschreiben, ohne Exponent, da REQ-SYN-02 „Dezimaldarstellung“ sagt.
- **Rest des Eingabepuffers verwerfen:** Bei Pipe oder Datei gingen sonst alle weiteren Eingaben verloren.
  Vorschlag: nur bei einem Terminal verwerfen, sonst zeilenweise weiterlesen.
- **Reihenfolge von stdout und stderr:** stdout vor jeder Laufzeitmeldung und vor jeder Eingabe leeren.

### 4.6 Fehlende Meldungstexte

Die Schwere ist meist geregelt, der Wortlaut fehlt. Neue Texte nach dem Stil in 1.10 bilden und als Annahme führen:

- kleingeschriebener Satzanfang (Warnung, REQ-LEX-01a)
- allgemeiner Syntaxfehler; nicht geschlossenes Anführungszeichen oder Klammer
- mehrfache Einbindung in derselben Datei (Hinweis, REQ-MOD-04)
- Endlosschleife; nie veränderte Schleifenvariable (Warnungen, REQ-SEM-02)
- Strukturfelder: unbekannt, doppelt, nicht initialisiert (REQ-SYN-11)
- unzulässige Rekursion; Aufruf vor der Definition; Zuweisung des Ergebnisses einer `void`-Funktion (REQ-SYN-07)
- doppelte Funktion mit gleicher Parameteranzahl; Name zugleich Funktion und Variable (REQ-SYN-01)
- falsche Anzahl bei `diese … Zahlen` bzw. `diese … Texte` (REQ-SYN-14)
- gemischte Liste (Warnung, REQ-SYN-01)
