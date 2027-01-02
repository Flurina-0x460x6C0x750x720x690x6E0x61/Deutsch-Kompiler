# Auswertung von `Sonderfälle.txt`

Grundlage: `Spezifikationen.md` (Abschnitte 1–5), `Synonyme.md`, `Sonderfälle.txt` (SF-001 bis SF-201).
`Sonderfälle.txt` dient nur der Interpretation; bei Widerspruch gilt die Spezifikation. Die meisten
Entscheidungen sind dort schon eingearbeitet und fehlen hier. Mit **[E]** markierte Aussagen sind eigene
Empfehlungen, keine Entscheidungen der verantwortlichen Person. `SF-040` (überzählige Pronomen) ist
unbeantwortet; es gilt REQ-LEX-02.

## 1. Präzisierungen, die in der Spezifikation fehlen oder nur indirekt stehen

**Lexer / Wortschatz**
- SF-132 (REQ-SYN-07): Verbpartikel wie `Ab` kollidieren nicht mit dem kleinen `ab`. Die automatische
  Namensvergabe überspringt deshalb `Ab` nicht (auch die Folge `Aa`, `Ab` … in REQ-SYN-07 enthält es).
  `Er`, `Es`, `Im`, `Am` werden laut Spezifikation übersprungen. `An`, `Zu` wie `Ab` behandeln **[E]**.
- SF-052 (REQ-LEX-04/05): Merksatz „Punkt + Leerraum = Satzende, Punkt ohne Leerraum = Dateiname/qualifizierter Name“.

**Parser**
- Gestrichene Phrasen. Die Spezifikation schließt sie meist nur über die abschließende Liste aus
  (REQ-LEX-08); sie eignen sich als Negativtests: `nimmt … mal …` (SF-089), `gibt … wieder` (SF-090),
  `trägt den Wert` (SF-091), `Sobald` (SF-095), `hinengeschrieben` (SF-081), `erfragt nach einer Zahl`,
  `erbittet um eine Zahl` (SF-082). Ausdrücklich ungültig sind schon `teilt` allein und `berechnet … zwischen … aus`.
- SF-088 bis SF-093 (REQ-LEX-08): Mehrdeutige Verben sind gewollt. Die Wörter um das Verb sind der Schlüssel;
  ohne Treffer in `Synonyme.md` ist der Ausdruck falsch. Nicht raten, nicht „ähnlich“ zuordnen.
- SF-165 (REQ-SYN-15): `ist` **vor** dem Wert ist eine Zuweisung, `ist` **nach** dem Wert ein Vergleich.
- SF-036 (REQ-LEX-01a): Auch nach einem Block mit eigenem Schlusspunkt folgt der Punkt des äußeren Satzes (`….".`).

**Semantik**
- SF-139 (REQ-SYN-07): Im Funktionskörper darf jede Variable Subjekt sein, nicht nur der Funktionsname.
- SF-115 (REQ-SYN-03): Eine Referenz ist als Referenz auf den *Inhalt* gedacht; die Kopie am Scope-Ende ist ein Implementierungsdetail.
- SF-170 (REQ-SEM-02): Bei `als` wird nicht geprüft, ob der Körper die Variable schon selbst ändert; die Schrittweite kommt immer dazu.
- SF-101, SF-105 (REQ-SYN-01): „Typ aus dem Wert“ gilt nur für Verben, die den Typ nicht selbst festlegen.
- SF-124, SF-128, SF-179: `str` ist der allgemeine Standardtyp, wenn nichts bestimmbar ist. Ausnahmen regelt die
  Spezifikation (`Zahl` und Zahl-Eingabe → `double`).

**Laufzeit**
- SF-177 (REQ-SYN-18): Das Verwerfen der übrigen Zeilen gilt bewusst auch bei Pipe/Umleitung; in der Anmerkung
  steht, dass dadurch Zeilen für spätere Eingaben verloren gehen können.
- SF-180 (REQ-SYN-18): Nichtdeutsche UTF-8-Zeichen sind in Eingaben zulässig.
- SF-199 (REQ-SEM-06): Keine Debuginformationen im erzeugten Programm.

