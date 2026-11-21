# Technische Projektspezifikation: Deutsch-Kompiler (Core Engine)

## 1. Einführung und Geltungsbereich

### 1.1 Versionierung und Kompatibilität

- **REQ-VER-01 (Semantische Versionierung):** Spezifikation, Sprachstandard (`.deu`) und Kompiler-Releases folgen **Semantic Versioning (`MAJOR.MINOR.PATCH`)**:
  - **MAJOR:** Breaking Changes an Grammatik (EBNF), Schlüsselwörtern, Typ-/Speichersemantik oder CLI-Flags.
  - **MINOR:** Rückwärtskompatible Erweiterungen (neue Sprachkonstrukte, zusätzliche Verben/Einheiten, neue Warnungen).
  - **PATCH:** Fehlerbehebungen, Klarstellungen in der Spezifikation und interne Optimierungen ohne Änderung der Sprache.

---

## 2. Präprozessierung & Datei-Validierung (Pre-Flight Pipeline)
Bevor der Lexer den Quelltext verarbeitet, durchläuft jede Eingabedatei eine strikte Validierungs-Pipeline.

**Compiler-Aufruf:**
Kompellierung:
```bash
deutsch <Hauptprogramm> <Bibliothek 1> <Bibliothek 2> ... <Bibliothek n-1> <Bibliothek n>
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

### 2.1 Dateiendungs-Prüfung & Modul-Reihenfolge
* REQ-FILE-01 (Endung .deu): Der Kompiler prüft, ob die Zieldatei die Dateiendung .deu besitzt.
* REQ-FILE-02 (Fallback für Fremdendungen): Besitzt eine Datei eine abweichende Endung, wird geprüft, ob es sich um eine valide UTF-8-kodierte Textdatei handelt.
  * Ergebnis: Ausgabe der Warnung `[WARN] Die Datei besitzt nicht die Endung '.deu'.` und Fortsetzung der Kompilierung.
* REQ-FILE-03 (Abhängigkeitsgraph): Über `Das Modul <Modulname> wird eingebunden.` (optional `aufgerufen`.) definierte Abhängigkeiten werden über einen gerichteten azyklischen Graphen (topologische Sortierung) in die korrekte Kompilier- und Linkreihenfolge gebracht.

### 2.2 Integritäts- und Codierungsprüfung

* REQ-FILE-04 (Zeichenkodierung): Dateien mit .deu-Endung, die nicht im UTF-8-Format vorliegen, brechen vor der Kompilierung ab.
  * Fehlerausgabe: Falsche Codierung. `Es ist in '<Erkannte Codierung>' codiert und nicht in UTF-8.`
* REQ-FILE-05 (Mime-Type / Binärschutz): Binärdateien (erkannt über Magic Bytes / Header) führen zum sofortigen Abbruch.
  * Fehlerausgabe: `Falscher Dateityp. Es ist eine '<Erkannter Dateityp Header>'.`

---

## 3. Lexikalische Analyse & Formale Grammatik

### 3.1 Lexer-Regeln
* REQ-LEX-01 (Identifikation von Variablen/Entitäten durch Großschreibung): Ein Token wird vom Lexer nur dann als Bezeichner (Identifier) erkannt, wenn es mit einem Großbuchstaben beginnt. Klein geschriebene Wörter (z. B. ist, heißt, sagt, und, wenn) werden strikt als Schlüsselwörter, Verben oder Operatoren klassifiziert.
  * Regulärer Ausdruck: `[A-ZÄÖÜẞ][a-zäöüß0-9]*`
* REQ-LEX-02 (Pronomen & Irrelevante Füllwörter / Whitespace): Pronomen (z. B. ihr, ihren, seinen, sein, er, sie, es) sowie Leerzeichen, Zeilenumbrüche und Tabulatoren zwischen Befehlen werden analog zu Whitespace in C behandelt bzw. abstrahiert. In der ersten vollwertigen Version wird ein „falsches" Genus beim Pronomen (z. B. Emma sagt seinen Wert statt ihren Wert) ignoriert.
  * Ausnahme Struktur-/Attributzugriff: Taucht ein Pronomen in Kombination mit einem Attribut oder Strukturfeld auf (z. B. `ihr Tank`), verweist es bei einer Struktur auf das entsprechende Feld (`Tank`) – oder auf die gesamte Struktur als Zeiger, falls das Feld nicht existiert –, andernfalls auf den Wert der Variable.
* REQ-LEX-03 (Literale): Zeichenketten (Strings) müssen in doppelte (`"..."`) oder einfache (`'...'`) Anführungszeichen eingeschlossen sein. Zahlen (Ganzzahlen und Gleitkommazahlen mit , als Dezimaltrenner) werden als numerische Literale erkannt.
  * Sonderfall einfache Anführungszeichen: `'...'` dient ausschließlich in zwei Kontexten: (a) als String-Literal im normalen Anweisungskontext, (b) als Block-Delimiter für Funktionskörper (siehe function_def). Die Disambiguierung erfolgt kontextsensitiv: Nach `merkt sich folgende Schritte:` beginnt zwingend ein `'...'`-Block; innerhalb eines solchen Blocks sind nur `"..."`, `´...´`, `...`, `„...“` und `»...«` als Strings erlaubt.
* REQ-LEX-04 (Statement-Terminator): Ein Punkt `.` gilt nur dann als Statement-Terminator, wenn ihm unmittelbar ein Whitespace-Zeichen (Leerzeichen, Tab, Zeilenumbruch) oder das Dateiende folgt. Andernfalls ist der Punkt Teil eines Tokens (z. B. Dateiname `Emma.txt`, Dezimaltrenner).
* REQ-LEX-05 (Dateinamen-Token): Sequenzen der Form `<Identifier>.txt` werden als einzelnes `FILE_TOKEN` erkannt, um Kollisionen mit dem Statement-Terminator auszuschließen.
* REQ-LEX-06 (Block-Terminatoren): Innerhalb von Block-Kontexten (`"..."` für Verzweigungen/Schleifen, `'...'` für Funktionskörper) dient der Punkt als Statement-Trenner; der letzte Statement eines Blocks darf den Punkt vor dem schließenden Delimiter weglassen (der Delimiter wirkt als Terminator).

### 3.2 Formale Syntax (EBNF-Kern)

Der Parser überführt den Token-Strom anhand folgender formaler Grammatik in einen Abstrakten Syntaxbaum (AST):

```EBNF
(* ========================================================================= *)
(* DEUTSCH-KOMPILER: FORMALE SYNTAX *)
(* ========================================================================= *)

