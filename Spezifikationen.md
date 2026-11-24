# Technische Projektspezifikation: Deutsch-Kompiler (Core Engine)

## 1. Einführung und Geltungsbereich

### 1.1 Versionierung und Kompatibilität

- **REQ-VER-01 (Semantische Versionierung):** Spezifikation, Sprachstandard (`.deu`) und Kompiler-Releases folgen **Semantic Versioning (`MAJOR.MINOR.PATCH`)**:
  - **MAJOR:** Breaking Changes an Grammatik (EBNF), Schlüsselwörtern, Typ-/Speichersemantik oder CLI-Flags.
  - **MINOR:** Rückwärtskompatible Erweiterungen (neue Sprachkonstrukte, zusätzliche Verben/Einheiten, neue Warnungen).
  - **PATCH:** Fehlerbehebungen, Klarstellungen in der Spezifikation und interne Optimierungen ohne Änderung der Sprache.
- **REQ-VER-02 (Startversion):** Der Kompiler startet mit der Version `0.1.0`. Die Version `1.0.0` wird vergeben, sobald drei vom Projektverantwortlichen geschriebene Referenzprogramme erfolgreich und korrekt kompiliert werden.

### 1.2 Begleitdokumente und Lesart

- `Fragen.txt` – Klärungsstand aller Fragen zur Spezifikation. Abschnitt **Follow-up-Fragen** enthält die noch offenen Punkte (IDs `FF-xxx`).
- **Kennzeichnung offener Punkte:** Stellen dieser Spezifikation, die mit **(offen: FF-xxx)** markiert sind, sind noch nicht verbindlich und dürfen erst nach Beantwortung der genannten Follow-up-Frage umgesetzt werden.
- `Synonyme.md` – Liste der zulässigen Alternativen (Synonyme) je Operation und der Wertnomen (REQ-LEX-08). Derzeit **Entwurf** (offen: FF-018).
- `Fehlermeldungen.md` – Dokumentation aller Fehler, Warnungen und Hinweise mit ihrer Bedeutung (NFR-03). Wird mit der Implementierung erstellt.
- `Mastertabelle_Ganzzahl.txt`, `Mastertabelle_Gleitkommazahl.txt` – Master-Tabellen des Zufallsgenerators (REQ-SEM-03).

---

## 2. Präprozessierung & Datei-Validierung (Pre-Flight Pipeline)
Bevor der Lexer den Quelltext verarbeitet, durchläuft jede Eingabedatei eine strikte Validierungs-Pipeline.

**Compiler-Aufrufe:**
Kompillierung:
```bash
deutsch <Hauptprogramm.deu> [<Bibliothek1.deu> ... <BibliothekN.deu>] [--Ziel, -z <Zielordner>] [--Name, -n <Name>]
```

Hilfeabfrage:
```bash
deutsch --Hilfe
```
```bash
deutsch -h
```

Versionsabfrage:
```bash
deutsch --Version
```
```bash
deutsch -v
```

### 2.0 Kommandozeile

* REQ-CLI-01 (Reihenfolge der Dateien): Die erste übergebene Datei ist immer das Hauptprogramm. Alle weiteren Dateien sind Bibliotheken; ihre Reihenfolge auf der Kommandozeile ist nicht relevant.
* REQ-CLI-02 (Optionen): Optionen sind case-sensitiv und werden exakt in der angegebenen Schreibweise erkannt: `--Hilfe`/`-h`, `--Version`/`-v`, `--Ziel`/`-z <Zielordner>`, `--Name`/`-n <Name>`.
* REQ-CLI-03 (Hilfetext): Bei `--Hilfe`, `-h` sowie bei falschen oder fehlenden Argumenten wird folgender Text ausgegeben (Schreibweise „Kompellierung“ offen: FF-043; Exit-Code offen: FF-007):
```text
Kompillierung:
deutsch <Hauptprogramm.deu> [<Bibliothek1.deu> ... <BibliothekN.deu>]
        [--Ziel, -z <Zielordner>]
        [--Name, -n <Name>]

Das Programm und die Bibliothek müssen eine in UTF-8 codierte Textdatei sein.

Hilfeabfrage:
deutsch --Hilfe

deutsch -h


Versionsabfrage:
deutsch --Version

deutsch -v
```
* REQ-CLI-04 (Versionsausgabe): `--Version` und `-v` geben ausschließlich die Versionsnummer in der Form `x.x.x` aus.
* REQ-CLI-05 (Ausgabe): Der Kompiler erzeugt genau ein ausführbares Programm (in Version 1.0.0 keine Bibliotheken).
  * Name: standardmäßig der Dateiname des Hauptprogramms ohne Endung (`deutsch Hauptprogramm.deu Multiplikation.deu` → `Hauptprogramm`); änderbar mit `--Name`/`-n`.
  * Ort: standardmäßig das Verzeichnis, in dem der Kompiler aufgerufen wird; änderbar mit `--Ziel`/`-z`.

### 2.1 Dateiendungs-Prüfung & Modul-Reihenfolge
* REQ-FILE-01 (Endung .deu): Der Kompiler prüft, ob die Zieldatei die Dateiendung .deu besitzt. Die Groß-/Kleinschreibung der Endung ist irrelevant (`.deu`, `.DEU`, `.Deu` sind gültig).
* REQ-FILE-02 (Fallback für Fremdendungen): Besitzt eine Datei eine abweichende Endung oder keine Endung, wird geprüft, ob es sich um eine valide UTF-8-kodierte Textdatei handelt.
  * Ergebnis: Ausgabe der Warnung `[WARN] Die Datei besitzt nicht die Endung '.deu'.` (im Format von NFR-03) und Fortsetzung der Kompilierung.
* REQ-FILE-03 (Abhängigkeitsgraph): Über `Das Modul <Modulname> wird eingebunden.` bzw. `Das Modul <Modulname> wird aufgerufen.` definierte Abhängigkeiten werden über einen gerichteten Graphen (topologische Sortierung) in die korrekte Kompilierreihenfolge gebracht. Verhalten bei Zyklen: offen: FF-002.

### 2.2 Integritäts- und Codierungsprüfung

* REQ-FILE-04 (Zeichenkodierung): Dateien, die nicht im UTF-8-Format vorliegen, brechen vor der Kompilierung ab – unabhängig von ihrer Endung. UTF-16, UTF-32 und andere Kodierungen gelten als falsche Codierung. Der Kompiler beendet sich ordnungsgemäß (alle geöffneten Dateien werden geschlossen) und gibt vorher eine Meldung mit dem Dateinamen aus.
  * Fehlerausgabe: Falsche Codierung. `Es ist in '<Erkannte Codierung>' codiert und nicht in UTF-8.` (Bestimmung von `<Erkannte Codierung>`: offen: FF-006)
* REQ-FILE-05 (Mime-Type / Binärschutz): Die Binärprüfung erfolgt **vor** der UTF-8-Prüfung. Binärdateien führen zum sofortigen, sauberen Abbruch.
  * Fehlerausgabe: `Falscher Dateityp. Es ist eine '<Erkannter Dateityp Header>'.` (Erkennungsverfahren und Inhalt des Platzhalters: offen: FF-006)
* REQ-FILE-06 (Byte Order Mark): Ein UTF-8-BOM wird akzeptiert und vor der weiteren Verarbeitung übersprungen.
* REQ-FILE-07 (Nicht vorhandene und unlesbare Dateien):
  * Eine nicht existierende Datei oder ein Verzeichnis führt zu einem Fehler („Datei existiert nicht“), wenn darauf über eine Einbindung (`Das Modul ... wird eingebunden.`) zugegriffen wird; ohne Zugriff über eine Einbindung wird nur eine Warnung ausgegeben. (Sonderfall Hauptprogramm: offen: FF-005)
  * Eine unlesbare Datei wird bereits bei der Eingangsprüfung mit einem Fehler abgewiesen.
* REQ-FILE-08 (Leere Dateien): Eine leere Datei ist für sich kein Fehler. Ein Fehler entsteht erst, wenn auf eine Funktion oder Struktur verwiesen wird, die in dieser Datei existieren müsste. Allgemein gilt: Jeder Verweis auf eine nicht existierende Funktion oder Struktur ist ein Fehler. (Leeres Hauptprogramm: offen: FF-005)

### 2.3 Module und Bibliotheken

* REQ-MOD-01 (Modulname): Der Modulname entspricht dem Dateinamen ohne Endung (analog zu Python): `Multiplikation.deu` → `Das Modul Multiplikation wird eingebunden.`
* REQ-MOD-02 (Übergabepflicht): Eingebundene Bibliotheken müssen auf der Kommandozeile übergeben werden.
  * Wird eine eingebundene Bibliothek nicht übergeben, wird eine Warnung ausgegeben, dass das Modul in Zeile `<Zeilennummer>` nicht übergeben wurde.
  * Wird anschließend eine Funktion dieses Moduls verwendet, bricht die Kompilierung mit folgender Fehlermeldung ab:
    ```text
    Die Bibliothek <Bibliothekname> in Zeile <Zeilennummer> wurde für die Kompilierung nicht übergeben, und kann dadurch nicht gefunden werden.
    In Zeile <Zeilennummer> wird die Funktion <Funktionsname> von diesem Modul verwendet.
    ```
* REQ-MOD-03 (Nicht verwendete Bibliothek): Wird eine Bibliothek übergeben, aber nirgends eingebunden, gibt der Kompiler einen Hinweis aus und verfährt so, als wäre sie nicht übergeben worden.
* REQ-MOD-04 (Mehrfache Einbindung): Wird dasselbe Modul mehrfach eingebunden, stellt der Kompiler (nach dem Prinzip von Include-Guards in C/C++) unsichtbar für den Benutzer sicher, dass seine Definitionen nur einmal im Programm vorhanden sind.
* REQ-MOD-05 (Export und qualifizierter Zugriff):
  * Aus einer Bibliothek werden nur Funktionen und Strukturen exportiert, keine Variablen.
  * Exportierte Namen werden nicht in den globalen Namensraum importiert, sondern qualifiziert angesprochen: `<Modulname>.<Funktions- oder Strukturname>` (Punkt ohne Whitespace).
  * Imports sind transitiv. Bindet das Hauptprogramm `A` ein und `A` bindet `B` ein, ruft das Hauptprogramm eine Funktion aus `B` über `A.B.<Funktionsname>` auf; bindet das Hauptprogramm `B` direkt ein, über `B.<Funktionsname>`.
  * Lexikalische Unterscheidung zwischen qualifizierten Namen und Dateinamen-Token (REQ-LEX-05): offen: FF-004.
* REQ-MOD-06 (Marker und Export): Funktionen und Strukturen, die nach dem Marker `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` definiert werden, werden nicht an einbindende Programme weitergegeben. Wird die Datei als Bibliothek verwendet, wird der Code nach dem Marker nicht kompiliert (er erscheint nicht im erzeugten Programm).
* REQ-MOD-07 (Namenskollisionen):
  * Durch die Qualifizierung kollidieren Funktionen und Strukturen einer Bibliothek nicht mit gleichnamigen Variablen oder Funktionen des einbindenden Programms (z. B. `A.Flurina` und eine Funktion `Flurina` im Hauptprogramm mit gleichen Parametern).
  * Wird dieselbe Bibliothek mehrfach übergeben, meldet der Kompiler, dass sie doppelt übergeben wurde, und behandelt sie als eine; maßgeblich ist die zuerst übergebene.
  * Werden zwei Bibliotheken mit gleichem Modulnamen, aber unterschiedlichen Pfaden übergeben, bricht der Kompiler mit der Meldung ab, dass er die Namen nicht auflösen kann. (Zeitpunkt und genaue Bedingung: offen: FF-003)
* REQ-MOD-08 (Ausführung): Der Marker `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` ist optional. Nach dem Marker dürfen auch Funktions- und Strukturdefinitionen stehen. Der Top-Level-Code des Hauptprogramms (vor und nach dem Marker) wird ausgeführt. Ob Top-Level-Code von Bibliotheken ausgeführt wird: offen: FF-001.
* REQ-MOD-09 (Gesamtprogramm): Der Kompiler analysiert zuerst das Hauptprogramm (eingebundene Bibliotheken, verwendete Funktionen), danach jede Bibliothek, und erzeugt aus allen Teilen eine einzige ausführbare Binärdatei. Funktionsaufrufe werden zu Sprüngen bzw. Aufrufen innerhalb dieser Binärdatei. Einzelne Bibliotheken dürfen intern als Objektdateien vorgehalten werden (NFR-01).