## 2. Entscheidungsmuster

1. **Lesbar wie eine deutsche Geschichte.** Alltagsbedeutung und Schulgrammatik entscheiden (SF-017, 042, 077, 088, 169).
2. **Früh und immer gleich melden.** Abgestufte Fälle „Warnung, solange nicht benutzt, sonst Fehler“ wurden gestrichen (SF-004, 014, 015, 018, 022).
3. **Kein Raten.** Stille oder automatische Ersetzungen und doppeldeutige Kurzformen entfallen (SF-057, 087, 104, 116, 159, 183, 187).
4. **Umwandeln statt ablehnen, aber mit Warnung** bei den Basistypen `int`, `double`, `str` (SF-099, 100, 108, 135, 180).
5. **Nachsicht bei Harmlosem:** Endung, mehrfache Einbindung, leerer Block, Einrückung (SF-002, 003, 020, 049, 056).
6. **Beim Kompilieren melden, was deterministisch feststeht;** sonst zur Laufzeit (SF-123, 158, 193).
7. **Ausnahmen streichen, wenn es eine gleichwertige reguläre Form gibt** (SF-053, 060, 065).
8. **Aufwand begrenzen:** Genus-/Kasusprüfung und `und` als Textverkettung nicht in der ersten Version (SF-041, 104).

## 3. Widersprüche zur Spezifikation (Spezifikation gilt)

| SF | Aussage dort | Es gilt |
|---|---|---|
| 016 | leere, unbenutzte Bibliothek: Warnung | Hinweise (REQ-FILE-08, REQ-MOD-03) |
| 039 | nur Wertnomen als Namen verboten | auch Schlüsselnomen, Pronomen, Artikel, Schlüsselwörter (REQ-LEX-01) |
| 044 | Genitiv auf s/ß/x/z mit Apostroph | kein Apostroph, sondern `von` (REQ-LEX-09) |
| 048 | Begründung: Regel betreffe nur die Einrückung (angekreuzt ist aber „drinnen lassen“) | Fehler zwischen Wörtern und Sätzen; Einrückung in Anführungszeichen frei (REQ-LEX-02a) |
| 056 | leerer Block mit Warnung | keine Warnung (REQ-LEX-06a) |
| 058 | Punkt nach mehrzeiliger Anmerkung wird ignoriert | Punkt ist Pflicht (REQ-LEX-07) |
| 070 | `1,2,4` ist ein Fehler | Warnung, gespeichert als `1,24` (REQ-LEX-03) |
| 085 | `100 km` ist einfach `100` | `km`, `m`, `g`, `kilo`, `Kilo` → `double` (REQ-SYN-17) |
| 107 | `ist der Wert, der …` wandelt in eine Zahl um | neue Variable erhält den Typ des gelesenen Werts (REQ-SYN-01) |
| 126 | Laufzeitfehler nennt den Listennamen | keine Namen zur Laufzeit, andere Texte (REQ-SEM-06, REQ-SYN-13) |
| 132 | nur reservierte Nomen und Blacklist überspringen | auch Pronomen, Artikel, Schlüsselwörter (REQ-SYN-07) |
| 135, 136 | eigene Meldungstexte | Texte aus REQ-SYN-07 |
| 136 | mit benannten Argumenten müsse man die anderen Parameter nicht befüllen | zu wenige Argumente sind ein Fehler (REQ-SYN-07) |
| 143 | gleicher Name im Block ist ein Fehler | nur, wenn die Top-Level-Variable dort unsichtbar ist oder ausdrücklich deklariert wird; sonst Zuweisung (REQ-SYN-08) |
| 150 | Beispiele mit `addiert … zusammen` | `zusammen` ist dort verboten (REQ-SYN-14) |
| 151 | Subtraktion/Division über die UTF-8-Summe | Zahl-Strings zählen als ihre Zahl (REQ-SYN-14) |
| 160 | am Ende „wieder in eine Zahl“ (wohl Schreibfehler) | wieder in einen String (REQ-SYN-16) |
| 162 | `älter`, `höher` … nicht für Texte; `größer` über die Byte-Summe | alle für Texte zulässig; Zahl-Strings als Zahl (REQ-SYN-15) |
| 176 | Ausgabe endet mit Punkt, nicht mit Zeilenumbruch | jede Ausgabe endet mit `\n` (REQ-SYN-18) |
| 178 | leere Eingabe ohne Hinweis | Hinweis bei Zahlenabfragen (REQ-SYN-18) |

