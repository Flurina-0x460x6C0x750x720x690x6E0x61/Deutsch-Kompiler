/**
 * ============================================================================
 *  Datei:        src/parser/Parser.cpp
 *  Komponente:   parser
 *  Namespace:    deutsch::parser
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung des rekursiven Abstiegs-Parsers aus Parser.hpp. Diese
 *  Datei beschreibt für jede EBNF-Produktion, wie sie erkannt wird, welche
 *  AST-Knoten entstehen und welche Mehrdeutigkeiten zu beachten sind.
 *
 * ============================================================================
 *  1. Interner Zustand
 * ============================================================================
 *  - Tokenpuffer (vollständig gelexte Tokenliste der Datei bzw. des Blocks)
 *    mit Lesezeiger; Rücksetzpunkte = gespeicherte Indizes (siehe
 *    Phrasenabgleich).
 *  - Kontext-Stapel: {OBERSTE_EBENE, ANWEISUNGSBLOCK, FUNKTIONSKOERPER}.
 *    Bestimmt, welche Anweisungen erlaubt sind (F-038) und wie Zitate zu
 *    deuten sind (Spez. 3.3).
 *  - Referenz auf DiagnoseSammler, Fehlerzähler, Optionen.
 *  - „Satzanfang“-Flag: Erstes Token einer Anweisung darf großgeschriebene
 *    Schlüsselwörter enthalten (F-014).
 *
 * ============================================================================
 *  2. Tokenklassifikation im Parser (F-014, F-016)
 * ============================================================================
 *  Der Lexer liefert neutrale Wort-Token (WORT_GROSS / WORT_KLEIN) mit
 *  Wortschatz-Klassifikation als Zusatzinformation. Der Parser entscheidet
 *  kontextabhängig:
 *   - Erwartet eine Regel eine Phrase (z. B. „berechnet das Produkt“), wird
 *     das Wort gegen die Phrase verglichen – am Satzanfang
 *     großschreibungs-unabhängig für das erste Wort („Wenn“/„wenn“,
 *     „Das“/„das“).
 *   - Erwartet eine Regel einen Bezeichner, wird jedes WORT_GROSS
 *     akzeptiert, das an dieser Stelle NICHT Beginn einer erwarteten
 *     Phrase ist. Reservierte Wörter (Wortschatz) als Bezeichner →
 *     Warnung oder Fehler je nach Entscheidung zu F-014/F-015.
 *   - Pronomen (F-016): Sie werden als Token geliefert. Steht ein Pronomen
 *     an einer Stelle, an der die Regel keines erwartet, wird es
 *     übersprungen (Whitespace-Semantik, REQ-LEX-02) und als
 *     PronomenInfo am nächsten Knoten vermerkt (für Attributzugriff).
 *     Ausnahme: Pronomen als Teil fester Phrasen („merkt sich“, „rechnet es
 *     aus“, „wenn es aufgerufen wird“, „notiert sich“) – der
 *     Phrasenabgleich hat Vorrang vor dem Überspringen.
 *   - Pronomen + Bezeichner („ihr Tank“, „sein Alter“) → FeldZugriff-
 *     Kandidat; Pronomen + Wertnomen („ihren Wert“) → Wertnomen mit
 *     Pronomen; ob „Alter“ Feld oder Wertnomen ist, entscheidet die
 *     Semantik (F-015).
 *
 * ============================================================================
 *  3. Anweisungsebene
 * ============================================================================
 *  parseProgramm:
 *   Wiederhole bis DATEIENDE: parseAnweisung; danach Terminator erwarten.
 *   Einstiegspunkt-Index im Programm-Knoten merken (F-006/F-069; mehrfacher
 *   Marker → Fehler gemäß Vorschlag, endgültig nach Klärung).
 *
 *  parseAnweisung – Dispatch nach dem ersten Token:
 *   - Phrase „Das Modul“ → module_import
 *   - Phrase „Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen
 *     wird“ → entry_point (Komma ist eigenes Token; beliebiger Whitespace;
 *     F-023, F-069)
 *   - „Eine“ / „Ein“ + Bezeichner + „besteht aus“ →
 *       Lookahead: folgt Zahl „*“ Zahl → array_def, sonst struct_def
 *       (F-040: „Ein“ auch für Strukturen zulassen, sobald geklärt; streng
 *       nach EBNF: „Eine“ = Struktur, „Ein“ = Array)
 *   - „Im“ + Ordinal → array_write
 *   - „Wenn“ (bzw. „Falls“, F-030 nur im erweiterten Modus) → if_statement
 *   - ZITAT_DOPPELT am Satzanfang → Block, danach MUSS eine
 *     Schleifenbedingung folgen (while_statement); sonst Fehler „Block ohne
 *     Schleife“ (F-021). Im Kontext ANWEISUNGSBLOCK ist ein "..." am
 *     Satzanfang unmöglich (würde den äußeren Block beenden) – der Lexer
 *     hat das bereits getrennt.
 *   - DATEINAME → file_operation (Schreiben)
 *   - Liste aus Literalen/Bezeichnern gefolgt von „sind“ → assignment
 *     (list_literal „sind“ identifier); Erkennung: erstes Element, dann
 *     KOMMA oder „und“ statt eines Verbs. Sind alle Elemente bekannte
 *     Variablen, ist es dagegen eine Zuweisung mit Plural-Subjekt
 *     („Anna und Paula sind 5.“, FF-099); die Entscheidung braucht die
 *     Symboltabelle und fällt daher erst in der Semantik.
 *   - Plural-Subjekt („die zwei“, „beide“, „X und Y“) + Verb im Plural →
 *     bei allen Anweisungen zulässig (FF-099); Anweisung wird einmal
 *     ausgeführt, ein Ergebnis erhalten alle Subjekte.
 *   - optionaler Artikel + Bezeichner → Dispatch über das Verb (Abschnitt 4)
 *   - Pronomen als Subjekt (z. B. „er“) → nur im if-Einzelaktionskontext
 *     (F-031), sonst Fehler.
 *   - sonst: Fehler „Anweisung nicht erkannt“ + Fehlererholung.
 *
 *  Nach jeder Anweisung (außer Blockanweisung ohne Terminator am Blockende,
 *  REQ-LEX-06): TERMINATOR erwarten. Fehlt er am Dateiende → je nach Option
 *  Warnung (F-026). Optional (F-033, erweitert): „und“ + Bezeichner +
 *  Verb → weitere Anweisung im selben Satz.
 *
 * ============================================================================
 *  4. Dispatch über das Verb (Bezeichner an erster Stelle)
 * ============================================================================
 *  Nach dem Subjekt wird das nächste Wort betrachtet; bei mehreren
 *  Alternativen mit gleichem Verb werden sie in der angegebenen Reihenfolge
 *  mit Rücksetzpunkt versucht (geordnete Alternativen, F-035). Gewinnt die
 *  längste vollständig erkannte Alternative; bei Gleichstand die zuerst
 *  genannte. Bei Scheitern aller Alternativen wird der Fehler der
 *  Alternative gemeldet, die am weitesten im Tokenstrom kam („weitester
 *  Fehler“-Heuristik – liefert die verständlichste Meldung).
 *
 *   „heißt“ / „ist“:
 *     1. struct_instantiation: „ist“ + Artikel + Bezeichner + KOMMA +
 *        field_init ... (nur „ist“)
 *     2. assignment: (Literal | Bezeichner | unquotiertes Wort) [Einheit]
 *        [„alt“]. Unquotiertes großgeschriebenes Wort → UnquotiertesWort
 *        (F-036). Einfache Zitate '...' als String nur in OBERSTE_EBENE und
 *        ANWEISUNGSBLOCK (Spez. 3.3), doppelte nur in OBERSTE_EBENE und
 *        FUNKTIONSKOERPER.
 *   „hat“:
 *     1. „hat den Wert“ Literal → Zuweisung (HAT_DEN_WERT)
 *     2. „hat“ Zahl [Einheit] Wertnomen → Zuweisung (HAT_MENGE)
 *     3. „hat“ Pronomen Bezeichner „in“ Wert „geändert“ → FeldAenderung
 *     4. „hat“ Pronomen „in“ (Bezeichner|String) „umbenannt“ → Umbenennung
 *        (F-055)
 *     Unterscheidung 3/4: nach dem Pronomen folgt „in“ (4) oder ein
 *     Bezeichner (3). Achtung Wertnomen-Kollision: „hat seinen Namen in X
 *     geändert“ (Bsp. 30) – „Namen“ ist Wertnomen UND Feldname (F-015);
 *     Parser erzeugt FeldAenderung mit Feldname „Namen“.
 *   „besitzt“ (F-034, erweitert): „besitzt den Wert“ → wie „hat den Wert“.
 *   „wird nun der Wert“ → Zuweisung (WIRD_NUN_UEBERGEBEN), Abschluss
 *     „übergeben“.
 *   „werden die Zahlen“ → function_call (Variante 1), Abschluss „gegeben“
 *     oder „übergeben“ (F-027).
 *   „übergibt“:
 *     1. Bezeichner „die Zahlen“ Argument „und“ Argument „und merkt sich“
 *        Artikel Wertnomen KOMMA „welches“ Bezeichner „zurückgibt“ →
 *        AufrufAnweisung mit Ziel = Subjekt (F-052). Prüfen, dass der
 *        Bezeichner nach „welches“ dem Funktionsnamen entspricht (sonst
 *        Fehler).
 *     2. Bezeichner „eine Liste“ TERMINATOR „Auf der Liste stehen die
 *        Zahlen“ list_literal → ListeUebergeben. Sonderfall F-023: Der
 *        Terminator innerhalb der Phrase wird hier ausnahmsweise
 *        konsumiert; die Anweisung umfasst zwei Sätze.
 *     3. Bezeichner(Funktion) Argument → Aufruf mit einem Argument,
 *        Subjekt ist nur der Übergebende, Ergebnis verworfen
 *        („Emma übergibt Flurina "Emma".“, FF-102). Platzhalter im
 *        Argument werden ausgewertet; ist das Ziel eine Variable, ist es
 *        eine Zuweisung (FF-113) – das entscheidet die Semantik.
 *     F-051: Argumentlisten mit ≠ 2 Elementen nur im erweiterten Modus
 *     („die Zahl A“, „die Zahlen A, B und C“).
 *   „berechnet“ / „multipliziert“ / „addiert“ / „subtrahiert“ /
 *   „dividiert“ / „zählt“:
 *     calculation_stmt, auch im Funktionskörper. „zusammen“ nach
 *     „addiert“/„subtrahiert“/„multipliziert“ ist überall ein Syntaxfehler
 *     (FF-081, FF-097); „dividiert A und B“ ebenfalls (nur „dividiert A
 *     durch B“). function_arith gibt es nur noch für „zählt … und …
 *     zusammen“ (auch mit mehr als zwei Werten) und „zählt diese zwei
 *     Zahlen zusammen“ (parameter_ref, Bsp. 21/22) im Funktionskörper
 *     (FF-116, FF-127); dort ist parameter_ref auch nach „addiert“ und
 *     „multipliziert“ zulässig, nicht nach „subtrahiert“/„dividiert“
 *     (FF-127). „diese <zwei … zwölf> Zahlen“ und „diese Zahlen“ (FF-132).
 *     Platzhalter ohne Anführungszeichen („<Emma + 2>“) sind Ausdrücke
 *     (EBNF placeholder, FF-131); „hat den Wert von“ = „hat den Wert“.
 *     Optional KOMMA „und sagt das Ergebnis“.
 *   „sagt“:
 *     1. „sagt eine zufällige Zahl zwischen“ Zahl „und“ Zahl →
 *        ZufallsAnweisung (Flag ausgeben, F-063)
 *     2. „sagt“ [Pronomen] [Wertnomen] [inline_condition] → Ausgabe
 *        (F-039: „X sagt.“ zulässig)
 *     3. „sagt“ DOPPELPUNKT String [inline_condition] → Textausgabe; ohne
 *        Doppelpunkt vor dem Anführungszeichen Syntaxfehler (FF-102).
 *     Subjekt darf ein Plural-Subjekt sein („Anna und Paula sagen …“,
 *     „sagen die zwei: …“); Wertausgabe dann in einer Zeile „55 und 26“
 *     (FF-099).
 *     Danach optional Schleifen-Nachsatz (Abschnitt 6).
 *   „gibt“:
 *     1. „gibt“ [Pronomen] Wertnomen „aus“ → Ausgabe (GIBT_AUS)
 *     2. „gibt“ return_value „zurück“ → Rueckgabe (nur
 *        FUNKTIONSKOERPER; sonst Fehler „Rückgabe außerhalb einer
 *        Funktion“)
 *     Unterscheidung über das Schlusswort „aus“/„zurück“ (Backtracking).
 *   „ruft“/„schreit“/„brüllt“ → Ausgabe GROSS; „flüstert“/„tuschelt“/
 *     „leise sprechen“ → Ausgabe KLEIN (REQ-SYN-04; Schreibvarianten
 *     F-027 laut Wortschatz).
 *   „fragt“:
 *     1. „fragt nach“ Artikel Wertnomen [DOPPELPUNKT String] → Eingabe
 *     2. „fragt“ Bezeichner DOPPELPUNKT String → Frage
 *   „rechnet es aus“ KOMMA „und“ Bezeichner „antwortet“ DOPPELPUNKT String
 *     → Antwort mit Flag rechnetAus (Bsp. 13). Laut EBNF steht vor
 *     „antwortet“ erneut ein Bezeichner – Parser prüft, dass er dem
 *     Subjekt entspricht. Synonym „berechnet es“ nur nach F-027.
 *   „antwortet“ DOPPELPUNKT String → Antwort.
 *   „merkt sich folgende Schritte“ DOPPELPUNKT ZITAT_EINFACH →
 *     function_def (Abschnitt 7).
 *   „nimmt“:
 *     1. „nimmt“ Zahl „Zahlen“ [...] → ParameterDeklaration (nur
 *        FUNKTIONSKOERPER; Zahlwörter „zwei“ etc. F-019); Name auch mit
 *        KOMMA „welcher“/„welche“/„welches“ String „heißt“ (FF-102)
 *     2. „nimmt aus“ Pronomen „die Zahl“ Literal „heraus“ →
 *        ListeHerausnehmen
 *   „zeigt“ Bezeichner „diese Liste“ → ListeZeigen.
 *   „löscht die letzte Zahl der Liste“ → ListeLetztesLoeschen.
 *   „fügt der Liste“ Literal „hinzu“ → ListeHinzufuegen.
 *   „wählt“ Artikel Bezeichner „aus“ → ZufallsAuswahlAnweisung.
 *   „befördert“ Bezeichner „um“ Zahl Einheit [„und verliert dabei immer“
 *     Zahl Einheit [Wertnomen]] → Befoerderung (F-068).
 *   „verliert“ Zahl Einheit [Wertnomen] → Verlust.
 *   „liest“ DATEINAME „und merkt sich was drinnen steht“ → DateiLesen.
 *
 * ============================================================================
 *  5. Teilregeln
 * ============================================================================
 *  - literal: ZAHL_GANZ / ZAHL_KOMMA (mit optionalem MINUS direkt davor,
 *    F-019) oder Zitat-Token im String-Kontext.
 *  - list_literal: Element { KOMMA Element } „und“ Element. Das letzte
 *    „und“ muss vor dem letzten Element stehen; Kollision mit „und“ in
 *    umgebenden Regeln wird durch Rücksetzpunkte gelöst (F-030/F-033).
 *    Dezimalkomma vs. Listenkomma hat der Lexer bereits getrennt (F-018).
 *  - field_list: [Artikel] Bezeichner { KOMMA [„hat“] [Artikel]
 *    Bezeichner } „und“ [Artikel] Bezeichner.
 *  - field_init: drei Formen (besitzt / Pronomen Bezeichner ist / hat ...
 *    von). Feldwert mit angehängter Einheit („5000€“: Lexer liefert
 *    ZAHL + EINHEIT_SYMBOL, F-045).
 *  - Ordinal: alle Flexionsformen laut Wortschatz (F-028).
 *  - condition: (Bezeichner | „dies“) comparator (Zahl | Bezeichner)
 *    [„ist“]; comparator = Vergleichswort [„als“]. Erweitert (F-030):
 *    gleich/ungleich/„gleich groß ... wie“, und/oder-Ketten mit Vorrang
 *    „und“ vor „oder“, optionaler Artikel vor Operanden.
 *  - return_value: feste Phrasen („das Ergebnis“, „das Produkt“, ...)
 *    → ImplizitesErgebnis (F-052); Bezeichner; Literal.
 *  - parameter_ref: „diese zwei Zahlen“ | „diese Zahlen“ → ParameterRef.
 *
 * ============================================================================
 *  6. Kontrollstrukturen
 * ============================================================================
 *  if_statement:
 *   „Wenn“ condition KOMMA, dann entweder
 *     a) „gibt“ Bezeichner [Pronomen] Wertnomen „aus“ (EBNF), erweitert
 *        (F-031): beliebige single_loop_action, Pronomen als Subjekt
 *        (Bsp. 6: „gibt er ihren Wert aus“), optional „dann“ (F-030);
 *     b) ZITAT_DOPPELT → Block (Sub-Parser im Kontext ANWEISUNGSBLOCK).
 *   Erweitert: „, sonst ...“ und „, falls ...“-Ketten (F-030).
 *
 *  while_statement (nachgestellte Bedingung!):
 *   - Block-Form: Zitat am Satzanfang → Blockinhalt per Sub-Parser,
 *     danach „solange, bis“ Bezeichner Zahl „ist“ ODER „solange das“
 *     Bezeichner „kleiner“ Zahl „ist“.
 *   - Einzelaktion: Eine single_loop_action wird zunächst normal geparst;
 *     folgt statt TERMINATOR die Phrase „solange“, wird die Aktion in eine
 *     Schleife eingepackt. Das heißt: Jede Regel, die eine
 *     single_loop_action sein kann, endet mit einem optionalen
 *     „Schleifen-Nachsatz“-Check. Beispiel 8: „Flurina sagt ihren Wert
 *     solange, bis Flurina 6 ist.“
 *   - Grenze nur Literal laut EBNF; Bezeichner erweitert (F-060).
 *   - Art ZAEHLSCHLEIFE_BIS bzw. BEDINGUNG_KLEINER; die Übersetzung in
 *     „<=“ und das automatische Inkrement sind Sache der Semantik/Codegen
 *     (REQ-SEM-02, F-032).
 *
 * ============================================================================
 *  7. Sub-Parser für Blöcke und Funktionskörper (Spez. 3.3)
 * ============================================================================
 *  - Das Zitat-Token enthält den Rohtext und die Startposition des
 *    Inhalts. Für Blöcke wird ein neuer Lexer auf genau diesem Teilbereich
 *    der Quelldatei gestartet (Positionen bleiben dateiabsolut → korrekte
 *    Zeilen/Spalten in Diagnosen), Zitatmodus:
 *      * ANWEISUNGSBLOCK für "..." (innere Strings in '...'),
 *      * FUNKTIONSKOERPER für '...' (innere Strings in "...").
 *  - Ein neuer Parser mit entsprechendem Kontext parst die Anweisungen;
 *    Terminator vor dem Blockende darf fehlen (REQ-LEX-06).
 *  - Erlaubte Anweisungen im Funktionskörper laut EBNF:
 *    function_param_decl, function_arith, return_stmt, assignment,
 *    io_statement (F-038: ggf. erweitert). Andere → Fehler „im
 *    Funktionskörper nicht erlaubt“.
 *  - Parameterdeklaration muss die erste Anweisung des Körpers sein
 *    (Vorschlag); Namen in "..." (Spez. 3.3 Punkt 3). F-022: Treffen nach
 *    „Zahl“ einfache Anführungszeichen auf (Bsp. 23), hat der Lexer den
 *    Körper bereits dort beendet; der Parser erkennt das Muster (Körper
 *    endet unmittelbar nach „die erste Zahl“, danach folgt ein
 *    Bezeichner) und gibt die gezielte Meldung „Parameternamen in
 *    doppelte Anführungszeichen setzen“ aus.
 *  - Fehlende Parameterbenennung → Zahl1, Zahl2, ... (REQ-SYN-07).
 *  - Funktionsdefinitionen in Blöcken oder Funktionen → Fehler.
 *
 * ============================================================================
 *  8. Fehlererholung (F-074)
 * ============================================================================
 *  - Bei einem Fehler: Diagnose melden (weitester Fehler), dann bis zum
 *    nächsten TERMINATOR (oder Dateiende) überspringen, FehlerAnweisung
 *    mit dem übersprungenen Bereich erzeugen, weiterparsen.
 *  - Zitat-Token werden als Ganzes übersprungen (keine Folgefehler aus
 *    Blockinhalten).
 *  - Nach maximaleFehlerzahl: Abbruch mit Hinweis „weitere Fehler
 *    unterdrückt“.
 *  - Vorschläge: Bei unbekanntem Verb/Phrasenwort werden über
 *    Phrasenabgleich die Kandidaten mit kleinster Editierdistanz
 *    ermittelt („Meintest du ‚hineingeschrieben‘?“).
 *
 * ============================================================================
 *  9. Randfälle (Auswahl)
 * ============================================================================
 *  - „Das Auto hat ...“: „Das“ ist Artikel, nicht Bezeichner (F-014);
 *    Artikel vor Subjekt optional laut EBNF.
 *  - „Der Verkäufer wählt ein Obst aus.“ – Großgeschriebener Artikel am
 *    Satzanfang.
 *  - Bsp. 26 letzte Zeile ohne Punkt (F-026).
 *  - „Paul ruft/schreit/...“ – Schrägstrich-Alternativen aus den
 *    Beispielen sind KEINE gültige Syntax (F-027); Ausnahme
 *    module_import „eingebunden/aufgerufen“ bis zur Klärung.
 *  - Mehrere Anweisungen pro Zeile (Bsp. 38) sind normal.
 *  - Zeilenumbruch innerhalb eines Satzes außerhalb von Anführungszeichen
 *    → Fehler „Ein Satz wird mit einem Zeilenumbruch unterbrochen. …“
 *    mit der Position des Satzanfangs (NFR-03, FF-120); erlaubt
 *    ist er nur direkt vor einem öffnenden Anführungszeichen (Bsp. 21–25:
 *    „merkt sich folgende Schritte:“ + Zeilenumbruch + „'“) und bei
 *    „Anmerkung:“ (REQ-LEX-02a, FF-094). Der Lexer muss dafür an jedem
 *    Token vermerken, ob davor ein Zeilenumbruch stand.
 *  - Bsp. 35–39 (Bedingungen) im strengen Modus → Fehler „Dieses
 *    Konstrukt wird in dieser Version nicht unterstützt“. Frage-IDs
 *    (F-030) gehören nicht in Benutzermeldungen.
 *
 * ============================================================================
 *  10. Abhängigkeiten von offenen Fragen
 * ============================================================================
 *  F-014 Wortklassifikation am Satzanfang; F-016 Pronomen überspringen;
 *  F-021 Block vs. String; F-022 Anführungszeichen im Funktionskörper;
 *  F-023 Phrase mit Punkt; F-026 Terminator; F-029 strenger vs.
 *  erweiterter Modus; F-030/F-031 Bedingungen; F-032 (nur Semantik);
 *  F-033 Satzverkettung; F-034 „besitzt“; F-035 Alternativenordnung;
 *  F-036 unquotierte Wörter; F-037 heißt/ist (nur Semantik, Parser
 *  speichert Verb); F-038 erlaubte Anweisungen; F-039 Ausgabe-Varianten;
 *  F-040 Ein/Eine; F-044 Operanden; F-051 Argumentlisten; F-055
 *  Umbenennung; F-056 Array-Ziel; F-060 Schleifengrenze; F-061
 *  inline_condition; F-068 Bewegung; F-069 Einstiegspunkt-Phrase.
 */

#include "deutsch/parser/Parser.hpp"
#include "Phrasenabgleich.hpp"