---

## 3. Lexikalische Analyse & Formale Grammatik

### 3.1 Lexer-Regeln
* REQ-LEX-01 (Identifikation von Variablen/Entitäten durch Großschreibung): Ein Token wird vom Lexer nur dann als Bezeichner (Identifier) erkannt, wenn es mit einem Großbuchstaben beginnt. Klein geschriebene Wörter (z. B. ist, heißt, sagt, und, wenn) werden strikt als Schlüsselwörter, Verben oder Operatoren klassifiziert.
  * Regulärer Ausdruck: `[A-ZÄÖÜẞ][a-zäöüß0-9]*` (Widerspruch zur EBNF-Regel `identifier` und zur Antwort auf F-013: offen: FF-009)
  * Reservierte Wörter: Kein Wort aus `Synonyme.md` und keine Wortliste der EBNF (Pronomen, Artikel, Einheiten, Wertnomen, Ordinalzahlen, Schlüsselwörter) darf als Variablenname verwendet werden. Strukturfelder dürfen Wertnomen als Namen tragen (z. B. Feld `Alter`, Beispiel 30).
* REQ-LEX-01a (Satzanfang): Am Satzanfang großgeschriebene Schlüsselwörter und Artikel (`Wenn`, `Falls`, `Das`, `Der`, `Eine`, `Ein`, `Im`, `Dieses` …) werden nicht als Bezeichner erkannt. Verfahren: Es wird gezählt, wie viele Wörter vor dem Zuweisungsverb stehen. Steht mehr als ein Wort davor, handelt es sich um einen Satzanfang, und der erste Buchstabe des Satzes wird für die Analyse in einen Kleinbuchstaben umgewandelt. Ist der erste Buchstabe eines Satzes kleingeschrieben, wird eine Warnung ausgegeben (für den Kompiler irrelevant, im Deutschen aber ein Fehler). (Definition „Zuweisungsverb“ und Sätze ohne Zuweisungsverb: offen: FF-010)
* REQ-LEX-02 (Pronomen & Irrelevante Füllwörter / Whitespace):
  * Pronomen (z. B. ihr, ihren, seinen, sein, er, sie, es, sich) werden vom Lexer als eigene Token geliefert. Der Parser verwendet sie dort, wo die Grammatik sie vorschreibt, und überspringt sie überall sonst wie Whitespace. Feste Phrasen, die ein Pronomen enthalten (z. B. `merkt sich`, `rechnet es aus`, `wenn es aufgerufen wird`), haben Vorrang.
  * In der ersten vollwertigen Version wird ein „falsches“ Genus beim Pronomen (z. B. Emma sagt seinen Wert statt ihren Wert) ignoriert.
  * Ein Pronomen bezieht sich auf das Subjekt des Satzes. Steht ein Pronomen als Subjekt in der Aktion einer Wenn-Anweisung (z. B. `gibt er ihren Wert aus`, Beispiel 6), bezieht es sich auf das Subjekt der Bedingung.
  * Ausnahme Struktur-/Attributzugriff: Taucht ein Pronomen in Kombination mit einem Wort auf (z. B. `ihr Tank`), verweist es auf das gleichnamige Feld, falls die Variable eine Struktur mit diesem Feld ist; andernfalls auf die gesamte Variable (kein Zeiger im klassischen Sinne). Zusammenspiel mit den Typbeschränkungen der Wertnomen: offen: FF-011.
* REQ-LEX-02a (Whitespace innerhalb von Sätzen): Zeilenumbrüche dürfen in beliebiger Anzahl zwischen den Wörtern eines Satzes stehen. Tabulatoren innerhalb eines Satzes sowie mehrere aufeinanderfolgende Leerzeichen innerhalb eines Satzes sind Fehler. (Einrückung, Whitespace zwischen Sätzen und Zeilenanfang: offen: FF-016)
* REQ-LEX-03 (Literale):
  * Zeichenketten (Strings) werden in Anführungszeichen eingeschlossen. Zulässig sind `"..."`, `'...'`, `´...´`, `` `...` ``, `„...“` und `»...«`. Ob `'...'` mit mehr als einem Zeichen ein String oder ein Fehler ist (Konflikt mit Zeichenliteralen): offen: FF-014.
  * Zeichen (Typ Buchstabe) werden in einfache Anführungszeichen gesetzt (`'a'`, Beispiel 28).
  * Strings dürfen mehrzeilig sein. Ein Anführungszeichen innerhalb eines Strings wird am besten durch Wahl einer anderen Anführungszeichenart geschrieben; zusätzlich muss Escaping möglich sein (Escape-Zeichen und zulässige Sequenzen: offen: FF-014).
  * Ein nicht geschlossenes Anführungszeichen ist ein Fehler, der an der Position des öffnenden Anführungszeichens gemeldet wird.
  * Zahlen (Ganzzahlen und Gleitkommazahlen) werden als numerische Literale erkannt. Dezimaltrenner ist ausschließlich das Komma; es ist nur dann Dezimaltrenner, wenn unmittelbar davor und danach eine Ziffer steht. Ein Komma gefolgt von Whitespace trennt Listenelemente. Der Punkt ist kein Dezimaltrenner. (Sonderfall `1,2,4, 5`: offen: FF-012)
  * Sonderfall einfache Anführungszeichen: `'...'` dient als Block-Delimiter für Funktionskörper (siehe function_def). Die Disambiguierung erfolgt kontextsensitiv: Nach `merkt sich folgende Schritte:` beginnt zwingend ein `'...'`-Block; innerhalb eines solchen Blocks sind nur `"..."`, `´...´`, `` `...` ``, `„...“` und `»...«` als Strings erlaubt.
* REQ-LEX-04 (Statement-Terminator): Ein Punkt `.` gilt nur dann als Statement-Terminator, wenn ihm unmittelbar ein Whitespace-Zeichen (Leerzeichen, Tab, Zeilenumbruch) oder das Dateiende folgt. Andernfalls ist der Punkt Teil eines Tokens (z. B. Dateiname `Emma.txt`, qualifizierter Name `Multiplikation.Flurina`).
* REQ-LEX-05 (Dateinamen-Token): Sequenzen der Form `<Name>.<Endung>` werden als einzelnes `FILE_TOKEN` erkannt, um Kollisionen mit dem Statement-Terminator auszuschließen.
  * Eine durch einen Punkt abgetrennte Dateiendung ist Pflicht; welche Endung, ist egal.
  * Dateinamen dürfen einen Pfad enthalten. Leerzeichen im Namen oder Pfad werden mit `\` escaped.
  * Pfade werden zur Laufzeit relativ zum Arbeitsverzeichnis des Programms aufgelöst.
  * (Pfadsyntax, Großschreibung des Dateinamens: offen: FF-017; Abgrenzung zu qualifizierten Namen: offen: FF-004)
* REQ-LEX-06 (Block-Terminatoren): Innerhalb von Block-Kontexten dient der Punkt als Statement-Trenner; die letzte Anweisung eines Blocks darf den Punkt vor dem schließenden Delimiter weglassen (der Delimiter wirkt als Terminator).
* REQ-LEX-06a (Terminator-Sonderfälle):
  * Fehlt der Punkt nach der letzten Anweisung einer Datei, wird eine Warnung ausgegeben und die Anweisung trotzdem verarbeitet.
  * `!` und `?` sind keine Statement-Terminatoren.
  * Mehrere Anweisungen in einer Zeile sind erlaubt.
  * Leere Blöcke führen zu einer Warnung.
* REQ-LEX-07 (Kommentare / Anmerkungen):
  * Einzeilig: `Anmerkung: <Text>` bis zum Zeilenende.
  * Mehrzeilig: `Anmerkung: "` … `"`; für die Anführungszeichen gilt dasselbe wie bei Funktionskörpern. (Genaue Bedeutung dieser Regel: offen: FF-015)
* REQ-LEX-08 (Synonyme und Alternativen): Ein Schrägstrich in den Beispielen (z. B. `gegeben/übergeben`, `eingebunden/aufgerufen`) bezeichnet gleichwertige Alternativen, nicht den Schrägstrich als Zeichen. Die Liste der zulässigen Alternativen ist abschließend in `Synonyme.md` festgelegt; „etc“ in den Beispielen verweist auf diese Liste. (Anzahl der Alternativen je Operation und Inhalt der Liste: offen: FF-018)
* REQ-LEX-09 (Flexion): Ordinalzahlen werden in allen Flexionsformen akzeptiert (`erste`, `ersten`, `erster`, `erstes` … `zehnte`, `zehnten` …). Bezeichner werden nicht auf eine Grundform zurückgeführt (Feld `Namen` bleibt `Namen`). Genus und Kasus von Artikeln werden nicht geprüft. Plural-Subjekte (`sagen die zwei …`) sind für eine spätere Version vorgesehen (Konflikt mit Beispiel 36: offen: FF-019).
* REQ-LEX-10 (Mehrwortphrasen): Mehrwortphrasen werden im Parser als Folge von Wort-Token abgeglichen (Phrasenabgleich). `:` und `,` sind eigene Token. Für Listen sind beide Formulierungen gültig: `… eine Liste. Auf der Liste stehen die Zahlen …` (der Punkt in dieser Phrase ist kein Statement-Terminator) und `… eine Liste, auf der die Zahlen … stehen`.

### 3.2 Formale Syntax (EBNF)

Der Parser überführt den Token-Strom anhand folgender formaler Grammatik in einen Abstrakten Syntaxbaum (AST). Die Grammatik ist nicht LL(1); sie wird mit rekursivem Abstieg, Auswahl der Regel über das Verb und begrenztem Backtracking geparst. Passen mehrere Alternativen, gilt die längste vollständige Ableitung, bei Gleichstand die zuerst genannte Alternative.

Wörter in Anführungszeichen sind die Grundformen. Zulässige Synonyme stehen in `Synonyme.md`, zulässige Flexionsformen in REQ-LEX-09. Am Satzanfang dürfen Schlüsselwörter und Artikel großgeschrieben sein (REQ-LEX-01a).

```EBNF
(* ========================================================================= *)
(* DEUTSCH-KOMPILER: FORMALE SYNTAX *)
(* ========================================================================= *)

program           ::= { statement | comment } ;

(* Statement-Terminator ist ein Punkt, auf den Whitespace oder EOF folgt.
   In Blöcken darf der Punkt vor dem schließenden Delimiter entfallen.
   Mehrere einfache Anweisungen dürfen mit "und" zu einem Satz verbunden
   werden (Beispiel 35). *)
statement         ::= ( simple_statement { "und" simple_statement }
                      | control_structure ) "." ;

simple_statement  ::= module_import
                    | entry_point
                    | struct_def
                    | struct_instantiation
                    | struct_field_reassign
                    | array_def
                    | array_write
                    | function_def
                    | function_param_decl
                    | function_arith
                    | assignment
                    | calculation_stmt
                    | list_operation
                    | file_operation
                    | io_statement
                    | function_call
                    | movement_stmt
                    | return_stmt
                    | loop_control ;

(* Funktionskörper und Blöcke dürfen alle Anweisungen enthalten außer
   function_def, module_import und entry_point. function_param_decl,
   function_arith und return_stmt sind nur in Funktionskörpern zulässig. *)

comment           ::= "Anmerkung:" ( REST_OF_LINE | block_quoted_text ) ;
                      (* REQ-LEX-07, offen: FF-015 *)

(* --- 1. Basiselemente --- *)
identifier        ::= CAPITAL_LETTER { LOWER_LETTER | DIGIT } ;
                      (* REQ-LEX-01; Zeichenumfang offen: FF-009 *)
qualified_name    ::= identifier { "." identifier } ;
                      (* ohne Whitespace um den Punkt, REQ-MOD-05; offen: FF-004 *)
number_literal    ::= [ "-" ] DIGIT { DIGIT } [ "," DIGIT { DIGIT } ] ;
                      (* ohne Whitespace; 256 Bit, REQ-SYN-01 *)