program           ::= { statement } ;

(* Anmerkung: Statement-Terminator ist ein Punkt, auf den Whitespace oder EOF
   folgt. In Blockkontexten ("..." oder '...') darf der Punkt vor dem
   schließenden Delimiter entfallen. *)
statement         ::= ( module_import
                      | entry_point
                      | struct_def
                      | struct_instantiation
                      | struct_field_reassign
                      | array_def
                      | array_write
                      | function_def
                      | assignment
                      | calculation_stmt
                      | list_operation
                      | file_operation
                      | io_statement
                      | control_structure
                      | function_call
                      | movement_stmt
                      | return_stmt ) "." ;

(* --- 1. Basiselemente --- *)
identifier        ::= CAPITAL_LETTER { LETTER | DIGIT | "_" } ;
number_literal    ::= [ "-" ] DIGIT { DIGIT } [ "," DIGIT { DIGIT } ] ;
string_literal    ::= '"' { CHARACTER } '"' ;
literal           ::= string_literal | number_literal ;

pronoun           ::= "ihr" | "ihren" | "ihrem" | "ihres"
                    | "sein" | "seinen" | "seinem" | "seines"
                    | "er" | "sie" | "es" | "sich" ;
article           ::= "der" | "die" | "das" | "ein" | "eine" | "einen"
                    | "einem" | "einer" ;