## 4. Mehrdeutigkeiten, die der Parser auflösen muss (eigene Analyse)

### 4.1 Vorgehen [E]

1. Finites Verb bestimmen: im Aussagesatz nach dem Subjekt, bei Inversion das erste Wort.
2. Partikel bzw. Partizip (`aus`, `zurück`, `heraus`, `übergeben` …) bis zur **Teilsatzgrenze** suchen, nicht nur am
   Satzende: `gibt ihren Wert aus, wenn dies …`, `gibt ihren Wert aus und Paula …`.
3. Spezifischste Phrase zuerst; feste Phrasen mit `sich`/`es` **vor** dem Überspringen von Pronomen prüfen
   (`nennt sich "X"` ist eine Zuweisung, `nennt ihren Wert` eine Ausgabe).
4. Was nur die Symboltabelle entscheidet (Funktion oder Variable, Liste oder Struktur), bleibt im AST offen.

### 4.2 Unterscheidungstabelle

`N` Zahl, `W` Wert, `X`/`Y` Bezeichner, `F` Funktion, `WN` Wertnomen.

| Verb | Merkmal am Umfeld → Operation |
|---|---|
| `übergibt` | `Y eine Liste, auf dieser/der …` → Liste anlegen · `Y ihre/seine Liste` → Kopie · `F die Zahlen … und merkt sich …, welches F zurückgibt` → Aufruf mit Ergebnis · `Y W` → Aufruf oder Zuweisung (Semantik). Die letzten zwei Formen sind nur für `übergibt` belegt, nicht für `schenkt`, `kopiert` … |
| `nimmt` | `aus … an Position N heraus` · `aus … die/den WN W heraus` · `W in die Liste auf` → anhängen · `Anzahl + Parameterart [entgegen]` → Parameter. `nimmt 2 in die Liste auf` und `nimmt 2 Zahlen` trennt erst das Wort nach der Zahl |
| `gibt` | `aus` → Ausgabe (`das … Feld … aus` → Array-Feld) · `zurück` → Rückgabe · `ab` → Vermindern. `gibt das Ergebnis` ist ohne Partikel ungültig |
| `trägt` | `den Namen`/`die Bezeichnung` → Text · `X um N` → Erhöhen · `ein:` (Subjekt `FILE_TOKEN`) → Datei |
| `führt` | `den Wert` → Zuweisung · `F aus und speichert das Ergebnis ab` → Aufruf · `Y diese Liste vor` → Referenz |
| `zieht` | `W ab` → Differenz vom eigenen Wert · `aus … heraus` → Herausnehmen |
| `meldet` | `zurück` → Rückgabe · sonst `[Pronomen] WN` oder `: "…"` → Ausgabe |
| `ergänzt` | `ergänzt:` → Datei · `die Liste um W` → Anhängen |
| `teilt` | `A durch B` → Division · `Y diese Liste mit` → Referenz · sonst Fehler |
| `hat` | `den Wert [von]` · `den Namen`/`den Text` → Text · `N Einheit WN` → Zuweisung · `Pronomen + in … umbenannt` → Umbenennen · `Pronomen + Feld + in … geändert` → Feld · `einen/ein Feld von W` nur in der Strukturanlage · `, hat ein …` in der Strukturdefinition · `den gleichen Wert wie … hat` → Vergleich |
| `ist` | `der Wert, der …` → Lesen · `das Negative von` · `minus N` · `eine Liste` · `ein Text`/`eine Zahl`/`eine Gleitkommazahl` → Deklaration · `ein/eine S, …` → Struktur · `benannt`/`bezeichnet als` → Text · `N … alt` · `hier zu Ende` · sonst Wert/Rechnung. Hinter dem Operanden → Vergleich |
| `wird`/`werden` | `nun der Wert … übergeben` → Neuzuweisung · `um N erhöht` · `mit: … überschrieben` → Datei · `genannt`/`betitelt`/`bezeichnet als` → Text · `ausgeführt`/`gestartet` … → Aufruf ohne Argumente · `von/für X ausgeführt und …` → mit Ergebnis · `[die Zahl(en)/Texte] … gegeben/übergeben` → Aufruf · `Das Modul … eingebunden` · `Im … Feld … hineingeschrieben` · `diese Schleife`/`dieser Schleifendurchgang` · `hier beendet` |
| `rechnet` | `es aus`/`es nach` → Dialog · `A und B zusammen` → Summe · `A minus/mal/geteilt durch B` · `diese … Texte zusammen` |
| `berechnet`, `ermittelt` | `es` → Dialog · `die Summe/Differenz/… von A und B` → Rechnung · nur `ermittelt`: `aus … die Zahl W` → Suchen, `an Stelle N aus …` → Stelle lesen |
| `zählt` | `A und B … zusammen` → Summe · `diese … Zahlen/Texte zusammen` · `A dazu` → eigener Wert |
| `sucht` | nur `… aus` → Zufallsauswahl; Suchen nach Wert heißt `liest`/`findet`/`ermittelt` |
| `bittet` | `um WN` → Eingabe · `Y um Auskunft: "…"` → Frage im Dialog |
| `verlangt`, `erfragt`, `fordert`, `erbittet` | nur Eingabe; Zahl oder Wert nach der Kategorie des WN (Synonyme, Abschnitt 8) **[E]** |
| `fragt` | `nach … WN [: "…"]` → Eingabe · `Y: "…"` → Dialog |
| `holt` | `aus … heraus` → Herausnehmen · `sich den Inhalt von <Datei>` → Datei lesen |
| `schreibt` | `sich auf:` → Datei · `W auf die Liste` → Anhängen |
| `liest` | `<Datei> und merkt sich …`/`<Datei> aus` → Datei · `aus X die WN W`, `die WN W aus X` → Suchen · `Stelle N`/`Position N` → Stelle lesen. `liest Emma.txt aus` ≠ `liest aus Emma …`; `den Wert 55` ≠ `den Wert an Position 2` |
| `merkt sich`, `speichert` | `:` oder `folgende Schritte:` → Funktionsdefinition · nach `und` → Ergebnis-Zusatz, keine eigene Anweisung |
| `startet`, `liefert` | `F startet` → Aufruf ohne Ergebnis · `X startet F und merkt sich …` → mit Ergebnis · `F liefert an X` → mit Ergebnis · `liefert W zurück` → Rückgabe |
| `besteht aus` | `N [* N] Feldern` → Array · `dem Text "…"` → Zuweisung · sonst Struktur. Falle: `Eine Notiz besteht aus dem Text und dem Titel.` ist eine Struktur, da nach `Text` kein Wert folgt und `Text` als Feldname erlaubt ist |