number_word       ::= NUMBER_WORD ;
                      (* "zwei" usw., Beispiel 21; Umfang offen: FF-013 *)
string_literal    ::= QUOTE_OPEN { CHARACTER } QUOTE_CLOSE ;
                      (* QUOTE: " " | ' ' | ´ ´ | ` ` | „ “ | » « ; REQ-LEX-03 *)
char_literal      ::= "'" CHARACTER "'" ;
literal           ::= string_literal | char_literal | number_literal ;
field_access      ::= GENITIVE_IDENTIFIER identifier
                    | identifier "von" identifier ;
                      (* REQ-SYN-11; Genitivbildung offen: FF-031 *)
value             ::= literal | qualified_name | field_access ;
argument          ::= literal | qualified_name ;

pronoun           ::= "ihr" | "ihren" | "ihrem" | "ihres"
                    | "sein" | "seinen" | "seinem" | "seines"
                    | "er" | "sie" | "es" | "sich" ;
article           ::= "der" | "die" | "das" | "den" | "dem" | "des"
                    | "ein" | "eine" | "einen" | "einem" | "einer" ;
unit              ::= "km" | "Jahre" | "kilo" | "€" ;
value_noun        ::= "Namen" | "Wert" | "Alter" | "Größe" | "Gewicht"
                    | "Reichweite" | "Ergebnis" | "Zahl" | "Eingabe" ;
                      (* Bedeutung REQ-SYN-10, offen: FF-011 *)
ordinal           ::= "erste" | "zweite" | "dritte" | "vierte" | "fünfte"
                    | "sechste" | "siebte" | "achte" | "neunte" | "zehnte" | "elfte" | "zwölfte" ;
                      (* alle Flexionsformen, REQ-LEX-09 *)

(* --- 2. Zuweisungen, Strukturen & Arrays --- *)
assignment        ::= [ article ] identifier ( "heißt" | "ist" )
                        ( literal | identifier ) [ unit ] [ "alt" ]
                    | [ article ] identifier ( "hat" | "besitzt" )
                        "den Wert" literal
                    | [ article ] identifier "hat"
                        number_literal [ unit ] value_noun
                    | identifier "wird nun der Wert"
                        ( literal | identifier ) "übergeben"
                    | identifier "hat" pronoun "in"
                        ( identifier | string_literal ) "umbenannt"
                        (* Semantik offen: FF-033 *)
                    | list_literal "sind" identifier
                    ;

list_literal      ::= ( literal | identifier )
                        { "," ( literal | identifier ) }
                        "und" ( literal | identifier ) ;

struct_def        ::= ( "Eine" | "Ein" ) identifier "besteht aus" field_list ;
field_list        ::= [ article ] identifier
                        { "," [ "hat" ] [ article ] identifier }
                        "und" [ article ] identifier ;

struct_instantiation ::= identifier "ist" article qualified_name ","
                            field_init { "," field_init }
                            [ "und" field_init ] ;

field_init        ::= "besitzt" article identifier field_value
                    | pronoun identifier "ist" field_value
                    | "hat" article identifier "von" field_value
                    ;

field_value       ::= literal | identifier | number_literal unit ;

struct_field_reassign ::= identifier "hat" pronoun identifier
                            "in" ( literal | identifier ) "geändert" ;

(* struct_def und array_def werden unabhängig vom Artikel ("Ein"/"Eine")
   anhand des "*" unterschieden. *)
array_def         ::= ( "Ein" | "Eine" ) identifier "besteht aus"
                        number_literal "*" number_literal "Feldern"
                        [ "," "wo" array_element_kind
                          ( "hinengeschrieben" | "hineingeschrieben" )
                          "werden können" ] ;
array_element_kind ::= "Buchstaben" | "Zahlen"
                     | "Zeichenketten" | "Strings" | "Text" ;
                      (* Fehlender Zusatz: offen: FF-034 *)

array_write       ::= "Im" ordinal "Feld in der" ordinal "Zeile"
                        "vom" identifier "wird"
                        ( identifier | literal ) "hineingeschrieben" ;
                      (* Lesen/Ausgeben einzelner Felder: offen: FF-034 *)

(* --- 3. Berechnungen & Zufall --- *)
calculation_stmt  ::= identifier calc_verb argument "und" argument "zusammen"
                        [ "," "und sagt das Ergebnis" ]
                        [ "," "und" "dividiert" argument "durch" result_ref ]
                    | identifier "berechnet" calc_noun "zwischen"
                        argument "und" argument "aus"
                        [ "und merkt sich das Ergebnis" ]
                    | identifier "sagt eine zufällige Zahl zwischen"
                        number_literal "und" number_literal
                    ;

calc_verb         ::= "berechnet das Produkt" | "multipliziert"
                    | "berechnet die Summe"   | "addiert"
                    | "berechnet die Differenz" | "subtrahiert"
                    | "berechnet den Quotienten" | "dividiert" ;
calc_noun         ::= "das Produkt" | "die Summe" | "die Differenz"
                    | "den Quotienten" ;
result_ref        ::= "diese Summe" | "dieses Produkt" | "diese Differenz"
                    | "diesen Quotienten" ;
                      (* Beispiel 42 *)

(* --- 4. Ein-/Ausgabe & Dialog --- *)
io_statement      ::= identifier "gibt" [ pronoun ] value_noun "aus"
                        [ inline_condition ]
                    | identifier "sagt" [ [ pronoun ] value_noun
                                        | string_literal ]
                        [ inline_condition ]
                    | identifier ( "ruft" | "schreit" | "brüllt" )
                        [ pronoun ] value_noun [ inline_condition ]
                    | identifier ( "flüstert" | "tuschelt"
                                 | "leise sprechen" )
                        [ pronoun ] value_noun [ inline_condition ]
                    | identifier "fragt nach" article value_noun
                        [ ":" string_literal ]
                    | identifier "fragt" identifier ":" string_literal
                    | [ identifier "rechnet es aus" "," "und" ]
                        identifier "antwortet:" string_literal
                    ;

(* Nach der Bedingung einer Wenn-Anweisung (und nach "dann") darf eine
   Aktion in Inversionsstellung stehen: Verb vor Subjekt, z. B.
   "sagt Anna ihren Wert", "gibt er ihren Wert aus" (Beispiele 6, 35-39).
   Das Subjekt darf dort ein Pronomen sein (REQ-LEX-02). *)

(* --- 5. Kontrollstrukturen --- *)
control_structure ::= if_statement | while_statement ;

operand           ::= [ article ] ( value | "dies" ) ;

order_word        ::= "größer" | "älter" | "schwerer"
                    | "kleiner" | "jünger" | "leichter" ;

comparison        ::= operand order_word [ "gleich" ] [ "als" ] [ operand ] "ist"
                        (* Vergleichspartner kann fehlen, Beispiel 36 *)
                    | operand "gleich" operand "ist"
                    | operand "ungleich" operand "ist"
                    | operand "gleich groß ist wie" operand
                    | operand "den gleichen Wert wie" operand "hat"
                    | operand "und" operand "gleich groß sind"
                    | operand operand "ist"
                        (* Gleichheit, z. B. "Wenn Anna 52 ist", Beispiel 43 *)
                    ;

condition         ::= comparison { [ "," ] ( "und" | "oder" ) comparison } ;
                      (* Vorrang von "und"/"oder": offen: FF-021 *)

inline_condition  ::= "," "wenn" condition ;

if_statement      ::= ( "Wenn" | "Falls" ) condition "," [ "dann" ] if_action
                        { "," "sonst" if_action "," ( "falls" | "wenn" )
                          condition } ;
                      (* "sonst" ist nur mit nachgestellter Bedingung erlaubt *)
if_action         ::= block | single_action ;
single_action     ::= single_loop_action | loop_control ;

while_statement   ::= ( block | single_loop_action ) loop_condition ;
loop_condition    ::= "solange" "," "bis" identifier
                        ( number_literal | identifier ) "ist"
                        (* Zählschleife *)
                    | "solange" "dass" identifier "kleiner" [ "als" ]
                        ( number_literal | identifier ) "ist"
                        (* Bedingungsschleife, Beispiel 10 *)
                    | "solange" condition
                        (* Beispiele 43, 44 *)
                    ;
                      (* while vs. do-while, automatische Schrittweite:
                         offen: FF-023 *)

single_loop_action ::= assignment | calculation_stmt | io_statement
                     | list_operation | movement_stmt | function_call ;

loop_control      ::= "wird" ( "dieser Schleifendurchgang" | "diese Schleife" )
                        ( "übersprungen" | "abgebrochen" ) ;

(* Blöcke: Der Inhalt wird einem Sub-Parser übergeben. Am Anfang einer
   Anweisung bzw. als Aktion ist ein Anführungszeichenpaar ein Block,
   nach Kommunikations- und Zuweisungsverben ein String (Abschnitt 3.3). *)
block             ::= QUOTE_OPEN { statement } [ simple_statement ] QUOTE_CLOSE ;

(* --- 6. Funktionen & Module --- *)
function_def      ::= identifier "merkt sich folgende Schritte:"
                        "'" { statement } [ simple_statement ] "'" ;

(* Parameter-Namen werden mit Anführungszeichen deklariert.
   Disambiguierung zum String-Literal erfolgt kontextsensitiv. *)
function_param_decl ::= identifier "nimmt" ( number_literal | number_word )
                          "Zahlen"
                          [ "," "wobei die" ordinal "Zahl" string_literal
                            { "und die" ordinal "Zahl" string_literal }
                            "heißen" ] ;
                      (* Parameter anderer Typen: offen: FF-028 *)

parameter_ref     ::= "diese zwei Zahlen" | "diese Zahlen" ;

function_arith    ::= identifier "zählt" ( argument | parameter_ref )
                        { [ "," | "und" ] ( argument | parameter_ref ) }
                        "zusammen"
                    | identifier ( "addiert" | "subtrahiert"
                                 | "multipliziert" | "dividiert" )
                        ( argument | parameter_ref ) "und"
                        ( argument | parameter_ref ) "zusammen"
                    ;

return_stmt       ::= identifier "gibt" return_value "zurück" ;
return_value      ::= "das Ergebnis" | "das Produkt" | "die Summe"
                    | "die Differenz" | "den Quotienten"
                    | identifier | literal ;

function_call     ::= qualified_name "werden die Zahlen" argument_list
                        ( "gegeben" | "übergeben" )
                    | identifier "übergibt" qualified_name "die Zahlen"
                        argument_list "und merkt sich"
                        article value_noun "," "welches" qualified_name
                        "zurückgibt"
                    ;
argument_list     ::= argument { "," argument } "und" argument ;
                      (* ein Argument, benannte Argumente, Wortwahl bei
                         Nicht-Zahlen: offen: FF-028 *)

module_import     ::= "Das Modul" identifier "wird"
                        ( "eingebunden" | "aufgerufen" ) ;

entry_point       ::= "Dieses Programm wird nur dann ausgeführt, "
                        "wenn es aufgerufen wird" ;

(* --- 7. Listenoperationen --- *)
list_operation    ::= identifier ( "übergibt" | "kopiert" | "schenkt" )
                        identifier
                        ( "eine Liste. Auf der Liste stehen die Zahlen"
                          list_literal
                        | "eine Liste, auf der die Zahlen" list_literal
                          "stehen" )
                    | identifier ( "zeigt" | "teilt" ) identifier
                        "diese Liste"
                    | identifier "löscht die letzte Zahl der Liste"
                    | identifier "fügt der Liste" literal "hinzu"
                    | identifier "nimmt aus" pronoun "die Zahl"
                        literal "heraus"
                    | [ article ] identifier "wählt" article identifier
                        "aus"
                    ;

(* --- 8. Bewegung / Modifikation (Beispiel 9) --- *)
movement_stmt     ::= [ article ] identifier "befördert" identifier
                        "um" number_literal unit
                        [ "und verliert dabei immer" number_literal unit
                          [ value_noun ] ]
                    | [ article ] identifier "verliert" number_literal
                        unit [ value_noun ]
                    ;

(* --- 9. Dateien --- *)
file_operation    ::= FILE_TOKEN
                        ( "notiert sich:" | "schreibt sich auf:" )
                        ( string_literal | identifier )
                    | FILE_TOKEN "wird mit:" ( string_literal | identifier )
                        "überschrieben"
                    | identifier "liest" FILE_TOKEN
                        "und merkt sich was drinnen steht"
                    ;