unit              ::= "km" | "Jahre" | "kilo" | "€" ;
value_noun        ::= "Namen" | "Wert" | "Alter" | "Größe" | "Gewicht"
                    | "Reichweite" | "Ergebnis" | "Zahl" | "Eingabe" ;
ordinal           ::= "erste" | "zweite" | "dritte" | "vierte" | "fünfte"
                    | "sechste" | "siebte" | "achte" | "neunte" | "zehnte" ;

(* --- 2. Zuweisungen, Strukturen & Arrays --- *)
assignment        ::= [ article ] identifier ( "heißt" | "ist" )
                        ( literal | identifier ) [ unit ] [ "alt" ]
                    | [ article ] identifier "hat"
                        ( "den Wert" literal
                        | number_literal [ unit ] value_noun )
                    | identifier "wird nun der Wert"
                        ( literal | identifier ) "übergeben"
                    | identifier "hat" pronoun "in"
                        ( identifier | string_literal ) "umbenannt"
                    | list_literal "sind" identifier
                    ;

list_literal      ::= ( literal | identifier )
                        { "," ( literal | identifier ) }
                        "und" ( literal | identifier ) ;

struct_def        ::= "Eine" identifier "besteht aus" field_list ;
field_list        ::= [ article ] identifier
                        { "," [ "hat" ] [ article ] identifier }
                        "und" [ article ] identifier ;

struct_instantiation ::= identifier "ist" article identifier ","
                            field_init { "," field_init }
                            [ "und" field_init ] ;

field_init        ::= "besitzt" article identifier field_value
                    | pronoun identifier "ist" field_value
                    | "hat" article identifier "von" field_value
                    ;

field_value       ::= literal | identifier | number_literal unit ;

struct_field_reassign ::= identifier "hat" pronoun identifier
                            "in" ( literal | identifier ) "geändert" ;

array_def         ::= "Ein" identifier "besteht aus" number_literal "*"
                        number_literal "Feldern"
                        [ ", wo Buchstaben"
                          ( "hinengeschrieben" | "hineingeschrieben" )
                          "werden können" ] ;

array_write       ::= "Im" ordinal "Feld in der" ordinal "Zeile wird"
                        ( identifier | literal ) "hineingeschrieben" ;

(* --- 3. Berechnungen & Zufall --- *)
calculation_stmt  ::= identifier ( "berechnet das Produkt" | "multipliziert" )
                        identifier "und" identifier "zusammen"
                        [ "," "und sagt das Ergebnis" ]
                    | identifier ( "berechnet die Summe" | "addiert" )
                        identifier "und" identifier "zusammen"
                        [ "," "und sagt das Ergebnis" ]
                    | identifier ( "berechnet die Differenz" | "subtrahiert" )
                        identifier "und" identifier "zusammen"
                        [ "," "und sagt das Ergebnis" ]
                    | identifier ( "berechnet den Quotienten" | "dividiert" )
                        identifier "und" identifier "zusammen"
                        [ "," "und sagt das Ergebnis" ]
                    | identifier "sagt eine zufällige Zahl zwischen"
                        number_literal "und" number_literal
                    ;

(* --- 4. Ein-/Ausgabe & Dialog --- *)
io_statement      ::= identifier "gibt" [ pronoun ] value_noun "aus"
                    | identifier "sagt" [ pronoun ] [ value_noun ]
                        [ inline_condition ]
                    | identifier ( "ruft" | "schreit" | "brüllt" )
                        [ pronoun ] value_noun
                    | identifier ( "flüstert" | "tuschelt"
                                 | "leise sprechen" )
                        [ pronoun ] value_noun
                    | identifier "fragt nach" article
                        ( "Zahl" | "Eingabe" | value_noun )
                        [ ":" string_literal ]
                    | identifier "fragt" identifier ":" string_literal
                    | [ identifier "rechnet es aus" "," "und" ]
                        identifier "antwortet:" string_literal
                    ;