### 4.3 Inversion nach `Wenn …, `

- Entscheidung am ersten Wort nach dem Komma (und optionalem `dann`): Anführungszeichen → Block; finites Verb →
  Inversion; sonst normale Stellung. Nach `sonst` ebenso (Beispiel 36). Im Block ist Inversion verboten.
- Form: `Verb Subjekt Rest [Partikel]`. Der erste Nominalausdruck ist das Subjekt: `gibt er ihren Wert aus`,
  `zieht Anna 5 ab`, `wird Anna um 5 erhöht`, `übergibt Emma Flurina 5`, `fragt Gelgia Flurina: "…"`.
- Der Verbnumerus begrenzt das Subjekt **[E]**: `addiert Max Anna und Paula` (Subjekt `Max`), aber
  `sagen Anna und Paula ihren Wert` (Plural-Subjekt).
- `wird diese Schleife …` hat immer diese Stellung und kein Variablensubjekt.
- Als Einzelaktion gelten nur `single_loop_action` und `loop_control`. `gibt … zurück`, Datei- und
  Element-/Feldzuweisungen, `endet das Programm hier`, eine Schleife oder ein zweiter Satz mit `und` brauchen einen Block.
- Ob `Solange …, ` Inversion erlaubt, ist offen (die EBNF nennt nur Wenn). Annehmen und in `Annahmen.md` festhalten **[E]**.
- `…, sonst A, wenn B`: enthält `B` das Wort `dies`, gehört es zur Ausgabe (REQ-SEM-04), sonst zu `sonst` **[E]**.