```

### 3.3 Anführungszeichen-Konventionen und Blockbildung
Anführungszeichenarten: `"..."`, `'...'`, `´...´`, `` `...` ``, `„...“`, `»...«`.

Strings oder Blöcke (kontextabhängig)
1. Strings: Nach Kommunikationsverben (sagt, antwortet, fragt, brüllt, flüstert etc.) und nach Zuweisungsverben ist ein Anführungszeichenpaar ein String-Literal.
2. Multi-Statement-Blöcke (Verzweigungen & Schleifen): Am Anfang einer Anweisung (bzw. als Aktion einer Verzweigung) ist ein Anführungszeichenpaar ein Block. Blöcke werden zur Kompilierzeit einem Sub-Parser übergeben, der die enthaltenen Anweisungen in AST-Knoten übersetzt. Bei mehreren Anweisungen pro Verzweigung/Schleife müssen die Anweisungen in einen Block gesetzt werden, sonst werden die Anweisungen, die nicht in der Verzweigung/Schleife stehen, als unabhängig davon angesehen.
3. Verschachtelung: Verschachtelte Schleifen und Verzweigungen verwenden unterschiedliche Anführungszeichenarten; damit sind bis zu sechs Ebenen möglich. Ein String oder Block innerhalb eines Blocks darf nicht mit dem Anführungszeichen eines umschließenden Blocks begrenzt werden (sonst endet der umschließende Block). (Auswahlregel – feste Reihenfolge oder freie Wahl: offen: FF-015)
4. Parameter-Namen in Funktionsdefinitionen: Innerhalb eines Funktionskörpers (`'...'`) kennzeichnen Anführungszeichen in der Phrase `wobei die <ordinal> Zahl "X" ... heißen` den Namen des jeweiligen Parameters. Dies ist kontextsensitiv zu unterscheiden von String-Literalen (vgl. C++-Overloading).

Einfache Anführungszeichen (`'...'`) als Funktionskörper
1. Funktionsdefinitionen: Umschließen den internen Ablauf einer Funktionsdefinition in Kombination mit `merkt sich folgende Schritte:'...'.` Innerhalb dieses Blocks werden Strings, Verzweigungen und Schleifen mit `"..."`, `´...´`, `` `...` ``, `„...“` oder `»...«` geschrieben.

---

## 4. Funktionale Anforderungen & Semantik

### 4.1 Datentypen, Typinferenz & Konvertierung
* REQ-SYN-01 (Statische Typinferenz):
  * Bei Erstzuweisung erhält ein Bezeichner einen festen Typ (`int`, `double`, `str`, `zeichen` (Buchstabe), `list<T>`, `array`, `struct`).
  * Ganzzahlen und Gleitkommazahlen belegen 256 Bit. (Gleitkommaformat, Überlaufverhalten: offen: FF-013)
  * Typbestimmung gemischter Listen (Promotion zu `list<double>` vs. „Typ des ersten Elements“): offen: FF-025.
  * Ein Name darf innerhalb eines Moduls nicht gleichzeitig Funktion und Variable sein (Fehler). Funktionen und Strukturen anderer Module werden qualifiziert angesprochen (REQ-MOD-05) und kollidieren daher nicht.
  * Funktionsüberladung ist nur über die Arität erlaubt: Mehrere Funktionen dürfen denselben Namen tragen, sofern sie sich in der Anzahl der Parameter unterscheiden. Funktionen mit gleichem Namen und gleicher Parameteranzahl, die sich nur in den Parametertypen unterscheiden, sind nicht erlaubt.
  * `heißt` und `ist` sind gleichwertig; der Typ ergibt sich aus dem zugewiesenen Wert (String → `str`, Gleitkommazahl → `double`, Ganzzahl → `int`).
  * Typen von Strukturfeldern werden bei der ersten Zuweisung an das Feld festgelegt (per Backtracking über die Quelltextreihenfolge), und zwar innerhalb der Bibliothek, in der die Struktur definiert ist. Ist dort keine Typzuweisung möglich, ist der Feldtyp `str`; spätere Zuweisungen anderer Typen (z. B. aus dem Hauptprogramm) werden nach REQ-SYN-02 konvertiert.
  * Standardwerte: Buchstabe `''`, String `""`, Int `0`, Double `0,0`. (Bedeutung von `''`: offen: FF-014)
* REQ-SYN-02 (Deterministische Typkonvertierung):
  * Zahl $\rightarrow$ String: Konvertierung in Dezimaldarstellung (`2` $\rightarrow$ `"2"`); Gleitkommazahlen mit Komma (`1,25`).
  * String $\rightarrow$ Zahl: Aufsummierung der vorzeichenlosen UTF-8-Bytes (nicht Codepoints) des Strings. Bei jeder impliziten Konvertierung wird eine Warnung inkl. Zeilennummer ausgegeben: `[WARN] Zeile <N>: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe).`
  * String $\rightarrow$ Double: Der String wird zuerst nach obiger Regel in einen `int` und dieser dann in einen `double` umgewandelt.
  * Int $\rightarrow$ Double: implizit, ohne Warnung.
  * Double $\rightarrow$ Int: Runden oder Abschneiden: offen: FF-024.
  * Ganzzahl im Vergleich mit Gleitkommazahl: Die Ganzzahl wird in eine Gleitkommazahl umgewandelt.
  * Währungen: Ein Wert mit Währungssymbol (`€`) wird automatisch als `double` gespeichert (Multiplikation mit `1,0`), auch ohne Komma (`5000€` → `5000,0`). (Weitere Währungen: offen: FF-032)
  * Struktur-Fallback: Wird einer Strukturvariable mit irgendeiner Zuweisungsform ein Einzelwert zugewiesen, wird er dem ersten Feld exakt gleichen Typs zugewiesen; gibt es keines, dem ersten Feld, in das er implizit konvertiert werden kann. Es wird eine Compiler-Warnung ausgegeben. Gibt es kein solches Feld, ist das ein Fehler.
* REQ-SYN-03 (Referenzen, Deep Copy & Speicherverwaltung):
  * Deep Copy: Die Verben übergibt, kopiert, schenkt sowie Standardzuweisungen und die Übergabe von Strukturen erzeugen eine tiefe Kopie von Listen/Strukturen.
  * Referenz: Die Verben zeigt, teilt (und ihre Synonyme) erzeugen eine Referenz.
  * Verlässt eine referenzierte lokale Variable ihren Scope, erhalten die auf sie verweisenden Variablen vor Scope-Ende automatisch eine tiefe Kopie; die lokale Variable wird anschließend von der Garbage Collection freigegeben. Eine Referenz hält kein Objekt künstlich am Leben. (Referenzen bei Funktionsparametern: offen: FF-036)
  * Speicher wird automatisch über einen Garbage Collector verwaltet.
* REQ-SYN-04 (Case-Modifikation): ruft / schreit / brüllt wandelt die Ausgabe in Großbuchstaben (UPPERCASE), flüstert / tuschelt / leise sprechen in Kleinbuchstaben (lowercase) um.
  * Die Umwandlung betrifft nur die Ausgabe, nicht den gespeicherten Wert.
  * Sie ist Unicode-korrekt für Umlaute (ä ↔ Ä usw.) und locale-unabhängig; `ß` wird zu `ẞ`.
* REQ-SYN-05 (Modularisierung): Code nach `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` kann mit `int main() {...}` in C oder C++ oder mit `if __name__ == "__main__":` verglichen werden. Details: REQ-MOD-06, REQ-MOD-08.
* REQ-SYN-06 (Dateisystem): `notiert sich:` und `schreibt sich auf:` öffnen im Append-Modus, `wird mit: "..." überschrieben` im Write-Modus, `liest` im Read-Modus, jeweils UTF-8-kodiert mit automatischem Zeilenumbruch beim Schreiben.
  * Der Zeilenumbruch ist immer `\n`.
  * Werden Variablen geschrieben, werden sie zuerst in einen String konvertiert.
  * `liest` liefert den gesamten Dateiinhalt als `str`.
  * Fehler bei Dateioperationen (Datei fehlt, keine Rechte) führen zu einer Meldung auf stderr mit Zeilennummer und zum Programmabbruch mit einem Exit-Code ungleich 0.
  * Zur Laufzeit gelesene Dateien werden in UTF-8 geöffnet; ob dabei eine UTF-8-Prüfung erfolgt: offen: FF-039.
* REQ-SYN-07 (Funktionsparameter und Rückgabe):
  * Parameter-Namen werden innerhalb des Funktionsblocks mit Anführungszeichen deklariert. Erfolgt keine explizite Benennung, werden die Parameter automatisch als `Zahl1`, `Zahl2`, … benannt. Die Phrase `diese zwei Zahlen` referenziert die beiden deklarierten Parameter.
  * Eine Funktion ohne `nimmt`-Deklaration hat 0 Parameter.
  * Die Typen in einer Funktion werden wie bei Variablen im übrigen Code ermittelt und festgelegt. (Bestimmung der Parametertypen: offen: FF-028)
  * Argumente werden den Parametern nach Typen zugeordnet: Das n-te Argument eines Typs wird dem n-ten Parameter desselben Typs übergeben (Beispiel: Parametertypen `int, int, double, string, int, string`, Argumenttypen `int, int, int, double, string, string` → die drei `int`-Argumente gehen der Reihe nach an die drei `int`-Parameter, der `double` an den `double`, die beiden Strings der Reihe nach an die beiden String-Parameter). Benannte Parameter können direkt über `<Funktionsname>.<Parametername>` einen Wert erhalten. (Satzbau benannter Argumente, Typanzahl passt nicht: offen: FF-028)
  * Als Parameter ist jeder Typ zulässig, sofern er vor der Funktion deklariert und definiert wurde (eine Struktur, die erst nach der Funktion definiert wird, ist in der Funktion unbekannt → Fehler).
  * Eine Funktion hat genau einen Rückgabewert; mehrere Werte werden über eine Struktur zurückgegeben. Der Rückgabetyp ist der Typ des zurückgegebenen Werts.
  * Ein Aufruf ohne Verwendung des Rückgabewerts ist erlaubt. Wird das Ergebnis einer Funktion ohne Rückgabewert einer Variable zugewiesen, ist das ein Fehler.
  * Im Funktionskörper muss das Subjekt der Funktionsname sein, außer bei Zuweisungen an lokale Variablen.
  * (Aufruf vor der Definition, Rekursion: offen: FF-029)
* REQ-SYN-08 (Gültigkeitsbereiche): Variablen sind nur innerhalb der Funktion, Schleife oder Verzweigung gültig, in der sie definiert wurden. Funktionen und Strukturen folgen REQ-MOD-05 bis REQ-MOD-07. (Zugriff von Funktionen auf globale Variablen, Verdeckung: offen: FF-027)
* REQ-SYN-09 (Implizite Deklaration): Anweisungen, in denen das Subjekt ein Ergebnis erhält (Zuweisung, Rechnung, Eingabe, Lesen einer Datei, Auswahl, Funktionsaufruf mit „merkt sich“, Zufallszahl), deklarieren das Subjekt bei der ersten Verwendung. Bei `Lisa übergibt Flurina eine Liste …` werden sowohl `Lisa` als auch `Flurina` erzeugt (Beispiel 27). Lesender Zugriff auf eine nicht deklarierte Variable (z. B. `X sagt seinen Wert.` mit unbekanntem `X`) ist ein Fehler.
* REQ-SYN-10 (Wertnomen): Wertnomen (`Wert`, `Alter`, `Namen` …) wählen aus, was angesprochen wird:
  * Hat eine Strukturvariable ein Feld mit dem Namen des Wertnomens (z. B. `Alter`), bezieht sich das Wort auf dieses Feld.
  * Sonst bezieht sich `Alter` auf den Wert einer Zahl; ist die Variable ein Text, ein Buchstabe oder eine Struktur, bricht die Kompilierung mit einem Fehler ab.
  * `Wert` kann sich auf jeden Typ beziehen; `Name` nur auf einen Text.
  * Einordnung der übrigen Wertnomen und Zusammenspiel mit REQ-LEX-02: offen: FF-011.
* REQ-SYN-11 (Strukturen):
  * Unbekannte Felder und doppelt initialisierte Felder bei der Instanziierung sind Fehler.
  * Nicht initialisierte Felder erhalten den Standardwert ihres Typs (REQ-SYN-01) mit Warnung.
  * Ein Feld `Name` erhält, falls die Struktur es besitzt und es nicht initialisiert wird, standardmäßig den Namen der Variable. (Gilt das auch für `Namen`, Beispiel 30: offen: FF-030)
  * Feldzugriff: `<Variablenname im Genitiv> <Feldname>` (z. B. `Pauls Alter`) oder `<Feldname> von <Variablenname>`. (Genitivbildung: offen: FF-031)
  * Bei der Übergabe wird eine tiefe Kopie erstellt.
  * Verschachtelte Strukturen sind in Version 1 nicht vorgesehen.
  * `… hat sie in … umbenannt`: offen: FF-033.
* REQ-SYN-12 (Arrays):
  * Der Name des Arrays ist bei jedem Zugriff anzugeben (`Im ersten Feld in der ersten Zeile vom Spielbrett wird …`).
  * `<X> * <Y> Feldern` bedeutet X Zeilen mit je Y Feldern (Beispiel 29: `5 * 9` → `[5][9]`); `Im <m.> Feld in der <n.> Zeile` adressiert `[n-1][m-1]`.
  * Elementtyp: `Buchstaben` → `zeichen`, `Zahlen` → `int` (Beispiel 29), `Zeichenketten`/`Strings`/`Text` → `str` (Beispiel 40).
  * Ausgabe einzelner Felder über `<Name vom Array> gibt <Zeile> und <Spalte> aus` (bzw. `sagt` und Synonyme); die Übergabe einzelner Felder analog mit den passenden Verben. (Genaue Syntax, Elementtyp ohne Zusatz, Initialwerte, Bereichsprüfung, Indizes > 10: offen: FF-034)
* REQ-SYN-13 (Listen):
  * Bei `Lisa übergibt Flurina eine Liste …` werden beide Variablen erzeugt; `Flurina` erhält eine tiefe Kopie.
  * Eine leere Liste ist erlaubt (wie in Python); ihr Typ ist `list<str>`. (Schreibweise einer leeren Liste: offen: FF-035)
  * `nimmt … heraus` entfernt das erste Vorkommen. Ist der Wert nicht in der Liste, wird eine Warnung ausgegeben.
  * `löscht die letzte Zahl der Liste` auf einer leeren Liste führt zu einem Laufzeitfehler.
  * (Ausgabeformat von Listen: offen: FF-035)
* REQ-SYN-14 (Rechnungen):
  * Operanden sind Zahlen oder Bezeichner (`argument`). Die Reihenfolge ist wie geschrieben: `X subtrahiert A und B zusammen` → `A - B`, Quotient analog `A / B`.
  * Das Subjekt erhält das Ergebnis. `, und sagt das Ergebnis` gibt anschließend den Wert des Subjekts aus. `… aus und merkt sich das Ergebnis` (Beispiel 41) speichert das Ergebnis ebenfalls im Subjekt.
  * `, und dividiert <A> durch diese Summe` (Beispiel 42) dividiert A durch das Ergebnis der vorangehenden Rechnung; das Subjekt erhält das Ergebnis.
  * String-Operanden werden nach REQ-SYN-02 (UTF-8-Byte-Summe) mit Warnung umgewandelt.
  * Ganzzahl / Ganzzahl ergibt einen `double`. Wird das Ergebnis direkt ausgegeben, wird die Gleitkommazahl ausgegeben; wird es in einem `int` gespeichert, gilt die Double→Int-Regel (offen: FF-024).
  * Division durch 0: Vor jeder Division wird geprüft, ob der Divisor 0 ist; in diesem Fall bricht das Programm mit einem Fehlercode ab (Beispiele 14, 41, 42). (Divisor als Konstante 0 zur Compile-Zeit: offen: FF-042)
  * In Funktionen: `zählt … zusammen` summiert alle Werte zwischen `zählt` und `zusammen`.
  * `das Ergebnis` ist der zuletzt berechnete Wert der Funktion; wurde nichts berechnet, ist es die Summe der Parameter (kein Fehler). `das Produkt`, `die Summe`, `die Differenz`, `den Quotienten` sind der zuletzt berechnete Wert dieser Operation; wurde keiner berechnet, wird die Operation auf alle Parameter von links nach rechts angewendet (Beispiele 23, 24).
  * Bei `… und merkt sich die Zahl …, welches Flurina zurückgibt` ist das Subjekt die Zielvariable.
  * `das Ergebnis` ist außerhalb der Funktion nur verwendbar, wenn es zurückgegeben und einer Variable zugewiesen wurde.
* REQ-SYN-15 (Vergleiche):
  * `größer`, `kleiner` (und Synonyme), `größer gleich` (≥), `kleiner gleich` (≤), `gleich` (=), `ungleich` (≠).
  * `älter`, `schwerer`, `jünger`, `leichter` sind nur für Zahlen (Ganzzahlen und Gleitkommazahlen) zulässig.
  * Strings können zunächst nur auf Gleichheit geprüft werden. (`ungleich` für Strings: offen: FF-022)
  * Fehlt in einer Bedingung der Vergleichspartner (`falls Anna kleiner ist`, Beispiel 36), gilt der Vergleichspartner der vorhergehenden Bedingung derselben Wenn-Anweisung.
  * `<Operand> <Operand> ist` (z. B. `Wenn Anna 52 ist`, Beispiel 43) prüft auf Gleichheit.
* REQ-SYN-16 (Bewegung):
  * `X befördert Y um N <Einheit>` erhöht den Wert von Y um N. Ist Y ein String, wird die Zahl an den String angehängt. Zwischen `int` und `double` wird der Betrag in den Typ von Y umgewandelt (Double→Int: offen: FF-024).
  * `X verliert N <Einheit> [Wertnomen]` vermindert den Wert von X um N (Beispiel 9). (Verhalten für Strings und andere Typen: offen: FF-040)
  * `immer` hat keine eigene Bedeutung. Bei Strukturen bezeichnet das Wertnomen das gleichnamige Feld.
* REQ-SYN-17 (Einheiten): Einheiten werden geparst und im AST gespeichert, aber nicht geprüft und haben – außer Währungen (REQ-SYN-02) – keinen Einfluss auf Typ oder Ausgabe. Der Lexer trennt `€` von einer direkt vorangehenden Zahl (`5000€`).
* REQ-SYN-18 (Ein- und Ausgabe):
  * `gibt … aus` und `sagt` sind gleichwertig. `X sagt.` gibt den Wert von X aus. `X sagt "<Text>"` gibt den Text aus.
  * Jede Ausgabeanweisung endet mit einem Zeilenumbruch `\n`; Eingabeaufforderungen (`fragt nach …: "…"`) enden ohne Zeilenumbruch.
  * Gleitkommazahlen werden mit Dezimalkomma in der kürzesten exakten Darstellung ausgegeben (z. B. `1,25`, `5,0`).
  * Programmausgaben erfolgen auf stdout in UTF-8.
  * Eingabe: Der Typ einer Variable wird durch ihre erste Zuweisung festgelegt, nicht durch das Wertnomen. Wird bei einer Zahlenabfrage ein Buchstabe oder Text eingegeben, wird er nach REQ-SYN-02 umgewandelt. (Typ, wenn die Eingabe die erste Zuweisung ist; Zeile oder Wort: offen: FF-026)

### Semantik von Dialogen, Schleifen & Zufall
* REQ-SEM-01 (Dialog-Interpolation & Berechnung):
  * Bei `A fragt B: "..."` und B `antwortet: "..."` werden beide Strings im Terminal ausgegeben. B darf auch antworten, ohne gefragt worden zu sein.
  * Erkennt der Compiler im Antwort-String eine Zahl, die exakt dem Ergebnis einer zuvor erfragten Rechenoperation zwischen A (Frager) und B (Gefragter) entspricht, ersetzt er das Zahl-Literal im AST durch den dynamischen Ausdruck (es gilt immer „Frager op Gefragter“):
    * Summe: `A + B`
    * Produkt: `A * B`
    * Differenz: `A - B`
    * Quotient: `A / B`
  * Welche Rechenoperation erfragt wurde, erkennt der Parser anhand von Schlüsselwörtern; wurden mehrere Rechenoperationen durchgeführt, wird die gemeinte per Backtracking ermittelt. (Schlüsselwortliste: offen: FF-037)
  * Die Werte von A und B müssen zur Compile-Zeit nicht bekannt sein (sie dürfen aus Schleifen, Berechnungen, Eingaben usw. stammen); die Variablen selbst müssen zur Compile-Zeit bekannt sein. (Vereinbarkeit mit dem Vergleich „exakt entspricht“ zur Compile-Zeit: offen: FF-037)
  * Gleitkommazahlen werden auf die ersten 70 signifikanten Stellen verglichen; nachstehende Nullen werden ignoriert.
  * Passt keine Zahl, wird die Antwort als statischer Text ausgegeben; es wird eine Warnung wie bei anderen impliziten Typumwandlungen ausgegeben.
  * Enthält der Antwort-Satz vorab `B rechnet es aus, und antwortet:`, wird das Zwischenergebnis zusätzlich in B gespeichert: `B = A + B` bzw. `B = A * B` bzw. `B = A - B` bzw. `B = A / B` (je nach erfragter Operation).
* REQ-SEM-02 (Schleifen-Semantik):
  * Zählschleife (`solange, bis X N ist`): Bedingung `X <= N`; am Ende jedes Schleifendurchlaufs wird automatisch `X += 1` eingefügt (bei `double`: `X += 1,0`). N darf ein Literal oder ein Bezeichner sein.
  * Bedingungsschleife (`solange X kleiner N ist`): ohne automatisches Inkrement. (Bedeutung von „kleiner“ hier – `<` oder `<=`; ob die Schreibweise `das` weiter zulässig ist: offen: FF-022, FF-023)
  * Schleife mit allgemeiner Bedingung (`solange <Bedingung>`, Beispiele 43, 44). (Automatische Schrittweite, z. B. `-1` bei `größer als`: offen: FF-023)
  * Ob eine Schleife als while- oder do-while-Schleife übersetzt wird: offen: FF-023.
  * Wird die Schleifenvariable im Schleifenkörper nie verändert, wird eine Warnung ausgegeben. Bei einer erkennbaren Endlosschleife wird eine Warnung ausgegeben.
  * `wird dieser Schleifendurchgang übersprungen/abgebrochen` beendet den aktuellen Durchlauf (`continue`, Beispiel 43); `wird diese Schleife übersprungen/abgebrochen` beendet die Schleife (`break`, Beispiel 44). Nur innerhalb von Schleifen zulässig.
* REQ-SEM-03 (Zufallszahlen-Grenzen & Generator):
  * Bei der Phrase `zwischen A und B` gelten strikte (exklusive) Grenzen `(A, B)`:
    * Für Ganzzahlen (`int`): Zufallszahl im effektiven Bereich `[A+1, B-1]` (ganzzahlig).
    * Für Gleitkommazahlen (`double`): Zufallszahl im effektiven Bereich `[A+0,1, B-0,1]`.
    * Sind die Grenzen gemischt (eine Ganzzahl, eine Gleitkommazahl), gilt die Gleitkomma-Regel.
  * Compile-Fehler bei leerem effektiven Intervall:
    * Ganzzahlen: `B - A < 2` (d. h. `A+1 > B-1`).
    * Gleitkommazahlen: Grenzwert `B - A < 0,2` oder `B - A <= 0,2`: offen: FF-038.
  * Konstante Faltung (nur Ganzzahlen): Ist `B - A == 2`, so ist der einzige gültige Wert `A+1 = B-1`; der Compiler ersetzt den Ausdruck durch dieses konstante Literal (z. B. `zwischen 5 und 7` $\rightarrow$ `6`).
  * Bei Gleitkommazahlen sind Werte zwischen den beiden Grenzen möglich, sofern es in diesem Bereich eine Gleitkommazahl aus `Mastertabelle_Gleitkommazahl.txt` gibt. (Abbildungsvorschrift: offen: FF-038)
  * `X sagt eine zufällige Zahl zwischen A und B` weist X die Zufallszahl zu und gibt sie aus.
  * Bei `wählt ein <Liste> aus` wird ein zufälliges Element im Indexbereich `[0, Länge - 1]` gewählt.
  * Interner Generator: Tabellenbasiert. Die Master-Tabellen `(Index, Sprung-Index, Wert)` liegen in `Mastertabelle_Ganzzahl.txt` und `Mastertabelle_Gleitkommazahl.txt`. Die Zufallstabellen werden einmalig bei der Kompilierung erzeugt und als Arrays in das Programm eingebettet; jeder Programmstart desselben Kompilats verwendet dasselbe Array. Der Index in das Array wird vom erzeugten Programm zur Laufzeit aus der Systemzeit abgeleitet (nicht vom Kompiler). Bereichsabbildung für Ganzzahlen: `min_eff + (r_int mod (max_eff - min_eff + 1))`. Für Tests kann der Startwert über die Umgebungsvariable `DEUTSCH_ZUFALL_SEED` festgelegt werden. (Erzeugungsverfahren aus Index und Sprung-Index, Größe des eingebetteten Arrays, Ablage der Tabellen im Kompiler: offen: FF-038)
* REQ-SEM-04 (Nachgestellte Bedingung): `, wenn dies …` ist bei allen Ausgabeanweisungen zulässig; `dies` bezeichnet den Wert des Subjekts. In `X sagt …, wenn dies … ist solange, bis …` ist `solange, bis …` eine Schleife um die bedingte Ausgabe (mit Erhöhung am Ende jedes Durchlaufs), `wenn dies …` eine Bedingung vor der Ausgabe.
* REQ-SEM-05 (Verzweigungen):
  * Als einzeilige Aktion sind alle `single_loop_action`s erlaubt (insbesondere alle `io_statement`s) sowie `loop_control`.
  * `sonst` ist nur in Verbindung mit einer nachgestellten Bedingung (`…, sonst <Aktion>, falls <Bedingung>`) erlaubt; ein `sonst` ohne `falls` gibt es nicht.
  * `Falls` ist gleichwertig zu `Wenn`; `dann` nach der Bedingung ist optional.

---

## 5. Nicht-funktionale Anforderungen & Zielarchitektur
* NFR-01 (Zielarchitektur): Erzeugung nativer Binärdateien für x86-64 unter Linux über `AST $\rightarrow$ LLVM IR $\rightarrow$ LLVM-Backend/Linker`. Windows wird vorerst nicht unterstützt; für eine spätere Windows-Version ist der MSVC-Linker als einzige externe Abhängigkeit vorgesehen.
  * Der Kompiler ist ein eigenständiges Produkt: Nach seiner Installation muss auf dem Gerät nichts weiter installiert werden. Unter Linux ist der Linker `ld` das einzige externe Werkzeug. (Einbindung von LLVM: offen: FF-044)
  * Der Kompiler übersetzt die Sprache ohne Zwischenschritt über eine andere Programmiersprache in ein ausführbares Programm.
  * Bibliotheken dürfen intern als einzelne Objektdateien vorgehalten werden.
  * Ein Installationsskript passt die Umgebungsvariablen so an, dass der Kompiler mit `deutsch …` aufgerufen werden kann.
* NFR-02 (Fehlerdiagnose): Lexikalische, syntaktische und semantische Fehler liefern exakte Zeilen- und Spaltennummern. Zeilen und Spalten werden ab 1 gezählt, Spalten in Unicode-Codepoints; CRLF und LF gelten als ein Zeilenumbruch. Ein Tabulator zählt so viele Spalten wie im Standard der meisten Texteditoren (Wert: offen: FF-008).
* NFR-03 (Meldungen):
  * Format: `[FEHLER] <Datei>:<Zeile>:<Spalte>: <Text>` und `[WARN] <Datei>:<Zeile>:<Spalte>: <Text>`.
  * Fehler werden auf stderr, Warnungen auf stdout ausgegeben. (Ausgabekanal und Präfix von Hinweisen: offen: FF-007)
  * Der Parser läuft vollständig durch und sammelt alle Fehler und Warnungen; erst danach werden sie ausgegeben. Liegen nur Warnungen vor, werden diese ausgegeben und die Kompilierung wird fortgesetzt.
  * Die in dieser Spezifikation vorgegebenen Texte sind die Grundlage der Meldungen.
  * Sprache: Deutsch. Fachbegriffe, die in deutschsprachigen Fachkreisen im Alltag international verwendet werden, werden nicht eingedeutscht, alle anderen schon.
  * Alle Fehler, Warnungen und Hinweise werden mit ihrer Bedeutung in `Fehlermeldungen.md` dokumentiert.
* NFR-04 (Exit-Codes):
  * `0` = Erfolg, `1` = Kompilierfehler. Weitere Fehler werden in Fehlerfamilien gruppiert (z. B. gehören „leere Datei“ und „nicht existierende Datei“ zu derselben Familie), denen jeweils ein Block von Fehlercodes zugeordnet wird.
  * Die Fehlercodes werden gesammelt als `#define FEHLERCODENAME <Fehlercode>` in Header-Dateien geführt: positive Codes für das Programm in einer Header-Datei im Wurzelverzeichnis des Projekts, negative Codes für die Tests in einer Header-Datei im Ordner `tests`.
  * (Blockgrößen, Wertebereich 0–255 unter Linux, Exit-Code bei mehreren gesammelten Fehlern, Exit-Codes erzeugter Programme: offen: FF-007, FF-041)