(* --- 5. Kontrollstrukturen --- *)
comparator        ::= ( "größer" | "älter" | "schwerer"
                      | "kleiner" | "jünger" | "leichter" ) [ "als" ] ;
condition         ::= ( identifier | "dies" ) comparator
                        ( number_literal | identifier ) [ "ist" ] ;
inline_condition  ::= "," "wenn" condition ;

control_structure ::= if_statement | while_statement ;

if_statement      ::= "Wenn" condition ","
                        ( "gibt" identifier [ pronoun ] value_noun "aus"
                        | '"' { statement } '"' ) ;

while_statement   ::= ( '"' { statement } '"' | single_loop_action )
                        ( "solange, bis" identifier number_literal "ist"
                        | "solange das" identifier "kleiner"
                          number_literal "ist" ) ;

single_loop_action ::= assignment | calculation_stmt | io_statement
                     | list_operation | movement_stmt ;

(* --- 6. Funktionen & Module --- *)
function_def      ::= identifier "merkt sich folgende Schritte:"
                        "'" function_body "'" ;
function_body     ::= { function_stmt } ;
function_stmt     ::= function_param_decl
                    | function_arith
                    | return_stmt
                    | assignment
                    | io_statement
                    ;

(* Parameter-Namen werden mit doppelten Anführungsstrichen deklariert.
   Disambiguierung zum String-Literal erfolgt kontextsensitiv. *)
function_param_decl ::= identifier "nimmt" number_literal "Zahlen"
                        [ "," "wobei die" ordinal "Zahl" string_literal
                          { "und die" ordinal "Zahl" string_literal }
                          "heißen" ] ;

parameter_ref     ::= "diese zwei Zahlen" | "diese Zahlen" ;

function_arith    ::= identifier ( "zählt" | "addiert" )
                        ( argument | parameter_ref ) "und"
                        ( argument | parameter_ref ) "zusammen"
                    | identifier ( "subtrahiert" )
                        ( argument | parameter_ref ) "und"
                        ( argument | parameter_ref ) "zusammen"
                    | identifier ( "multipliziert" )
                        ( argument | parameter_ref ) "und"
                        ( argument | parameter_ref ) "zusammen"
                    | identifier ( "dividiert" )
                        ( argument | parameter_ref ) "und"
                        ( argument | parameter_ref ) "zusammen"
                    ;

return_stmt       ::= identifier "gibt" return_value "zurück" ;
return_value      ::= "das Ergebnis" | "das Produkt" | "die Summe"
                    | "die Differenz" | "den Quotienten"
                    | identifier | literal ;

function_call     ::= identifier "werden die Zahlen" argument "und"
                        argument ( "gegeben" | "übergeben" )
                    | identifier "übergibt" identifier "die Zahlen"
                        argument "und" argument "und merkt sich"
                        article value_noun "," "welches" identifier
                        "zurückgibt"
                    ;

argument          ::= number_literal | identifier ;

module_import     ::= "Das Modul" identifier "wird eingebunden"
                        [ "/aufgerufen" ] ;

entry_point       ::= "Dieses Programm wird nur dann ausgeführt, "
                        "wenn es aufgerufen wird" ;

(* --- 7. Listenoperationen --- *)
list_operation    ::= identifier "übergibt" identifier
                        "eine Liste. Auf der Liste stehen die Zahlen"
                        list_literal
                    | identifier "zeigt" identifier "diese Liste"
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
                        string_literal
                    | FILE_TOKEN "wird mit:" string_literal
                        "überschrieben"
                    | identifier "liest" FILE_TOKEN
                        "und merkt sich was drinnen steht"
                    ;