### 4.4 Pluralformen

- Unregelmäßig, daher als Tabelle statt Regel **[E]**: `sind`, `haben`, `werden`, `geben`, `nehmen`, `tragen`, `fahren`, `lesen`,
  `sprechen`, `laufen`, `lassen`, `überlassen`, `halten`, `behalten`, `erhalten`, `enthalten`, `messen`, `wollen`. Verben auf
  `-ert`/`-elt` enden auf `-ern`/`-eln` (`flüstern`, `murmeln`). `sprechen leise` und `leise sprechen` gelten beide.
- Gleichlautend mit Partizipien: `übergeben`, `überlassen` (Plural) sowie `überreicht` (3. Person Singular). Steht
  vorher `wird`/`werden` im Teilsatz, ist es das Partizip, sonst das finite Verb.
- `X und Y sind …`: Zahl/String → Zuweisung an beide; bloßer Bezeichner → Liste (REQ-LEX-09). Platzhalter,
  Rechnungen und feste Formen (`eine Liste`, `benannt`) als Plural-Zuweisung lesen **[E]**.

### 4.5 Weitere Grammatikstellen

- **`und`**: gehört zuerst zur laufenden Phrase (`A und B`, `und merkt sich …`, `, und sagt das Ergebnis`,
  `und verliert dabei`). Eine neue Anweisung beginnt nur, wenn danach ein vollständiger Satz mit Subjekt und Verb folgt.
- **Satzanfang (REQ-LEX-01a):** Das Zählverfahren würde bei `Anna und Paula sind 5.` auch `Anna` kleinschreiben. Nur
  Artikel, Pronomen und Schlüsselwörter kleinschreiben; da sie als Namen verboten sind, geht nichts verloren **[E]**.
- **Genitiv:** `Hans Alter` oder `Pauls Alter` ist erst mit der Symboltabelle auflösbar (zuerst Name ohne `s`, dann mit). Beide Lesarten im AST offenhalten.
- **`Name.Name`:** Datei, qualifizierter Name oder (nach `für`) Parameter; der Lexer liefert ein neutrales Token.
- **Operatoren:** `Emma -2`: nach einem Operanden ist `-` ein Rechenzeichen, sonst Teil des Literals **[E]**.
- **Zahlwörter** überall zulassen, wo die EBNF `number_literal` nennt (REQ-LEX-03, `zwei km` in REQ-SYN-17) **[E]**.

**EBNF enger als der Text der Spezifikation:**
- `Anna sagt 5` steht als gültiges Beispiel in REQ-SEM-07; `io_statement` kennt nach `sagt` nur Wertnomen oder `: "…"`. Zahl zulassen **[E]**.
- `ruft: "…"`, `flüstert: "…"` und Text bei `gibt … aus` sind nach REQ-SEM-01 und Abschnitt 3.3 vorgesehen, fehlen
  aber in der EBNF. Zulassen; für `gibt` die Form `gibt aus: "…"` **[E]**.
- `fügt der Liste … hinzu` erlaubt nur ein Literal. Bezeichner ebenfalls zulassen **[E]**.
- `nimmt aus …` erlaubt nur ein Pronomen; `nimmt aus Flurina …` ist nicht belegt.
- `struct_instantiation` verlangt mindestens ein Feld; `Paul ist eine Person.` ist nicht ableitbar.