---

## 6. Beispielphrasen mit deren Äquivalent in klassischen Programmiersprachen:

### Beispiel 1
```text
Flurina heißt "Flurina".
Flurina gibt ihren Namen aus.
```

```python
Flurina: str = "Flurina"
print(Flurina)
```

```cpp
#include <iostream>
#include <string>

int main() {
    std::string Flurina = "Flurina";
    std::cout << Flurina << std::endl;
    return 0;
}
```

### Beispiel 2
```text
Flurina ist 55.
Paul heißt Flurina.
Paul sagt seinen Namen.
```

```python
Flurina: int = 55
Paul: int = Flurina
print(Paul)
```

```cpp
#include <iostream>
#include <string>

int main() {
    int Flurina = 55
    int Paul = Flurina;
    std::cout << Paul << std::endl;
    return 0;
}
```

### Beispiel 3
```text
Paul heißt "Paul".
Paul ruft/schreit/brüllt/etc seinen Namen.
```

```python
Paul: str = "Paul"
print(Paul.upper())
```

```cpp
#include <iostream>
#include <string>
#include <cctype>

int main() {
    std::string Paul = "Paul";

    for (char &c : Paul) {
        c = std::toupper(static_cast<unsigned char>(c));
    }

    std::cout << Paul << std::endl;

    return 0;
}
```

