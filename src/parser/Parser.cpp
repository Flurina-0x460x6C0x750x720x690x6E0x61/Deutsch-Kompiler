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
 *  Genannt sind die Grundformen; die Synonyme stehen in Synonyme.md und im
 *  Wortschatz (REQ-LEX-08).
 *
 * ============================================================================
 *  1. Interner Zustand
 * ============================================================================
 *  - Tokenpuffer (vollständig gelexte Tokenliste der Datei bzw. des Blocks)
 *    mit Lesezeiger; Rücksetzpunkte = gespeicherte Indizes (siehe
 *    Phrasenabgleich).
 *  - ParserKontext: bestimmt, welche Anweisungen erlaubt sind (Abschnitt 3)
 *    und welche Anführungszeichenarten umschließende Blöcke belegen.
 *  - Referenz auf DiagnoseSammler; vorgemerkte Lexerdiagnosen.
 *  - Index des Satzanfangs (für FEHLER_ZEILENUMBRUCH_IM_SATZ, REQ-LEX-02a).
 *
 * ============================================================================
 *  2. Tokenklassifikation im Parser (REQ-LEX-01a, REQ-LEX-02)
 * ============================================================================
 *  Der Lexer liefert neutrale Wort-Token (WORT_GROSS / WORT_KLEIN) mit
 *  Wortschatz-Klassifikation als Zusatzinformation. Der Parser entscheidet
 *  kontextabhängig:
 *   - Satzanfang: Gezählt werden die großgeschriebenen Wörter vor dem
 *     Zuweisungsverb. Mehr als eins → das erste ist Satzanfang und wird
 *     klein gelesen („Das Auto hat …“); genau eins → es ist der Name.
 *     Jeder Block beginnt mit einem Satzanfang.
 *   - Kleingeschriebener Satzanfang („wenn“, „das Auto“) → Warnung (Text in
 *     der Spezifikation noch nicht festgelegt); steht dort ein
 *     kleingeschriebenes Wort, wo ein Name erwartet wird →
 *     FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN.
 *   - Erwartet eine Regel eine Phrase, wird das Wort gegen die Phrase
 *     verglichen, am Satzanfang mit Großschreibungstoleranz für das erste
 *     Wort. Nach „und“ steht der Artikel klein („und das Programm …“).
 *   - Erwartet eine Regel einen Bezeichner, wird jedes WORT_GROSS
 *     akzeptiert. Reservierte Wörter als Name meldet die Namensaufloesung
 *     (REQ-LEX-01).
 *   - Bezeichner als Wert: Ein DATEINAME-Token mit einem Punkt in der Form
 *     <Name>.<Name> ist an dieser Stelle ein QualifizierterName; an der
 *     Stelle eines Dateinamens bleibt es ein Dateiname. Namenskonflikte
 *     prüft die Semantik mit den Einbindungen (REQ-MOD-05).
 *   - Pronomen: Steht eines, wo die Regel keines erwartet, wird es
 *     übersprungen. Feste Phrasen mit Pronomen („merkt sich“, „rechnet es
 *     aus“, „wenn es aufgerufen wird“) haben Vorrang.
 *   - Pronomen + Wertnomen („ihren Wert“) → Wertnomen mit PronomenInfo;
 *     Pronomen + anderer Name („ihr Tank“) → FeldZugriff. Ob „Alter“ ein
 *     Feld oder der Wert der Variable ist, entscheidet die Semantik
 *     (REQ-SYN-10, REQ-LEX-02).
 *   - Genitiv: Zwei Namen direkt hintereinander („Pauls Alter“) →
 *     FeldZugriff mit ungetrenntem ersten Namen; das „s“ trennt die
 *     Namensaufloesung ab (REQ-LEX-09, REQ-SYN-11).
 *   - Strings: Der Parser ersetzt die Escape-Sequenzen; eine unbekannte ist
 *     FEHLER_UNBEKANNTE_ESCAPE_SEQUENZ. Nicht geschützte „<…>“ und „[…]“
 *     sind Platzhalter → InterpolierteZeichenkette. Der Inhalt wird mit dem
 *     Lexer zerlegt und als Name oder placeholder_calc geparst. Eingesetzte
 *     Werte werden nicht erneut ausgewertet (REQ-SEM-01). Was für „<…>“ mit
 *     anderem Inhalt gilt, legt die Spezifikation nicht fest; geplant ist
 *     ein Syntaxfehler.
 *
 * ============================================================================
 *  3. Anweisungsebene
 * ============================================================================
 *  parseProgramm:
 *   Wiederhole bis DATEIENDE: parseSatz. Nach program_end auf oberster Ebene
 *   ist Schluss: Der Rest der Datei wird weder geparst noch gemeldet, auch
 *   in Bibliotheken; Lexerdiagnosen hinter dieser Stelle werden verworfen
 *   (REQ-SEM-07). Index des Einstiegspunkts merken (REQ-MOD-06).
 *
 *  parseSatz (EBNF statement):
 *   control_structure oder simple_statement { „und“ simple_statement },
 *   danach TERMINATOR. Jede einfache Anweisung wird eine eigene Anweisung
 *   im AST. Nach „und“ muss wieder eine vollständige Anweisung mit Subjekt
 *   folgen; gehört das „und“ zu einer laufenden Regel (Liste, „und merkt
 *   sich“, „und verliert dabei“), gewinnt diese als längere Ableitung.
 *   Fehlt der TERMINATOR vor DATEIENDE (Datei oder Block) →
 *   FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT (REQ-LEX-06, REQ-LEX-06a).
 *   Hat ein Token im Satz das Flag nachZeilenumbruch →
 *   FEHLER_ZEILENUMBRUCH_IM_SATZ am Satzanfang, auch wenn der Umbruch
 *   direkt vor einem öffnenden Anführungszeichen steht. Umbrüche innerhalb
 *   eines Zitats sind erlaubt (REQ-LEX-02a).
 *
 *  parseAnweisung – Dispatch nach dem ersten Token:
 *   - „Das Modul“ Name „wird eingebunden“/„aufgerufen“ → ModulImport
 *   - „Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird“ →
 *     Einstiegspunkt (Komma ist eigenes Token)
 *   - „Das Programm“ end_phrase → Programmende; „Die Funktion“ end_phrase →
 *     Funktionsende (je sechs Schreibweisen). Im Block wird der Rest des
 *     Blocks ignoriert, im Funktionskörper der Rest des Körpers; ebenso der
 *     Rest des Satzes nach „und“.
 *   - „Ein“/„Eine“ + Bezeichner + „besteht aus“ → folgt eine Zahl und (nach
 *     optionalem „*“ Zahl) „Feldern“: ArrayDefinition, sonst
 *     StrukturDefinition; der Artikel spielt keine Rolle.
 *   - „Im“ + Ordinal + „Feld“ → ElementZuweisung (array_write)
 *   - „Das“ + field_ref + array_of + Name, „Die Position … des Arrays“, „Die
 *     Position/Stelle … von der Liste“, „Das Feld … der Struktur“ →
 *     ElementZugriff; das folgende Verb entscheidet: Zuweisungsverb →
 *     ElementZuweisung, „wird um“/„verliert“/„befördert“/„zählt“/„zieht“ →
 *     Abschnitt 4. Der Arrayname ist Pflicht (REQ-SYN-12).
 *   - „Wenn“/„Falls“ und Synonyme → Wenn
 *   - „Solange“ → Schleife (WHILE)
 *   - ZITAT am Satzanfang → zuerst als list_literal „sind“ Name versuchen
 *     (Beispiel 33), sonst Block; danach muss „solange“ folgen (DO_WHILE).
 *   - DATEINAME + „notiert sich“/„schreibt sich auf“/„wird mit“ →
 *     DateiSchreiben; andernfalls ist es ein qualifizierter Name
 *     (function_call, REQ-MOD-05).
 *   - Werte mit KOMMA oder „und“ vor dem Verb:
 *       * „sind“ + Zahl oder String → Zuweisung an ein Plural-Subjekt,
 *       * „sind“ + Name → ListenZuweisung (REQ-LEX-09). Die Entscheidung
 *         fällt allein am Wort nach „sind“, ohne Symboltabelle.
 *   - „Die zwei“, „Beide“ oder „X und Y“ + Verb im Plural → PluralSubjekt,
 *     bei allen Anweisungen zulässig (REQ-LEX-09).
 *   - optionaler Artikel + Bezeichner → Dispatch über das Verb (Abschnitt 4)
 *   - sonst: Syntaxfehler + Fehlererholung.
 *   Die Inversionsstellung (Verb vor Subjekt) ist am Anfang eines Satzes und
 *   eines Blocks nicht erlaubt (REQ-LEX-01a).
 *
 *  Erlaubte Anweisungen je Kontext (EBNF simple_statement):
 *   - Blöcke und Funktionskörper: alle außer function_def, module_import
 *     und entry_point.
 *   - program_end in einem Funktionskörper (samt Blöcken) →
 *     FEHLER_PROGRAMMENDE_IN_FUNKTION; function_end außerhalb →
 *     FEHLER_FUNKTIONSENDE_AUSSERHALB_FUNKTION.
 *   - function_param_decl, function_arith, return_stmt und function_end nur
 *     in Funktionskörpern samt Blöcken. „zählt A und B zusammen“ ist
 *     außerhalb ein calculation_stmt.
 *   - loop_control nur als Aktion einer Verzweigung oder als eigene
 *     Anweisung innerhalb einer Schleife (REQ-SEM-02).
 *   - Ein anderer Verstoß ist ein Syntaxfehler.
 *
 * ============================================================================
 *  4. Dispatch über das Verb
 * ============================================================================
 *  Nach dem Subjekt wird das nächste Wort betrachtet; Alternativen mit
 *  gleichem Verb werden mit Rücksetzpunkt versucht. Es gilt die längste
 *  vollständige Ableitung, bei Gleichstand die zuerst genannte Alternative
 *  (Abschnitt 3.2). Scheitern alle, wird der Fehler der Alternative
 *  gemeldet, die am weitesten im Tokenstrom kam. Verben stehen bei einem
 *  Plural-Subjekt im Plural.
 *
 *   „heißt“ / „ist“ (Synonyme.md, Abschnitt 1):
 *     1. „ist“ Artikel Name KOMMA field_init … → StrukturInstanz
 *     2. „ist ein Text“/„eine Zahl“/„eine Gleitkommazahl“ → Deklaration;
 *        „ist eine Liste“ → ListeAnlegen
 *     3. „ist der Wert, der im … Feld …/an der Position …/im Feld … steht“ →
 *        Zuweisung mit ElementZugriff als Wert (array_read, value_read)
 *     4. „ist das Negative von“ Wert → Negation; „ist minus“ Zahl → Literal
 *        mit umgekehrtem Vorzeichen (REQ-SYN-14)
 *     5. „heißt“ Wert {(„+“|„plus“) Wert} → Verkettung; andere Rechenzeichen
 *        ohne Klammern sind hier ungültig
 *     6. „ist“ placeholder_calc ohne Klammern → erst zuweisen, dann rechnen:
 *        Zuweisung und Folgeberechnungen auf dasselbe Ziel (REQ-SYN-01)
 *     7. Literal, Name, FeldZugriff oder calc_placeholder [Einheit]
 *        [„alt“] → Zuweisung
 *     Ein Platzhalter ohne Anführungszeichen und ohne Rechnung („ist
 *     <Emma>“) → FEHLER_ZUWEISUNG_OHNE_WERT.
 *   „hat“ / „besitzt“:
 *     1. „den Wert“ [„von“] Wert → Zuweisung (HAT_DEN_WERT); Rechnungen wie
 *        bei „ist“
 *     2. Zahl [Einheit] Wertnomen → Zuweisung (HAT_MENGE)
 *     3. Pronomen Name „in“ Wert „geändert“ → FeldAenderung; der Name darf
 *        ein Wertnomen sein („seinen Namen“, Beispiel 30)
 *     4. Pronomen „in“ (Name|String) „umbenannt“ → Umbenennung, wie „heißt“
 *        (REQ-SYN-11)
 *     Unterscheidung 3/4: Nach dem Pronomen folgt ein Name (3) oder „in“
 *     (4).
 *   „wird nun der Wert“ Wert „übergeben“ → Zuweisung.
 *   „werden“/„wird“:
 *     1. [„die Zahl“|„die Zahlen“|„die Texte“] argument_list
 *        „gegeben“|„übergeben“ → AufrufAnweisung; Argumente optional mit
 *        „für <Funktion>.<Parameter>“ (REQ-SYN-07)
 *     2. „wird ausgeführt“, „wird von X ausgeführt und merkt sich das
 *        Ergebnis“ → AufrufAnweisung ohne Argumente
 *     3. „wird um“ Argument [Einheit] „erhöht“ → Erhoehung
 *   „führt“ Funktion „aus und speichert das Ergebnis ab“ → AufrufAnweisung.
 *   „übergibt“ / „kopiert“ / „schenkt“:
 *     1. Name „eine Liste, auf dieser stehen die Zahlen“ list_literal bzw.
 *        „eine Liste, auf der die Zahlen“ list_literal „stehen“ →
 *        ListeUebergeben; das Komma gehört zur Phrase (REQ-LEX-10)
 *     2. Name „ihre“|„seine“ „Liste“ → ListeWeitergeben; bei schenkt,
 *        vermacht, vererbt mit Flag „Quelle danach leeren“
 *     3. Funktion „die Zahlen“ argument_list „und merkt sich“ Artikel
 *        Wertnomen KOMMA „welches“ Funktion „zurückgibt“ →
 *        AufrufAnweisung mit Ziel = Subjekt. Beide Funktionsnamen müssen
 *        gleich sein, sonst Syntaxfehler (geplant).
 *     4. Name Argument → AufrufAnweisung mit einem Argument, Ergebnis
 *        verworfen; ist das Ziel eine Variable, macht die Semantik daraus
 *        eine Zuweisung (REQ-SYN-07).
 *   Rechnen (calculation_stmt, REQ-SYN-14) → Berechnung:
 *     - „berechnet“ calc_noun „von“ A „und“ B [„aus“]; ohne „von“ oder mit
 *       „zwischen“ ungültig.
 *     - „addiert“/„subtrahiert“/„multipliziert“ A „und“ B; „dividiert“/
 *       „teilt“ A „durch“ B. „zusammen“ ist bei diesen Verben überall
 *       ungültig, ebenso „dividiert A und B“.
 *     - „zählt“/„rechnet“ A „und“ B „zusammen“ → Summe; „rechnet“ A
 *       „minus“|„mal“|„geteilt durch“ B.
 *     - „zählt“ A „dazu“, „zieht“ A „ab“ → auf den eigenen Wert.
 *     - Nur im Funktionskörper: „zählt A, B und C zusammen“ →
 *       FunktionsRechnung; „diese <Anzahl> Zahlen“ nach „zählt“ (mit
 *       „zusammen“), „addiert“ und „multipliziert“; „diese <Anzahl> Texte“
 *       ebenso → WerteRef. Nicht nach „subtrahiert“/„dividiert“, weil dort
 *       die Reihenfolge zählt. Anzahl: „zwei“ bis „zwölf“ oder Ziffern,
 *       oder keine Angabe; ob sie stimmt, prüft die Semantik.
 *     - Zusätze: „und merkt sich das Ergebnis“; KOMMA „und sagt das
 *       Ergebnis“; KOMMA „und dividiert“ A „durch diese Summe“ → zweite
 *       Berechnung (Beispiel 42).
 *   „sagt“:
 *     1. „eine zufällige Zahl zwischen“ Zahl „und“ Zahl → ZufallsAnweisung
 *     2. [Pronomen] Wertnomen [inline_condition] → Ausgabe
 *     3. DOPPELPUNKT String [inline_condition] → Ausgabe; zwischen „:“ und
 *        dem Anführungszeichen steht genau ein Leerzeichen, sonst
 *        Syntaxfehler (REQ-SYN-18).
 *     „X sagt.“ ohne Wertnomen und ohne Text ist ein Syntaxfehler.
 *   „gibt“ (Entscheidung am Schlusswort):
 *     1. [Pronomen] Wertnomen „aus“ → Ausgabe
 *     2. „das“ field_ref „aus“ → Ausgabe eines Array-Felds (REQ-SYN-12)
 *     3. return_value „zurück“ → Rueckgabe
 *   „ruft“/„schreit“/„brüllt“ → Ausgabe GROSS; „flüstert“/„tuschelt“/
 *     „spricht leise“ → Ausgabe KLEIN (REQ-SYN-04).
 *   „fragt“:
 *     1. „nach“ Artikel Wertnomen [DOPPELPUNKT String] → Eingabe
 *     2. Name DOPPELPUNKT String → Frage
 *   „rechnet es aus“ [„und merkt sich das Ergebnis“] KOMMA „und“ Name
 *     „antwortet“ DOPPELPUNKT String → Antwort mit Flags (Beispiel 13).
 *     Der Name vor „antwortet“ ist Pflicht (EBNF io_statement); fehlt er,
 *     ist das ein Syntaxfehler.
 *   „antwortet“ DOPPELPUNKT String → Antwort.
 *   „merkt sich folgende Schritte“ / „merkt sich“ DOPPELPUNKT
 *     ZITAT(EINFACH) → FunktionsDefinition (Abschnitt 7).
 *   „nimmt“ / „übernimmt“:
 *     1. Anzahl Parameterart [„entgegen“] … → ParameterDeklaration
 *        (Abschnitt 7)
 *     2. „aus“ Pronomen Artikel Wertnomen Literal „heraus“ →
 *        ListeWertHerausnehmen
 *     3. „aus“ Pronomen „an Position“ list_position „heraus“ →
 *        ListePositionHerausnehmen
 *   „liest“:
 *     1. DATEINAME „und merkt sich was drinnen steht“ → DateiLesen
 *     2. „aus“ [„dem“|„der“] Name Artikel Wertnomen Literal → WertSuchen
 *     3. „aus“ Name „die Stelle“ list_position → ListeStelleLesen
 *   „zeigt“ Name „diese Liste“ → ListeZeigen.
 *   „löscht“ list_last „der Liste“ → ListeLetztesLoeschen („die letzte
 *     Zahl“, „den letzten Text“, „den letzten Wert“).
 *   „fügt der Liste“ Literal „hinzu“ → ListeHinzufuegen.
 *   „wählt“ Artikel Name „aus“ → ZufallsAuswahlAnweisung.
 *   „befördert“ modify_target „um“ Zahl Einheit [„und verliert dabei“
 *     [„immer“] Zahl Einheit [Wertnomen]] → Befoerderung.
 *   „verliert“ Zahl Einheit [Wertnomen] bzw. „verliert den Wert“ (Zahl|Name)
 *     → Verlust (REQ-SYN-16).
 *
 * ============================================================================
 *  5. Teilregeln
 * ============================================================================
 *  - literal: ZAHL_GANZ / ZAHL_KOMMA, Zahlwort „eins“ bis „zwölf“ oder
 *    ZITAT als String.
 *  - value / argument: Literal, Name (auch qualifiziert), Platzhalter;
 *    value zusätzlich FeldZugriff und Negation.
 *  - placeholder: SPITZ_AUF … SPITZ_ZU oder ECKIG_AUF … ECKIG_ZU, überall wo
 *    ein Name als Wert stehen darf; gleichbedeutend mit dem Inhalt.
 *  - placeholder_calc: Operanden mit „+ - * /“ oder plus/minus/mal/durch;
 *    Vorrangparser mit zwei Stufen (Punkt vor Strich), linksassoziativ. Ein
 *    Zahl-Token mit Vorzeichen direkt nach einem Operanden („A -2“) wird als
 *    MINUS + Zahl gelesen (geplant).
 *  - list_literal: Element { KOMMA Element } „und“ Element; mindestens zwei
 *    Elemente. Dezimal- und Listenkomma hat der Lexer getrennt
 *    (REQ-LEX-03).
 *  - field_list: [Artikel] Name { KOMMA [„hat“] [Artikel] Name } „und“
 *    [Artikel] Name.
 *  - field_init: „besitzt“ Artikel Name Wert / Pronomen Name „ist“ Wert /
 *    „hat“ Artikel Name „von“ Wert; der Wert darf eine Einheit haben
 *    („5000€“).
 *  - field_ref: „erste Feld in der zweiten Zeile“, „Feld 3 von der Zeile 2“,
 *    „Feld 3“ …; array_of: „vom“, „von dem“, „von der“.
 *  - Ordinal: alle Flexionsformen laut Wortschatz (REQ-LEX-09).
 *  - return_value: „das Ergebnis“, „das Produkt“, „die Summe“ … →
 *    ImplizitesErgebnis; Name; Literal.
 *
 *  condition (REQ-SYN-15):
 *   - Vorrang: Klammern, „und“ vor „oder“, von links nach rechts; vor „und“
 *     und „oder“ darf ein KOMMA stehen.
 *   - comparison: Operand Vergleichswort [„gleich“] [„als“] [Operand] „ist“;
 *     „A gleich B ist“; „A ungleich B ist“; „A gleich groß ist wie B“; „A
 *     den gleichen Wert wie B hat“; „A und B gleich groß sind“; „A 52 ist“
 *     (gleich).
 *   - „A und B gleich groß sind“ ist ein Vergleich und keine
 *     und-Verknüpfung; die längere Ableitung gewinnt.
 *   - Jeder Vergleich braucht sein eigenes „ist“/„hat“/„sind“, auch wenn
 *     mehrere verknüpft sind (Beispiel 37).
 *   - Ein fehlender Vergleichspartner („falls Anna kleiner ist“, Beispiel
 *     36) bleibt im Vergleich leer; die Semantik ergänzt ihn.
 *   - Operanden mit optionalem Artikel; „dies“ nur in inline_condition.
 *
 * ============================================================================
 *  6. Kontrollstrukturen
 * ============================================================================
 *  if_statement → Wenn (REQ-SEM-05):
 *   „Wenn“|„Falls“ condition KOMMA [„dann“] if_action
 *   { KOMMA „sonst“ if_action KOMMA („falls“|„wenn“) condition }
 *   [ KOMMA „sonst“ if_action ].
 *   - if_action: Block oder single_action (single_loop_action oder
 *     loop_control).
 *   - In der Aktion ist die Inversionsstellung erlaubt („sagt Anna ihren
 *     Wert“, „gibt er ihren Wert aus“, „sagen die zwei: …“); das Subjekt
 *     darf dort ein Pronomen sein (Subjekt der Bedingung, REQ-LEX-02).
 *   - „sonst“ mit nachgestellter Bedingung: weiterer Zweig mit Bedingung;
 *     ohne Bedingung nur als letzter Zweig.
 *   - Die Zuordnung „, falls …“ zur vorangehenden „sonst“-Aktion hat Vorrang
 *     vor einer inline_condition der Ausgabe.
 *
 *  while_statement → Schleife (REQ-SEM-02):
 *   - „Solange“ loop_condition KOMMA Körper → WHILE.
 *   - Körper [KOMMA] „solange“ loop_condition → DO_WHILE. Eine
 *     single_loop_action wird zunächst normal geparst; folgt „solange“, wird
 *     sie in die Schleife eingepackt. Hat sie eine inline_condition, liegt
 *     die Schleife um die bedingte Ausgabe (REQ-SEM-04).
 *   - loop_condition: [KOMMA] „bis“ Name (Zahl|Name) „ist“ → ZAEHLEN_BIS;
 *     sonst [KOMMA] condition → BEDINGUNG.
 *   - „solange das“/„solange dass“ ist ungültig.
 *   - Ob „als“ vorkommt, steht im Vergleich; die automatische Schrittweite
 *     fügt die Semantik ein.
 *  loop_control → SchleifenSteuerung: „wird dieser Schleifendurchgang …“ →
 *   WEITER, „wird diese Schleife …“ → ABBRUCH. Nur das Nomen entscheidet,
 *   nicht das Verb. Außerhalb einer Schleife ein Fehler (Text in der
 *   Spezifikation noch nicht festgelegt).
 *
 * ============================================================================
 *  7. Sub-Parser für Blöcke und Funktionskörper (Spez. 3.3)
 * ============================================================================
 *  - Das Zitat-Token enthält den Rohtext und die Startposition des
 *    Inhalts. Für Blöcke wird ein neuer Lexer auf genau diesem Teilbereich
 *    der Quelldatei gestartet (Positionen bleiben dateiabsolut → korrekte
 *    Zeilen/Spalten in Diagnosen).
 *  - Block: am Anfang einer Anweisung, als Aktion einer Verzweigung oder als
 *    Körper einer Schleife, mit jeder der sechs Anführungszeichenarten.
 *    Nach Kommunikations- und Zuweisungsverben ist ein Zitat ein String.
 *  - Funktionskörper: immer '…'; nach dem Doppelpunkt ein Leerzeichen und
 *    das öffnende Zeichen in derselben Zeile (REQ-LEX-02a). Innen sind die
 *    fünf übrigen Arten zulässig.
 *  - Verschachtelte Blöcke verwenden unterschiedliche Arten (bis zu sechs
 *    Ebenen).
 *  - Ein neuer Parser mit entsprechendem Kontext parst die Anweisungen; die
 *    letzte braucht ihren Punkt. Leere Blöcke sind ohne Warnung erlaubt
 *    (REQ-LEX-06a, Beispiel 46).
 *  - Parameter-Phrase (function_param_decl, REQ-SYN-07; Synonyme.md,
 *    Abschnitt 4):
 *      * Anzahl: Zahl, Zahlwort, „eine“/„einen“; Art: Zahl(en), Text(e),
 *        Variable(n), Parameter.
 *      * „wobei der/die/das erste … "X" heißt“, „… eine Gleitkommazahl
 *        ist“, „… eine Referenz ist“, „… ein <Struktur> ist“, auch mehrere
 *        Angaben mit „und“; „heißen“ am Ende gilt für alle zuvor genannten
 *        Namen; „wobei diese "X" heißt“; „, welcher/welche/welches "X"
 *        heißt“.
 *      * Das Zitat ist hier ein Name, kein String (REQ-LEX-01).
 *      * Unbenannte Parameter erhalten der Reihe nach die Namen A bis Z, Ä,
 *        Ö, Ü, ẞ, dann Aa … ohne die Namen aus Blacklist.txt und die
 *        reservierten Wörter.
 *      * Ohne Parameter-Phrase hat die Funktion 0 Parameter. Ob die Phrase
 *        später im Körper oder mehrfach stehen darf, legt die Spezifikation
 *        nicht fest.
 *
 * ============================================================================
 *  8. Fehlererholung (NFR-03)
 * ============================================================================
 *  - Der Parser läuft ganz durch und sammelt alle Fehler und Warnungen; eine
 *    Obergrenze gibt es nicht. Ausgegeben wird erst am Ende.
 *  - Bei einem Fehler (geplant): Diagnose vormerken, bis zum nächsten
 *    TERMINATOR (oder Ende) überspringen, FehlerAnweisung mit dem
 *    übersprungenen Bereich erzeugen, weiterparsen.
 *  - Zitat-Token werden dabei als Ganzes übersprungen (keine Folgefehler aus
 *    Blockinhalten).
 *  - Syntaxfehler gehören zur Familie „Syntax und Grammatik“ (NFR-04); ihr
 *    Text ist in der Spezifikation noch nicht festgelegt, soweit es kein
 *    Makro in Fehlermeldungen.hpp gibt.
 *
 * ============================================================================
 *  9. Randfälle (Auswahl)
 * ============================================================================
 *  - „Das Auto hat ...“: „Das“ ist Artikel, nicht Bezeichner (REQ-LEX-01a);
 *    der Artikel vor dem Subjekt ist optional.
 *  - „Der Verkäufer wählt ein Obst aus.“ – großgeschriebener Artikel am
 *    Satzanfang.
 *  - „sagt Anna ihren Wert“ ist nur nach einer Bedingung gültig, nicht am
 *    Satz- oder Blockanfang (REQ-LEX-01a).
 *  - Die Schrägstriche in den Beispielen („ruft/schreit/brüllt“) trennen
 *    Alternativen und sind keine Syntax (REQ-LEX-08).
 *  - Mehrere Sätze pro Zeile (Beispiel 38) sind erlaubt.
 *  - Leerzeilen zwischen Sätzen sind erlaubt; nur Umbrüche innerhalb eines
 *    Satzes nicht.
 *
 * ============================================================================
 *  10. Geklärte Fragen
 * ============================================================================
 *  F-014 Satzanfang REQ-LEX-01a; F-016 Pronomen REQ-LEX-02; F-021/F-022
 *  sechs Anführungszeichenarten, Block oder String nach Zusammenhang
 *  (Abschnitt 3.3); F-023 Listenphrase mit Komma statt Punkt (REQ-LEX-10);
 *  F-026 Punkt ist Pflicht (REQ-LEX-06a); F-029 die EBNF gilt vollständig
 *  (Abschnitt 3.2); F-030 Bedingungen REQ-SYN-15; F-031 Einzelaktionen
 *  REQ-SEM-05; F-032 Vergleiche und Schrittweite REQ-SEM-02; F-033 Sätze
 *  mit „und“ (EBNF statement); F-034 „besitzt“ wie „hat“ (EBNF
 *  assignment); F-035 längste vollständige Ableitung (Abschnitt 3.2); F-036
 *  Wörter ohne Anführungszeichen sind Namen (EBNF value); F-037 heißt/ist
 *  REQ-SYN-01; F-038 erlaubte Anweisungen (EBNF simple_statement); F-039
 *  Ausgabeformen REQ-SYN-18; F-040 Ein/Eine ohne Bedeutung (EBNF
 *  array_def); F-044 Rechenphrasen REQ-SYN-14; F-051 Argumente REQ-SYN-07;
 *  F-055 Umbenennung REQ-SYN-11; F-056 Arrayname Pflicht REQ-SYN-12; F-060
 *  Schleifengrenze Literal oder Name REQ-SEM-02; F-061 „dies“ REQ-SEM-04;
 *  F-068 Bewegung REQ-SYN-16; F-069 Einstiegspunkt REQ-MOD-06; F-074
 *  Fehler sammeln NFR-03. Folgefragen: FF-081, FF-097, FF-116, FF-127,
 *  FF-132 REQ-SYN-14; FF-094, FF-120 REQ-LEX-02a; FF-099 REQ-LEX-09;
 *  FF-102, FF-113 REQ-SYN-07; FF-131 REQ-SYN-01.
 */

#include "deutsch/parser/Parser.hpp"
#include "Phrasenabgleich.hpp"