```

### 3.3 Anführungszeichen-Konventionen und Blockbildung
Doppelte Anführungszeichen (`"..."`)
1. Dialog, Strings und I/O: Textliterale, Fragen, Antworten oder Ausgaben im Zusammenhang mit Kommunikationsverben (sagt, antwortet, fragt, brüllt, flüstert etc.).
2. Multi-Statement-Blöcke (Verzweigungen & Schleifen): Kapseln mehrere Anweisungen in Kontrollstrukturen (z. B. `solange, bis ...`) und werden zur Kompilierzeit einem Sub-Parser übergeben, der die enthaltenen Anweisungen in AST-Knoten übersetzt. Bei mehreren Anweisungen pro Verzweigung/Schleife müssen die Anweisungen in doppelte Anführungszeichen gesetzt werden, sonst werden die Anweisungen, die nicht in der Verzweigung/Schleife stehen, als unabhängig davon angesehen.
3. Parameter-Namen in Funktionsdefinitionen: Innerhalb eines Funktionskörpers (`'...'`) kennzeichnen doppelte Anführungsstriche in der Phrase `wobei die <ordinal> Zahl "X" ... heißen` den Namen des jeweiligen Parameters. Dies ist kontextsensitiv zu unterscheiden von String-Literalen (vgl. C++-Overloading).
4. Innerhalb eines `"..."`-Blocks werden String-Literale mit einfachen Anführungszeichen `'...'` geschrieben, um die Blockgrenzen nicht zu verletzen.

Einfache Anführungszeichen (`'...'`)
1. Funktionsdefinitionen: Umschließen ausschließlich den internen Ablauf einer Funktionsdefinition in Kombination mit `merkt sich folgende Schritte:'...'.` Innerhalb dieses Blocks sind String-Literale mit doppelten Anführungszeichen `"..."` zu schreiben.

---

## 4. Funktionale Anforderungen & Semantik

### 4.1 Datentypen, Typinferenz & Konvertierung
* REQ-SYN-01 (Statische Typinferenz):
  * Bei Erstzuweisung erhält ein Bezeichner einen festen Typ (`int`, `double`, `str`, `list<T>`, `array`, `struct`).
  * Gemischte numerische Listen (z. B. 1, 2, 55,8) werden automatisch zum kleinsten gemeinsamen Typ (`list<double>`) promoviert.
  * Funktionsnamen besitzen einen eigenen Namensraum und dürfen nicht als Variablen überschrieben werden.
  * Funktionsüberladung ist erlaubt (analog zu C++): Mehrere Funktionen dürfen denselben Namen tragen, sofern sie sich in Arität und/oder Parametertypen unterscheiden. Die Auflösung erfolgt zur Compile-Zeit anhand der Argumentanzahl und -typen.
* REQ-SYN-02 (Deterministische Typkonvertierung):
  * Zahl $\rightarrow$ String: Konvertierung in Dezimaldarstellung (`2` $\rightarrow$ `"2"`).
  * String $\rightarrow$ Zahl: Aufsummierung der vorzeichenlosen UTF-8-Bytes (nicht Codepoints) des Strings. Bei jeder impliziten Konvertierung wird eine Warnung inkl. Zeilennummer ausgegeben: `[WARN] Zeile <N>: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe).`
  * Struktur-Fallback: Wird einer Struktur ein Einzelwert zugewiesen, wird er dem ersten kompatiblen Feld zugewiesen und eine Compiler-Warnung ausgegeben.
* REQ-SYN-03 (Referenzen, Deep Copy & Speicherverwaltung):
  * Deep Copy: Verben wie übergibt, kopiert, schenkt erzeugen eine tiefe Kopie von Listen/Strukturen.
  * Referenz: Verben wie zeigt, teilt erzeugen eine Referenz. Verlässt eine referenzierte lokale Variable ihren Scope, wandelt der Kompiler sie vor Scope-Ende automatisch in eine tiefe Kopie um.
  * Speicher wird automatisch verwaltet (RAII / Garbage Collection).
* REQ-SYN-04 (Case-Modifikation): ruft / schreit / brüllt wandelt die Ausgabe in Großbuchstaben (UPPERCASE), flüstert / tuschelt / leise sprechen in Kleinbuchstaben (lowercase) um.
* REQ-SYN-05 (Modularisierung): Code nach `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` kann mit `int main() {...}` in C oder C++ oder mit `if __name__ == "__main__":` verglichen werden.
* REQ-SYN-06 (Dateisystem): `notiert sich:` und `schreibt sich auf:` öffnen im Append-Modus, `wird mit: "..." überschrieben` im Write-Modus, `liest` im Read-Modus, jeweils UTF-8-kodiert mit automatischem Zeilenumbruch beim Schreiben.
* REQ-SYN-07 (Funktionsparameter): Parameter-Namen werden innerhalb des Funktionsblocks mit doppelten Anführungsstrichen deklariert. Erfolgt keine explizite Benennung, werden die Parameter automatisch als `Zahl1`, `Zahl2`, … benannt. Die Phrase `diese zwei Zahlen` referenziert die beiden deklarierten Parameter.

### Semantik von Dialogen, Schleifen & Zufall
* REQ-SEM-01 (Dialog-Interpolation & Berechnung):
  * Bei `A fragt B: "..."` und B `antwortet: "..."` werden beide Strings im Terminal ausgegeben.
  * Erkennt der Compiler im Antwort-String eine Zahl, die exakt dem Ergebnis einer zuvor erfragten Rechenoperation zwischen A (Frager) und B (Gefragter) entspricht, ersetzt er das Zahl-Literal im AST durch den dynamischen Ausdruck:
    * Summe: `A + B`
    * Produkt: `A * B`
    * Differenz: `A - B`
    * Quotient: `A / B`
  * Enthält der Antwort-Satz vorab `B rechnet es aus, und antwortet:`, wird das Zwischenergebnis zusätzlich in B gespeichert: `B = A + B` bzw. `B = A * B` bzw. `B = A - B` bzw. `B = A / B` (je nach erfragter Operation).
* REQ-SEM-02 (Schleifen-Semantik):
  * Zählschleife (`solange, bis X N ist`): Wird als `while (X <= N)` übersetzt und fügt am Ende jedes Schleifendurchlaufs automatisch `X += 1` ein.
  * Bedingungsschleife (`solange das X kleiner N ist`): Wird als `while (X <= N)` ohne automatisches Inkrement übersetzt. Ist keine Modifikation von `X` im Schleifenkörper definiert, entsteht bewusst eine Endlosschleife (siehe Beispiel 10).
* REQ-SEM-03 (Zufallszahlen-Grenzen & Generator):
  * Bei der Phrase `zwischen A und B` gelten strikte (exklusive) Grenzen `(A, B)`:
    * Für Ganzzahlen (`int`): Zufallszahl im effektiven Bereich `[A+1, B-1]` (ganzzahlig).
    * Für Gleitkommazahlen (`double`): Zufallszahl im effektiven Bereich `[A+0.1, B-0.1]`.
  * Compile-Fehler, wenn:
    * `B - A < 2` (d. h. `A+1 > B-1`, leeres effektives Intervall) bei Ganzzahlen.
    * `B - A < 0.2` (d. h. `A+0.1 > B-0.1`, leeres effektives Intervall) bei Ganzzahlen.
  * Konstante Faltung:
    * Ist `B - A == 2`, so ist der einzige gültige Wert `A+1 = B-1`; der Compiler ersetzt den Ausdruck durch dieses konstante Literal (z. B. `zwischen 5 und 7` $\rightarrow$ `6`) bei Ganzzahlen.
    * Bei Gleitkommerzahlen können Zahlen zwischen den zwei Zahlen liegen, sofern es in diesem Bereich eine Gleitkommazahl in `Mastertabelle_Gleitkommazahl.txt` liegt.
  * Bei `wählt ein <Liste> aus` wird ein zufälliges Element im Indexbereich `[0, Länge - 1]` gewählt.
  * Interner Generator: Tabellenbasiert (Master-Tabelle `(Index, Sprung-Index, Wert)`, bei Programmstart über Systemzeit in eine `int`- und eine `double`-Tabelle überführt). Bereichsabbildung für Ganzzahlen: `min_eff + (r_int mod (max_eff - min_eff + 1))`. (Detail-Spezifikation der Master-Tabelle folgt in einem separaten Dokument.)

---

## 5. Nicht-funktionale Anforderungen & Zielarchitektur
* NFR-01 (Zielarchitektur): Erzeugung nativer Binärdateien für x86-64 unter Linux über `AST $\rightarrow$ LLVM IR $\rightarrow$ LLVM-Backend/Linker`.
* NFR-02 (Fehlerdiagnose): Lexikalische, syntaktische und semantische Fehler liefern exakte Zeilen- und Spaltennummern.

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
```text
Flurina ist -8.
Emma hat den Wert 0.
Das Auto hat 100 km Reichweite.
"Flurina sagt ihren Wert/ihr Alter. Das Auto befördert Emma um 2 km und verliert dabei immer 2 km Reichweite." solange, bis Flurina 6 ist.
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
```text
Flurina ist -8.
Flurina sagt ihren Wert/ihr Alter/etc solange das Flurina kleiner 6 ist.
```