### Beispiel 4
```text
Paul heißt "Paul".
Paul flüstert/tuscheln/leise sprechen/etc seinen Namen.
```

```python
Paul: str = "Paul"
print(Paul.lower())
```

```cpp
#include <iostream>
#include <string>
#include <cctype>

int main() {
    std::string Paul = "Paul";

    for (char &c : Paul) {
        c = std::tolower(static_cast<unsigned char>(c));
    }

    std::cout << Paul << std::endl;

    return 0;
}
```

### Beispiel 5
```text
Flurina ist 20.
Flurina sagt ihren Alter/Größe/Wert.
```

```python
Flurina: int = 20
print(Flurina)
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    std::cout << Flurina << std::endl;
    return 0;
}
```

### Beispiel 6
> Ableitbar über die Inversionsregel in Abschnitt 3.2 (Pronomen als Subjekt der Aktion, REQ-LEX-02).

```text
Flurina ist 20.
Wenn Flurina größer/älter/schwerer als 25 ist, gibt er ihren Wert/Alter/Größe/Gewicht aus.
```

```python
Flurina: int = 20
if Flurina > 25:
    print(Flurina)
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    if (Flurina > 25) {
        std::cout << Flurina << std::endl;
    }
    return 0;
}
```

### Beispiel 7
```text
Flurina ist -8.
Flurina sagt sein Alter/Gewicht/Größe/etc, wenn dies kleiner als 0 ist.
```

```python
Flurina: int = -8
if Flurina < 0:
    print(Flurina)
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    if (Flurina < 0) {
        std::cout << Flurina << std::endl;
    }
    return 0;
}
```

### Beispiel 8
> Offen: Übersetzung als while- oder do-while-Schleife (FF-023).

```text
Flurina ist -8.
Flurina sagt ihren Wert/ihr Alter/etc solange, bis Flurina 6 ist.
```

```python
Flurina: int = -8
while Flurina <= 6:
    print(Flurina)
    Flurina += 1
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    while (Flurina <= 6) {
        std::cout << Flurina << std::endl;
        Flurina += 1;
    }
    return 0;
}
```

### Beispiel 9
> Offen: Übersetzung als while- oder do-while-Schleife (FF-023).

```text
Flurina ist -8.
Emma hat den Wert 0.
Das Auto hat 100 km Reichweite.
Solange, bis Flurina 6 ist, "Flurina sagt ihren Wert/ihr Alter. Das Auto befördert Emma um 2 km und verliert dabei immer 2 km Reichweite.".
```

```python
Flurina: int = -8
Emma: int = 0
Auto: int = 100
while Flurina <= 6:
    print(Flurina)
    Emma += 2
    Auto -= 2
    Flurina += 1
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    int Emma = 0;
    int Auto = 100;
    while (Flurina <= 6) {
        std::cout << Flurina << std::endl;
        Emma += 2;
        Auto -= 2;
        Flurina += 1;
    }
    return 0;
}
```

### Beispiel 10
> Offen: Bedeutung von „kleiner“ in der Schleife (`<` oder `<=`) und Schreibweise „das“/„dass“ (FF-022, FF-023); Übersetzung als while/do-while (FF-023). Laut REQ-SEM-02 wird hier eine Warnung (Endlosschleife) ausgegeben.

```text
Flurina ist -8.
Flurina sagt ihren Wert/ihr Alter/etc solange, Flurina kleiner 6 ist.
```

```python
Flurina: int = -8
while Flurina < 6:
    print(Flurina)
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    while (Flurina < 6) {
        std::cout << Flurina << std::endl;
    }
    return 0;
}
```

### Beispiel 11
```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Wie alt/schwer/etc sind wir zusammen?".
Flurina antwortet: "Wir sind zusammen 45.".
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie alt sind wir zusammen?")
print(f"Wir sind zusammen {Flurina + Gelgia}.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie alt sind wir zusammen?" << std::endl;
    std::cout << "Wir sind zusammen " << (Flurina + Gelgia) << "." << std::endl;
    return 0;
}
```

### Beispiel 12
```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Wie viel äter/schwerer/etc bin ich als du?".
Flurina antwortet: "Du bist um 5 Jahre/kilo/etc als du.".
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie viel äter/schwerer/etc bin ich als du?")
print(f"Du bist um {Gelgia - Flurina} Jahre/kilo/etc als du.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie viel äter/schwerer/etc bin ich als du?" << std::endl;
    std::cout << "Du bist um " << (Gelgia - Flurina) << " Jahre/kilo/etc als du." << std::endl;
    return 0;
}
```

### Beispiel 13
```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Wie viel äter/schwerer/etc bin ich als du?".
Flurina rechnet es aus/berechnet es/etc, und antwortet: "Du bist um 5 Jahre/kilo/etc als du.".
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie viel äter/schwerer/etc bin ich als du?")
Flurina = Gelgia - Flurina
print(f"Du bist um {Flurina} Jahre/kilo/etc als du.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie viel äter/schwerer/etc bin ich als du?" << std::endl;
    Flurina = Gelgia - Flurina;
    std::cout << "Du bist um " << Flurina << " Jahre/kilo/etc als du." << std::endl;
    return 0;
}
```

### Beispiel 14
> Die Python-/C++-Äquivalente dienen der Veranschaulichung; `<ERRORCODE_FÜR_"Division durch 0">` steht für den Fehlercode nach NFR-04 (offen: FF-007).

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Um welchen Faktor bin ich äter/schwerer/etc als du?".

Flurina antwortet: "Du bist um den Faktor 1,25 älter/schwerer/etc als ich.".
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie viel äter/schwerer/etc bin ich als du?")

if Flurina != 0:
    print(f"Du bist um den Faktor {Gelgia / Flurina} älter/schwerer/etc als ich.")
else:
    return <ERRORCODE_FÜR_"Division durch 0"> # zum Kompilerspiefischen Errorcoce ändern
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie viel äter/schwerer/etc bin ich als du?" << std::endl;

    if(Flurina != 0) {
        std::cout << "Du bist um den Faktor " << Gelgia / (Flurina * 1.0) << " älter/schwerer/etc als ich." << std::endl;
    }
    else {
        return <ERRORCODE_FÜR_"Division durch 0">; // zum Kompilerspiefischen Errorcoce ändern
    }
    return 0;
}
```

### Beispiel 15
```text
Flurina ist 20.
Gelgia ist 25.
Emma berechnet das Produkt/multipliziert Flurina und Gelgia zusammen, und sagt das Ergebnis.
```

```python
Flurina: int = 20
Gelgia: int = 25
Emma: int = Flurina * Gelgia
print(Emma)
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    int Emma = Flurina * Gelgia;
    std::cout << Emma << std::endl;
    return 0;
}
```

### Beispiel 16
```text
Flurina ist 20.
Gelgia ist 25.
Emma berechnet das Produkt/multipliziert Flurina und Gelgia zusammen. Emma sagt ihren Wert/Größe/Alter/etc.
```

```python
Flurina: int = 20
Gelgia: int = 25
Emma: int = Flurina * Gelgia
print(Emma)
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    int Emma = Flurina * Gelgia;
    std::cout << Emma << std::endl;
    return 0;
}
```

### Beispiel 17
> Offen: Typ der Variable, wenn die Eingabe die erste Zuweisung ist; Lesen einer Zeile oder eines Wortes (FF-026).

```text
Flurina fragt nach einer Zahl/einem Alter/einem Gewicht/etc.
```

```python
Flurina: int = int(input())
```

```cpp
#include <iostream>

int main() {
    int Flurina;
    std::cin >> Flurina;
    return 0;
}
```

### Beispiel 18
> Offen: siehe Beispiel 17 (FF-026).

```text
Flurina fragt nach einer Eingabe/einem Namen/etc.
```

```python
Flurina: str = input()
```

```cpp
#include <iostream>
#include <string>

int main() {
    std::string Flurina;
    std::cin >> Flurina;
    return 0;
}
```

### Beispiel 19
> Offen: siehe Beispiel 17 (FF-026).

```text
Flurina fragt nach einer Eingabe/einem Namen/etc: "Kannst du mir bitte etwas sagen?".
```

```python
Flurina: str = input("Kannst du mir bitte etwas sagen?")
```

```cpp
#include <iostream>
#include <string>

int main() {
    std::string Flurina;
    std::cout << "Kannst du mir bitte etwas sagen?";
    std::cin >> Flurina;
    return 0;
}
```

### Beispiel 20
```text
Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.
Flurina ist 22.
```

```python
if __name__ == "__main__":
    Flurina: int = 22
```

### Beispiel 21
> Offen: Zahlwörter wie „zwei“ (FF-013).

```text
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen.
Flurina zählt diese zwei Zahlen zusammen.
Flurina gibt das Ergebnis zurück.'

Flurina werden die Zahlen 2 und 3 gegeben/übergeben.
```

```python
def Flurina(A: int, B: int) -> int:
    Ergebnis: int = A + B
    return Ergebnis

Flurina(2, 3)
```

```cpp
#include <iostream>

int Flurina(int A, int B) {
    int Ergebnis = A + B;
    return Ergebnis;
}

int main() {
    Flurina(2, 3);
    return 0;
}
```

### Beispiel 22
```text
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina zählt diese zwei Zahlen zusammen.
Flurina gibt das Ergebnis zurück.'

Flurina werden die Zahlen 2 und 3 gegeben/übergeben.
```

```python
def Flurina(Emma: int, Gelgia: int) -> int:
    Ergebnis: int = Emma + Gelgia
    return Ergebnis

Flurina(2, 3)
```

```cpp
#include <iostream>

int Flurina(int Emma, int Gelgia) {
    int Ergebnis = Emma + Gelgia;
    return Ergebnis;
}

int main() {
    Flurina(2, 3);
    return 0;
}
```

### Beispiel 23
```text
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina gibt das Produkt zurück.'

Flurina werden die Zahlen 2 und 3 gegeben/übergeben.
```

```python
def Flurina(Emma: int, Gelgia: int) -> int:
    return Emma * Gelgia

Flurina(2, 3)
```

```cpp
#include <iostream>

int Flurina(int Emma, int Gelgia) {
    return Emma * Gelgia;
}

int main() {
    Flurina(2, 3);
    return 0;
}
```

### Beispiel 24
> Offen: Ausführung von Top-Level-Code in Bibliotheken (FF-001); lexikalische Unterscheidung von `Multiplikation.Flurina` und Dateinamen sowie unqualifiziertes `welches Flurina zurückgibt` (FF-004).

Modul `Multiplikation`:

`Multiplikation.deu`:
```text
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina gibt das Produkt zurück.'
Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Flurina zurückgibt.
```

`Multiplikation.py`:
```python
def Flurina(Emma: int, Gelgia: int) -> int:
    return Emma * Gelgia

if __name__ == "__main__":
    Paul: int = Multiplikation.Flurina(2, 3)
```

`Hauptprogramm.deu`:
```text
Das Modul Multiplikation wird eingebunden/aufgerufen.
Emma übergibt Multiplikation.Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Multiplikation.Flurina zurückgibt.
```

`main.py`:
```python
import Multiplikation

if __name__ == "__main__":
    Emma: int = Multiplikation.Flurina(2, 3)
```


### Beispiel 25
> Offen: siehe Beispiel 24 (FF-001, FF-004).

Modul `Multiplikation`:

`Multiplikation.deu`:
```text
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina gibt das Produkt zurück.'

Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.
Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Flurina zurückgibt.
```

`Multiplikation.py`:
```python
def Flurina(Emma: int, Gelgia: int) -> int:
    return Emma * Gelgia

if __name__ == "__main__":
    Paul: int = Flurina(2, 3)
```

`Hauptprogramm.deu`:
```text
Das Modul Multiplikation wird eingebunden/aufgerufen.
Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.
Emma übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Multiplikation.Flurina zurückgibt.
```

`main.py`:
```python
import Multiplikation

if __name__ == "__main__":
    Emma: int = Multiplikation.Flurina(2, 3)
```

### Beispiel 26
```text
Emma.txt notiert sich: "Ich muss morgen Eier einkaufen gehen.".
Emma.txt wird mit: "Ich muss morgen Milch einkaufen gehen." überschrieben.
Emma.txt schreibt sich auf: "Morgen muss ich Fleisch kaufen.".
Flurina liest Emma.txt und merkt sich was drinnen steht.
```

```python
with open("Emma.txt", "a", encoding="utf-8") as Emma:
    Emma.write("Ich muss morgen Eier einkaufen gehen.\n")

with open("Emma.txt", "w", encoding="utf-8") as Emma:
    Emma.write("Ich muss morgen Milch einkaufen gehen.\n")

with open("Emma.txt", "a", encoding="utf-8") as Emma:
    Emma.write("Morgen muss ich Fleisch kaufen.\n")

with open("Emma.txt", "r", encoding="utf-8") as Emma:
    Flurina = Emma.read()
```

```cpp
#include <iostream>
#include <fstream>
#include <string>

int main() {
    // 1. Operation: Eier hinzufügen (append)
    try {
        std::ofstream Emma_out;
        Emma_out.exceptions(std::ofstream::failbit | std::ofstream::badbit);

        Emma_out.open("Emma.txt", std::ios::app);
        Emma_out << "Ich muss morgen Eier einkaufen gehen.\n";
        Emma_out.close();
        std::cout << "Operation 1 (Eier) erfolgreich.\n";
    } catch (const std::ios_base::failure& e) {
        std::cerr << "Fehler in Operation 1 (Eier): " << e.what() << '\n';
    }

    // 2. Operation: Datei überschreiben (out) mit Milch
    try {
        std::ofstream Emma_out;
        Emma_out.exceptions(std::ofstream::failbit | std::ofstream::badbit);

        Emma_out.open("Emma.txt", std::ios::out);
        Emma_out << "Ich muss morgen Milch einkaufen gehen.\n";
        Emma_out.close();
        std::cout << "Operation 2 (Milch) erfolgreich.\n";
    } catch (const std::ios_base::failure& e) {
        std::cerr << "Fehler in Operation 2 (Milch): " << e.what() << '\n';
    }

    // 3. Operation: Wieder hinzufügen (append) mit Fleisch
    try {
        std::ofstream Emma_out;
        Emma_out.exceptions(std::ofstream::failbit | std::ofstream::badbit);

        Emma_out.open("Emma.txt", std::ios::app);
        Emma_out << "Morgen muss ich Fleisch kaufen.\n";
        Emma_out.close();
        std::cout << "Operation 3 (Fleisch) erfolgreich.\n";
    } catch (const std::ios_base::failure& e) {
        std::cerr << "Fehler in Operation 3 (Fleisch): " << e.what() << '\n';
    }

    // 4. Operation: Datei lesen
    try {
        std::ifstream Emma_in;
        Emma_in.exceptions(std::ifstream::failbit | std::ifstream::badbit);
        
        Emma_in.open("Emma.txt");
        std::string Flurina((std::istreambuf_iterator<char>(Emma_in)), std::istreambuf_iterator<char>());
        Emma_in.close();
        
        std::cout << "\n--- Inhalt der Datei ---\n" << Flurina;
    } catch (const std::ios_base::failure& e) {
        std::cerr << "Fehler in Operation 4 (Lesen): " << e.what() << '\n';
    }

    return 0;
}
```

### Beispiel 27
> Offen: Typ der Liste bei gemischten Zahlen (`list<double>` nach REQ-SYN-01 alt vs. Typ des ersten Elements nach Antwort F-057) (FF-025).

```text
Lisa übergibt Flurina eine Liste. Auf der Liste stehen die Zahlen 1, 2, 3, 55, 55,8 und 4.
Flurina zeigt Emma diese Liste.
Emma löscht die letzte Zahl der Liste.
Flurina fügt der Liste 8 hinzu.
Flurina nimmt aus sich die Zahl 55 heraus.
```

```python
Lisa: list = [1.0, 2.0, 3.0, 55.0, 55.8, 4.0]
Flurina: list = Lisa.copy()
Emma: list = Flurina
Emma.pop()
Flurina.append(8)
if 55 in Flurina:
    Flurina.remove(55)
```

```cpp
#include <iostream>
#include <vector>
#include <algorithm>

int main() {
    std::vector<double> Lisa = {1.0, 2.0, 3.0, 55.0, 55.8, 4.0};
    std::vector<double> Flurina = Lisa;
    std::vector<double>& Emma = Flurina;
    
    Emma.pop_back();
    Flurina.push_back(8);
    
    auto it = std::find(Flurina.begin(), Flurina.end(), 55);
    if (it != Flurina.end()) {
        Flurina.erase(it);
    }
    return 0;
}
```

### Beispiel 28
```text
Ein Spielbrett besteht aus 3 * 3 Feldern, wo Buchstaben hinengeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird 'a' hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird 'b' hineingeschrieben.
```

```c
int main() {
    char Spielbrett[3][3];
    Spielbrett[0][0] = 'a';
    Spielbrett[1][2] = 'b';
    return 0;
}
```

Hier wurde Python nicht ausgearbeitet, weil ein solches Feld nicht in der Größe verändert werden kann, und man in Python es in der Standard Ausführung über Listen die Größe mit `.append()` verändern kann.

### Beispiel 29
```text
Ein Spielbrett besteht aus 5 * 9 Feldern, wo Zahlen hinengeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird 2 hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird 25 hineingeschrieben.
```

```cpp
int main() {
    int Spielbrett[5][9];
    Spielbrett[0][0] = 2;
    Spielbrett[1][2] = 25;
    return 0;
}
```

Hier wurde Python nicht ausgearbeitet, weil ein solches Feld nicht in der Größe verändert werden kann, und man in Python es in der Standard Ausführung über Listen die Größe mit `.append()` verändern kann.

### Beispiel 30
> Offen: Gilt die Regel „Feld `Name` erhält den Variablennamen“ auch für das Feld `Namen` (FF-030)?

```text
Eine Person besteht aus einen Namen, hat ein Alter, einen Wohnort und einen Kontostand.
Paul ist eine Person, besitzt den Wohnort "Salzburg", sein Alter ist 25 und hat einen Kontostand von 5000€.
Paul hat seinen Namen in "Chistian" geändert.
```

```python
from dataclasses import dataclass