```python
Flurina: int = -8
while Flurina <= 6:
    print(Flurina)
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    while (Flurina <= 6) {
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
```text
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen.
Flurina zählt diese zwei Zahlen zusammen.
Flurina gibt das Ergebnis zurück.'

Flurina werden die Zahlen 2 und 3 gegeben/übergeben.
```

```python
def Flurina(a: int, b: int) -> int:
    Ergebnis: int = a + b
    return Ergebnis

Flurina(2, 3)
```

```cpp
#include <iostream>

int Flurina(int a, int b) {
    int Ergebnis = a + b;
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
Emma übergibt Multiplikation.Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Flurina zurückgibt.
```

`main.py`:
```python
import Multiplikation

if __name__ == "__main__":
    Emma: int = Multiplikation.Flurina(2, 3)
```


### Beispiel 25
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
Emma übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Flurina zurückgibt.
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
```text
Lisa übergibt Flurina eine Liste. Auf der Liste stehen die Zahlen 1, 2, 3, 55, 55,8 und 4.
Flurina zeigt Emma diese Liste.
Emma löscht die letzte Zahl der Liste.
Flurina fügt der Liste 8 hinzu.
Flurina nimmt aus sich die Zahl 55 heraus.
```

```python
Lisa: list = [1, 2, 3, 55, 55.8, 4]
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
    std::vector<double> Lisa = {1, 2, 3, 55, 55.8, 4};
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

```c
int main() {
    int Spielbrett[5][9];
    Spielbrett[0][0] = 2;
    Spielbrett[1][2] = 25;
    return 0;
}
```

Hier wurde Python nicht ausgearbeitet, weil ein solches Feld nicht in der Größe verändert werden kann, und man in Python es in der Standard Ausführung über Listen die Größe mit `.append()` verändern kann.

### Beispiel 30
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
```text
Flurina ist 20.

Flurina wird nun der Wert 'Apfel' übergeben.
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
    print("gleich")
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Auto = 26
    int Bus =26

    if(Anna == Bus || Bus == Auto) {
        printf("gleich");
    }
    return 0;
}    
```

### Beispiel 40
```text
Ein Spielbrett besteht aus 3 * 3 Feldern, wo Zeichenketten/Strings/Text hinengeschrieben werden können.
Im ersten Feld in der ersten Zeile wird "Apfel" hineingeschrieben.
Im dritten Feld in der zweiten Zeile wird "Birne" hineingeschrieben.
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

Flurina berechnet den Qutienten zwischen Gelgia und Flurina aus und merkt sich das Ergebnis.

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

if (Emma + Flurina) == 0:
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
    return 0
}
```
Bei `abgebrochen` wird bei `... dieser Schleifendurchgang abgebrochen.` zu continue.

### Beispiel 44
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
    return 0
}
```
Bei `abgebrochen` wird bei `... diese Schleife abgebrochen.` zu break.