@dataclass
class Person:
    Namen: str
    Alter: int
    Wohnort: str
    Kontostand: float

Paul = Person(Namen="Paul", Wohnort="Salzburg", Alter=25, Kontostand=5000.0)
Paul.Namen = "Chistian"
```

```cpp
#include <string>

typedef struct Person {
    std::string Namen;
    int Alter;
    std::string Wohnort;
    float Kontostand;
} Person;

int main() {
    Person Paul = Person("Paul", 25, "Salzburg", 5000.0);
    Paul.Namen = "Chistian";
    return 0;
}
``` 

### Beispiel 31
```text
Anna sagt eine zufällige Zahl zwischen 5 und 100.
```

```python
import random
Anna: int = random.randint(6, 99)
print(Anna)
```

```cpp
#include <iostream>
#include <random>

int main() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(6, 99);
    int Anna = dis(gen);
    std::cout << Anna << std::endl;
    return 0;
}
```

### Beispiel 32
```text
Anna sagt eine zufällige Zahl zwischen 5,0 und 100,0.
```

```python
Anna: int = random.uniform(5.1, 99.9)
print(Anna)
```

```cpp
#include <iostream>
#include <random>

int main() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dis(5.1, 99.9);
    double Anna = dis(gen);
    std::cout << Anna << std::endl;
    return 0;
}
```

### Beispiel 33
```text
"Äpfel", "Bananen", "Erdbeeren", "Orangen" und "Trauben" sind Obst.
Der Verkäufer wählt ein Obst aus.
```

```python
import random
Obst: list[str] = ["Äpfel", "Bananen", "Erdbeeren", "Orangen", "Trauben"]
Verkaeufer: str = random.choice(Obst)
```

```cpp
#include <iostream>
#include <vector>
#include <string>
#include <random>

int main() {
    std::vector<std::string> Obst = {"Äpfel", "Bananen", "Erdbeeren", "Orangen", "Trauben"};
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, Obst.size() - 1);
    std::string Verkaeufer = Obst[dis(gen)];
    return 0;
}
```

### Beispiel 34
> Offen: Ist `'Apfel'` (mehrere Zeichen in einfachen Anführungszeichen) ein String oder ein Fehler (FF-014)?

```text
Flurina ist 20.

Flurina wird nun der Wert "Apfel" übergeben.
```

```python
Flurina: int = 20

Flurina = 0
for c in "Apfel":
    if len(list(c.encode('utf-8'))) == 1:
        Flurina += c.encode('utf-8')[0]
    elif len(list(c.encode('utf-8'))) == 2:
        Flurina += c.encode('utf-8')[0] + c.encode('utf-8')[1]
    elif  len(list(c.encode('utf-8'))) == 3:
        Flurina += c.encode('utf-8')[0] + c.encode('utf-8')[1] + c.encode('utf-8')[2]
    else:
        Flurina += c.encode('utf-8')[0] + c.encode('utf-8')[1] + c.encode('utf-8')[2] + c.encode('utf-8')[3]
```

Hier hab ich mal nur den Python Code zur Veranschaulichung für diese Funktionalität verwendet, da es hier primär um die Veranschaulichung der Funktionalität geht anstatt um ein Äquvalent in beiden Programmiersprachen.

Die leere Zeile im Code ist für die Veranschaulichung hinzugefügt worden, damit man einfacher sieht, was zusammengehört.

### Beispiel 35
```text
Anna hat den Wert 55 und Paula hat den Wert 26.
Wenn Anna größer als Paula ist, dann sagt Anna ihren Wert.
```

```python
Anna: int = 55
Paula: int = 26
if Anna > Paula:
    print(Anna)
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Paula = 26;
    if(Anna > Paula) {
        std::cout << Anna << std::endl;
    }
    return 0;
}
```

### Beispiel 36
> Offen: Plural-Subjekt „sagen die zwei“ im letzten Satz (FF-019); Vorrang von „und“/„oder“ betrifft dieses Beispiel nicht.

```text
Anna hat den Wert 55 und Paula hat den Wert 26.
Wenn Anna größer als Paula ist, dann sagt Anna ihren Wert, sonst sagt Paula ihren Wert, falls Anna kleiner ist.
Falls Anna und Paula gleich groß sind, sagen die zwei "Wir sind gleich groß.".
```

```python
Anna: int = 55
Paula: int = 26
if Anna > Paula:
    print(Anna)
elif Anna < Paula:
    print(Paula)
if Anna == Paula:
    print(f"Wir sind gleich groß.")
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Paula = 26;
    if(Anna > Paula) {
        std::cout << Anna << std::endl;
    }
    else if(Anna < Paula) {
        std::cout << Paula << std::endl;
    }
    if(Anna == Paula) {
        std::cout << "Wir sind gleich groß." << std::endl;
    }
    return 0;
}
```

### Beispiel 37
> Offen: Vorrang von „und“/„oder“ (FF-021).

```text
Anna hat den Wert 55.
Paula hat den Wert 55.
Auto hat den Wert 26.
Bus hat den Wert 26.

Falls Anna gleich Paula ist und das Auto den gleichen Wert wie der Bus hat, dann sagt Anna "gleich".
```

```python
Anna: int = 55
Paula: int = 55
Auto: int = 26
Bus: int = 26

if Anna == Paula and Auto == Bus:
    print("gleich")
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Paula = 55;
    int Auto = 26
    int Bus =26

    if(Anna == Paula && Auto == Bus) {
        printf("gleich");
    }
    return 0;
}    
```

### Beispiel 38
```text
Anna hat den Wert 55. Bus hat den Wert 26.
Wenn Anna ungleich Bus ist, sagt Anna "ungleich".
```

```python
Anna: int = 55
Bus: int = 26

if Anna != Bus:
    print("ungleich")
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Bus =26

    if(Anna != Bus) {
        printf("ungleich");
    }
    return 0;
}    
```

### Beispiel 39
> Offen: Vorrang von „und“/„oder“ (FF-021). Der Text gibt „stimmt“ aus, die Äquivalente „gleich“ (FF-020).

```text
Anna hat den Wert 55.
Auto hat den Wert 26.
Bus besitzt den Wert 26.

Wenn Anna gleich groß ist wie der Bus, oder der Bus gleich groß ist wie das Auto, dann sagt Anna "stimmt".
```

```python
Anna: int = 55
Auto: int = 26
Bus: int = 26

if Anna == Bus or Bus == Auto:
    print("stimmt")
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Auto = 26
    int Bus =26

    if(Anna == Bus || Bus == Auto) {
        printf("stimmt");
    }
    return 0;
}    
```

### Beispiel 40
> Offen: Hier fehlt der nach REQ-SYN-12 verpflichtende Arrayname (`vom Spielbrett`) (FF-020).

```text
Ein Spielbrett besteht aus 3 * 3 Feldern, wo Zeichenketten/Strings/Text hinengeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird "Apfel" hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird "Birne" hineingeschrieben.
```

```cpp
#include <iostream>

int main() {
    std::string Spielbrett[3][3];
    Spielbrett[0][0] = "Apfel";
    Spielbrett[1][2] = "Birne";
    return 0;
}
```

### Beispiel 41
```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Um welchen Faktor bin ich äter/schwerer/etc als du?".

Flurina berechnet den Quotienten zwischen Gelgia und Flurina aus und merkt sich das Ergebnis.

Flurina antwortet: "Du bist um den Faktor 1 älter/schwerer/etc als ich.".
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie viel äter/schwerer/etc bin ich als du?")

if Flurina != 0:
    Flurina = Gelgia / (Flurina * 1.0)
else:
    return <ERRORCODE_FÜR_"Division durch 0"> # zum Kompilerspiefischen Errorcoce ändern

print(f"Du bist um den Faktor {Flurina} älter/schwerer/etc als ich.")
```

```cpp
#include <iostream>
#include <stdexcept>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie viel äter/schwerer/etc bin ich als du?" << std::endl;

    if(Flurina != 0) {
        Flurina = Gelgia / (Flurina * 1.0);
    }
    else {
        return <ERRORCODE_FÜR_"Division durch 0">; // zum Kompilerspiefischen Errorcode ändern
    }

    std::cout << "Du bist um den Faktor " << Flurina << " älter/schwerer/etc als ich." << std::endl;
    return 0;
}
```

### Beispiel 42
> Offen: Im Python-Äquivalent ist die Bedingung vertauscht (`== 0` statt `!= 0`) (FF-020).

```text
Flurina ist 20.
Gelgia ist 25.
Emma besitzt den Wert 5.

Flurina addiert Emma und Flurina zusamemn, und dividiert Gelgia durch diese Summe.
```

```python
Flurina: int = 20
Gelgia: int = 25
Emma: int = 5

if (Emma + Flurina) != 0:
    Flurina = Gelgia / ((Emma + Flurina) * 1.0)
else:
    return <ERRORCODE_FÜR_"Division durch 0"> # zum Kompilerspiefischen Errorcoce ändern

```

```cpp
#include <iostream>
#include <stdexcept>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    int Emma = 5;

    if((Emma + Flurina) != 0) {
        Flurina = Gelgia / ((Emma + Flurina) * 1.0);
    }
    else {
        return <ERRORCODE_FÜR_"Division durch 0">; // zum Kompilerspiefischen Errorcode ändern
    }
    return 0;
}
```

### Beispiel 43
> Offen: Python-Äquivalent verringert `Anna`, C++-Äquivalent nicht; while vs. do-while (FF-020, FF-023).

```text
Anna ist 55.
Paula ist 90.
"Anna sagt ihren Wert. Wenn Anna 52 ist, wird dieser Schleifendurchgang übersprungen/abgebrochen. Paula sagt ihren Wert." solange Anna größer als 50 ist.
```

```python
Anna: int = 55
Paula: int = 90
while Anna > 50:
    print(Anna)
    if Anna == 52:
        Anna -= 1
        continue
    print(Paula)
    Anna -= 1
```

```cpp
#include <iostream>
#include <stdexcept>

int main() {
    int Anna = 55;
    int Paula = 90;
    while(Anna > 50) {
        std::cout << Anna << std::endl;
        if(Anna == 52) {
            Anna--;
            continue;
        }
        std::cout << Paula << std::endl;
    }
    return 0;
}
```
Bei `abgebrochen` wird bei `... dieser Schleifendurchgang abgebrochen.` zu continue.

### Beispiel 44
> Offen: siehe Beispiel 43 (FF-020, FF-023).

```text
Anna ist 55.
Paula ist 90.
"Anna sagt ihren Wert. Wenn Anna 52 ist, wird diese Schleife übersprungen/abgebrochen. Paula sagt ihren Wert." solange Anna größer als 50 ist.
```

```python
Anna: int = 55
Paula: int = 90
while Anna > 50:
    print(Anna)
    if Anna == 52:
        break
    print(Paula)
    Anna -= 1
```

```cpp
#include <iostream>
#include <stdexcept>

int main() {
    int Anna = 55;
    int Paula = 90;
    while(Anna > 50) {
        std::cout << Anna << std::endl;
        if(Anna == 52) {
            break;
        }
        std::cout << Paula << std::endl;
    }
    return 0;
}
```
Bei `abgebrochen` wird bei `... diese Schleife abgebrochen.` zu break.

### Beispiel 45
```text
Anna hat den Wert 2.
"Anna verliert den Wert 2. Anna sagt ihren Wert.", solange Anna größer als 2 ist.
```
```cpp
#include <iostream>
#include <stdexcept>

int main() {
    int Anna = 2;
    do {
        Anna -= 2;
        std::cout << Anna << std::endl;
        Anna--;
    } while(Anna > 2);
    return 0;
}
```
Python wurde hier nicht als Äquivalent angegeben, da einde do-while Schleife in Python etwas unübersichtlich ist.