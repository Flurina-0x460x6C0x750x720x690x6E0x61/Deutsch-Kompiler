#ifndef AST_HPP
#define AST_HPP
/**
 * ============================================================================
 *  Datei:        include/deutsch/ast/Ast.hpp
 *  Komponente:   ast (Abstrakter Syntaxbaum)
 *  Namespace:    deutsch::ast
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Definiert die vollständige Knotenhierarchie des Abstrakten Syntaxbaums
 *  (AST). Der AST ist die zentrale Datenstruktur zwischen Parser, Semantik
 *  und Codegenerierung. Er bildet die Produktionen der EBNF (Spez. 3.2) auf
 *  wenige, semantisch sinnvolle Knotenarten ab – NICHT 1:1 auf jede
 *  Phrasenvariante. Synonyme Formulierungen (Synonyme.md, z. B. „berechnet
 *  das Produkt von“ und „multipliziert“) ergeben denselben Knoten; die
 *  ursprüngliche Formulierung wird nur für Diagnosen mitgeführt.
 *
 *  Rolle in der Pipeline
 *  ---------------------
 *    Lexer → Parser → [AST] → Semantik (annotiert den AST) → Codegen
 *  Der Parser erzeugt den AST; die Semantik-Pässe lesen ihn und füllen die
 *  Annotationsslots (Typ, aufgelöstes Symbol, Konstantenwert). Die
 *  Codegenerierung liest nur den annotierten AST.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *
 *  1. Gemeinsame Basis
 *
 *   - Knoten (abstrakte Basisklasse aller Knoten)
 *       * bereich: Quellbereich (Start- und Endposition, DateiId) – Pflicht
 *         für jede Diagnose (NFR-02).
 *       * art: Aufzählung KnotenArt (für schnelles Unterscheiden ohne RTTI,
 *         auch für AstAusgabe genutzt).
 *       * virtuelle Methode zum Annehmen eines Besuchers (siehe
 *         AstBesucher.hpp).
 *       * nicht kopierbar, nur verschiebbar.
 *
 *   - Anweisung (abstrakt, erbt Knoten) – alle Anweisungsarten.
 *   - Ausdruck (abstrakt, erbt Knoten) – alle Wert liefernden Teile.
 *
 *   - Besitzverhältnisse: Jeder Elternknoten besitzt seine Kinder exklusiv
 *     über std::unique_ptr; Listen von Kindern als std::vector von
 *     unique_ptr. Querverweise (z. B. von einer Variablenreferenz auf ihr
 *     Symbol, von einem Pronomen auf den Bezugsknoten) sind NICHT besitzend
 *     (rohe Zeiger oder Ids) und werden erst von der Semantik gesetzt.
 *
 *   - Annotationsslots (in Ausdruck bzw. relevanten Anweisungen):
 *       * typ          – Typ-Id (vom AST aus nur ein undurchsichtiger
 *                        Verweis; der AST hängt NICHT von der
 *                        Semantik-Komponente ab)
 *       * symbol       – Id des aufgelösten Symbols (Symboltabelle)
 *       * konstante    – optionaler Compile-Zeit-Wert (Konstantenfaltung)
 *       * konvertierung – vermerkte implizite Konvertierung (z. B.
 *                        „String→Zahl“, REQ-SYN-02), damit Codegen sie
 *                        umsetzt.
 *
 *  2. Hilfsstrukturen (keine Knoten, Wertobjekte)
 *
 *   - Bezeichner: Name (UTF-8), Quellbereich.
 *   - PluralSubjekt: Art {DIE_ZWEI, BEIDE, AUSGESCHRIEBEN} + Liste der
 *     Variablen (Anzahl erweiterbar). Bei AUSGESCHRIEBEN („Anna und Paula“)
 *     füllt der Parser die Liste, bei „die zwei“/„beide“ die
 *     Pronomenaufloesung (REQ-LEX-09). Jede Anweisung mit Subjekt trägt
 *     entweder einen Bezeichner oder ein PluralSubjekt; sie wird einmal
 *     ausgeführt.
 *   - Einheit: Originaltext + Kategorie {KM, M, G, KILO, JAHR, WAEHRUNG,
 *     KEINE}. Kein Einfluss auf Rechnungen und Ausgaben; außer JAHR wird
 *     der Wert als `double` gespeichert (REQ-SYN-17).
 *   - Wertnomen: Originaltext, Grundform (Nominativ Singular) und Kategorie
 *     {NUR_ZAHLEN, NUR_TEXT, JEDER_TYP} laut Synonyme.md, Abschnitt 8. Es
 *     bestimmt die Typprüfung der Ausgabe (REQ-SYN-10), den Typ einer
 *     Eingabe (REQ-SYN-18) und das gleichnamige Feld einer Struktur.
 *   - PronomenInfo: Originalwort und Bezugsknoten (von der
 *     Pronomenaufloesung gesetzt). Das Genus wird nicht geprüft
 *     (REQ-LEX-02).
 *   - Ordinal: Zahl ab 1 + Originalwort (REQ-LEX-09).
 *   - Position: Literal oder Bezeichner, Zählung ab 1 (EBNF
 *     list_position).
 *   - FeldInit: Feldname, Wert-Ausdruck, Einheit.
 *   - ParameterAngabe: Ordinal, optionaler Name, optionaler Typ {ZAHL,
 *     GLEITKOMMAZAHL, TEXT, VARIABLE, Strukturname}, Referenz-Flag.
 *   - Rechenart: {SUMME, DIFFERENZ, PRODUKT, QUOTIENT}.
 *   - Vergleichsart: {GROESSER, KLEINER, GROESSER_GLEICH, KLEINER_GLEICH,
 *     GLEICH, UNGLEICH} + Originalwort („länger“/„kürzer“ vergleichen bei
 *     Strings die Länge) + Flag „mit als“ (REQ-SYN-15, REQ-SEM-02).
 *   - Schreibweise der Ausgabe: {NORMAL, GROSS, KLEIN} (REQ-SYN-04).
 *   - Dateimodus: {ANHAENGEN, UEBERSCHREIBEN} (REQ-SYN-06).
 *
 *  3. Ausdrucksknoten
 *
 *   - ZahlLiteral        – Ganzzahl (256 Bit mit Vorzeichen) oder
 *                          Gleitkommazahl (binary256); exakter Dezimalwert
 *                          und Originaltext, weil der Wertebereich erst mit
 *                          dem Zieltyp geprüft wird (REQ-SYN-01). Auch aus
 *                          Zahlwörtern und „minus 3“ (REQ-SYN-14).
 *   - ZeichenketteLiteral – UTF-8-Inhalt nach Auswertung der
 *                          Escape-Sequenzen (REQ-LEX-03). Einen eigenen
 *                          Zeichentyp gibt es nicht ('a' ist ein String).
 *   - InterpolierteZeichenkette – Folge aus Text- und Ausdrucksteilen; vom
 *                          Parser aus einem String-Literal mit Platzhaltern
 *                          erzeugt („<Flurina>“, „<Gelgia durch Flurina>“;
 *                          REQ-SEM-01). Das Ergebnis ist immer ein String.
 *   - VariablenRef       – Bezeichner; Annotation: Symbol. Ein
 *                          großgeschriebenes Wort ohne Anführungszeichen
 *                          ist immer ein Name, nie ein Text.
 *   - QualifizierterName – <Bibliothekname>.<Name> (REQ-MOD-05,
 *                          REQ-SYN-08).
 *   - FeldZugriff        – Basis-Ausdruck + Feldname („Pauls Alter“, „Alter
 *                          von Max“, „sein Alter“; REQ-SYN-11, REQ-LEX-02).
 *                          Ob „Pauls“ Genitiv oder ein eigener Name ist,
 *                          entscheidet die Namensaufloesung.
 *   - PronomenRef        – Pronomen, das für einen Wert oder ein Subjekt
 *                          steht (z. B. „er“ in Beispiel 6); den Bezug
 *                          setzt die Pronomenaufloesung.
 *   - DiesRef            – „dies“ in einer nachgestellten Bedingung: das,
 *                          was die Anweisung ausgibt (REQ-SEM-04).
 *   - ElementZugriff     – einzelnes Element einer Liste (Position), eines
 *                          Arrays (Feld, optional Zeile) oder einer
 *                          Struktur („das Feld Alter der Struktur Paul“);
 *                          EBNF element_ref, field_ref, value_read,
 *                          array_read.
 *   - ListenLiteral      – Elemente als Ausdrücke (list_literal).
 *   - BinaerAusdruck     – Rechenart + linker/rechter Operand (Rechnungen
 *                          und Platzhalter; Punkt vor Strich steckt bereits
 *                          in der Baumform, REQ-SYN-14).
 *   - Negation           – „das Negative von …“ (REQ-SYN-14).
 *   - Verkettung         – „heißt A + B“: Texte aneinanderhängen, ohne zu
 *                          rechnen (EBNF concat_op).
 *   - Vergleich          – Vergleichsart + zwei Operanden; der rechte darf
 *                          fehlen (Beispiel 36), dann ergänzt ihn die
 *                          Semantik nach REQ-SYN-15.
 *   - LogischerAusdruck  – UND/ODER + Operanden.
 *   - ZufallsZahl        – untere/obere Grenze (Literale; ganzzahlig oder
 *                          mit Komma, REQ-SEM-03).
 *   - Funktionsaufruf    – Funktionsname (auch qualifiziert) +
 *                          Argumentliste, je Argument optional der
 *                          Parametername („für Zug.Bus“); Annotation:
 *                          Zuordnung zu den Parametern (REQ-SYN-07).
 *   - WerteRef           – „diese zwei Zahlen“, „diese Zahlen“, „diese zwei
 *                          Texte“, „diese Texte“: Art {ZAHLEN, TEXTE} +
 *                          optionale Anzahl. Steht für alle Parameter, die
 *                          bis dahin definierten Variablen der Funktion und
 *                          die dort sichtbaren Top-Level-Variablen; die
 *                          Semantik setzt sie ein und prüft die Anzahl
 *                          (REQ-SYN-14).
 *   - ImplizitesErgebnis – „das Ergebnis“, „das Produkt“, „diese Summe“ …:
 *                          zuletzt berechneter Wert; Rechenart optional
 *                          (REQ-SYN-14).
 *   - Konvertierung      – expliziter Konvertierungsknoten, den die
 *                          Typpruefung einfügen DARF (Alternative zum
 *                          Annotationsslot; Entscheidung bei der
 *                          Implementierung, der Knoten ist für Codegen
 *                          einfacher).
 *   - FehlerAusdruck     – Platzhalter für einen nicht auswertbaren
 *                          Ausdruck (z. B. String mit unbekannter
 *                          Escape-Sequenz); erzeugt keine Folgefehler.
 *
 *  4. Anweisungsknoten (gruppiert nach EBNF-Abschnitten)
 *
 *   Ein Satz mit „und“ ergibt mehrere Anweisungen nacheinander in derselben
 *   Liste; einen eigenen Knoten gibt es dafür nicht (EBNF statement).
 *
 *   Module / Programmstruktur
 *   - ModulImport        – Modulname (module_import, REQ-MOD-02).
 *   - Einstiegspunkt     – Marker „Dieses Programm wird nur dann
 *                          ausgeführt, …“ (entry_point, REQ-MOD-06).
 *   - Programmende       – program_end: auf oberster Ebene der feste
 *                          Endpunkt, im Block das Ende an dieser Stelle
 *                          (REQ-SEM-07).
 *   - Funktionsende      – function_end: beendet den Aufruf mit dem
 *                          Standardwert des Rückgabetyps (REQ-SEM-07).
 *   - Programm (Wurzel, kein Anweisungsknoten) – DateiId, Modulname, Liste
 *     der Anweisungen bis einschließlich des festen Endpunkts; Index des
 *     Einstiegspunkts (falls vorhanden) und Flag „fester Endpunkt
 *     vorhanden“.
 *
 *   Zuweisungen
 *   - Deklaration        – „X ist ein Text/eine Zahl/eine Gleitkommazahl“
 *                          ohne Wert (type_declaration).
 *   - Zuweisung          – Ziel, Wert-Ausdruck, Einheit, Flag „alt“,
 *                          optionales Wertnomen, Verbgruppe {HEISST, IST,
 *                          HAT_DEN_WERT, HAT_MENGE, WIRD_NUN_UEBERGEBEN}.
 *                          „besitzt den Wert“ gehört zu HAT_DEN_WERT. Die
 *                          Verbgruppe bestimmt den Typ (REQ-SYN-01).
 *                          Flag „istErstzuweisung“ setzt die Semantik.
 *                          Eine Rechnung ohne Klammern („ist Emma + 2“)
 *                          weist erst zu und rechnet dann: Der Parser
 *                          erzeugt eine Zuweisung und je Operation eine
 *                          folgende Berechnung auf dasselbe Ziel; mit
 *                          Klammern steht der BinaerAusdruck im Wert.
 *   - ElementZuweisung   – ElementZugriff als Ziel + Wert + Verbgruppe
 *                          (array_write, list_write, „Das Feld … der
 *                          Struktur … ist …“; REQ-SYN-11 bis REQ-SYN-13).
 *   - Umbenennung        – „hat sie in … umbenannt“: Ziel, neuer Wert;
 *                          wirkt wie „heißt“, der Name der Variable bleibt
 *                          (REQ-SYN-11).
 *   - ListenZuweisung    – list_literal „sind“ Ziel (Beispiel 33).
 *
 *   Strukturen und Arrays
 *   - StrukturDefinition – Typname, Liste der Felder mit Namen wie
 *                          geschrieben (keine Flexion, REQ-SYN-11).
 *   - StrukturInstanz    – Variablenname, Typname (auch qualifiziert),
 *                          Liste von FeldInit.
 *   - FeldAenderung      – „hat seinen Namen in … geändert“: Variable,
 *                          Feldname, neuer Wert.
 *   - ArrayDefinition    – Name, Anzahl der Felder bzw. Zeilen und Spalten,
 *                          Elementart {BUCHSTABEN, ZAHLEN, GANZZAHLEN,
 *                          ZEICHENKETTEN, UNBESTIMMT}; UNBESTIMMT: Typ aus
 *                          der ersten Zuweisung (REQ-SYN-12).
 *
 *   Berechnungen
 *   - Berechnung         – Subjekt (Variable oder ElementZugriff), Ausdruck,
 *                          Flag „und sagt das Ergebnis“, Flag „eigener
 *                          Wert“ („zählt … dazu“, „zieht … ab“). „, und
 *                          dividiert A durch diese Summe“ ergibt eine
 *                          zweite Berechnung mit ImplizitesErgebnis
 *                          (REQ-SYN-14, Beispiel 42).
 *   - ZufallsAnweisung   – Subjekt + ZufallsZahl; gibt die Zahl aus
 *                          (Beispiele 31, 32; REQ-SEM-03).
 *
 *   Ein-/Ausgabe
 *   - Ausgabe            – Subjekt, auszugebender Ausdruck (Wert des
 *                          Subjekts, Feld eines Arrays oder String),
 *                          Wertnomen, Schreibweise, optionale
 *                          nachgestellte Bedingung (REQ-SYN-04,
 *                          REQ-SYN-10, REQ-SEM-04).
 *   - Eingabe            – Zielvariable, Wertnomen, optionaler
 *                          Prompt-String (REQ-SYN-18).
 *   - Frage              – Frager, Gefragter, Fragetext; Annotation:
 *                          erfragte Rechenart (DialogAnalyse, REQ-SEM-01).
 *   - Antwort            – Antwortender, Antworttext, Flags „rechnet es
 *                          aus“ und „merkt sich das Ergebnis“; Verweis auf
 *                          die Frage (setzt DialogAnalyse; er darf fehlen).
 *
 *   Kontrollstrukturen
 *   - Wenn               – geordnete Liste von Zweigen (Bedingung, Körper);
 *                          der letzte darf ohne Bedingung sein („sonst“,
 *                          REQ-SEM-05).
 *   - Schleife           – Körper, Form {WHILE, DO_WHILE}, Art {ZAEHLEN_BIS,
 *                          BEDINGUNG}, bei ZAEHLEN_BIS Laufvariable und
 *                          Grenze (Literal oder VariablenRef), sonst die
 *                          Bedingung; Annotation: automatische
 *                          Schrittweite (REQ-SEM-02).
 *   - SchleifenSteuerung – {WEITER, ABBRUCH}.
 *   - Block              – Körper aus Anführungszeichen mit eigenem
 *                          Quellbereich; darf leer sein (REQ-LEX-06a). Eine
 *                          Einzelaktion steht ebenfalls in einem Block mit
 *                          Flag „Einzelaktion“.
 *
 *   Funktionen
 *   - FunktionsDefinition – Name, Liste der Parameter, Körper. Ohne
 *                          Parameter-Phrase hat sie 0 Parameter.
 *                          Unbenannte Parameter erhalten automatisch Namen
 *                          („A“, „B“ …, REQ-SYN-07). Annotation:
 *                          Parameter- und Rückgabetyp.
 *   - ParameterDeklaration – Anzahl, Parameterart, Liste der
 *                          ParameterAngaben (function_param_decl); der
 *                          Parser überträgt sie in die FunktionsDefinition.
 *   - FunktionsRechnung  – function_arith („zählt … zusammen“): beliebig
 *                          viele Operanden oder WerteRef.
 *   - Rueckgabe          – Rückgabeausdruck (return_stmt).
 *   - AufrufAnweisung    – Funktionsaufruf als Anweisung, optional
 *                          Übergebender, Zielvariable und Wertnomen. Ob in
 *                          „Emma übergibt X …“ X eine Funktion oder eine
 *                          Variable ist, entscheidet die Semantik; bei
 *                          einer Variable wird es eine Zuweisung
 *                          (REQ-SYN-07).
 *
 *   Listen (REQ-SYN-03, REQ-SYN-13)
 *   - ListeAnlegen       – „X ist eine Liste“ (leer).
 *   - ListeUebergeben    – Geber, Empfänger, ListenLiteral.
 *   - ListeWeitergeben   – „übergibt … ihre Liste“: tiefe Kopie; Flag
 *                          „Quelle danach leeren“ (schenkt, vermacht,
 *                          vererbt).
 *   - ListeZeigen        – Quelle, Ziel (gemeinsame Referenz).
 *   - ListeLetztesLoeschen – Listenvariable, Wertnomen.
 *   - ListeHinzufuegen   – Listenvariable, Wert.
 *   - ListeWertHerausnehmen – Listenvariable, Wertnomen, Wert (erstes
 *                          Vorkommen).
 *   - ListePositionHerausnehmen – Listenvariable, Position.
 *   - WertSuchen         – „liest aus … die Zahl …“: Ziel, durchsuchte
 *                          Liste, Array oder Struktur, Wertnomen, Wert.
 *   - ListeStelleLesen   – Ziel, Liste, Position („die Stelle …“).
 *   - ZufallsAuswahlAnweisung – Zielvariable + Listenvariable (Beispiel
 *                          33).
 *
 *   Bewegung (REQ-SYN-16)
 *   - Befoerderung       – Akteur, Ziel (je Variable oder ElementZugriff),
 *                          Betrag, Einheit, optional Verlustangabe (Betrag,
 *                          Einheit, Wertnomen, Flag „immer“).
 *   - Verlust            – Ziel, Betrag, Einheit, Wertnomen.
 *   - Erhoehung          – „wird um … erhöht“: Ziel, Betrag, Einheit.
 *
 *   Dateien (REQ-SYN-06)
 *   - DateiSchreiben     – Dateiname, Dateimodus, Inhalt.
 *   - DateiLesen         – Zielvariable, Dateiname.
 *
 *  5. Fehlerknoten
 *   - FehlerAnweisung    – Platzhalter für eine nicht parsbare Anweisung
 *                          (Fehlererholung, NFR-03). Semantik und Codegen
 *                          überspringen ihn. Damit keine unnötigen
 *                          Folgefehler entstehen, merkt er sich die darin
 *                          genannten Bezeichner; die Semantik meldet sie
 *                          nicht als unbekannt (geplant).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel mit anderen Komponenten
 * ----------------------------------------------------------------------------
 *   - quelle: Quellbereich/Quellposition für jeden Knoten.
 *   - parser: einziger Erzeuger von Knoten (außer der Semantik, die Knoten
 *     ersetzen/einfügen darf).
 *   - semantik: liest und annotiert; löst PronomenRef, PluralSubjekt,
 *     WerteRef und ImplizitesErgebnis auf und trennt Dateinamen von
 *     qualifizierten Namen (REQ-MOD-05).
 *   - codegen: liest nur; erwartet einen vollständig annotierten Baum ohne
 *     unaufgelöste Knoten (sonst interner Fehler).
 *   - ast/AstBesucher, ast/AstAusgabe: Traversierung und Textdump.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *   - Jeder Knoten MUSS einen gültigen Quellbereich haben; Knoten, die von
 *     der Semantik synthetisiert werden (z. B. die automatische Schrittweite
 *     einer Schleife, REQ-SEM-02), übernehmen den Bereich des auslösenden
 *     Knotens.
 *   - Blöcke sind höchstens sechs Ebenen tief (sechs Anführungszeichenarten,
 *     Abschnitt 3.3); rekursive Traversierung ist daher unkritisch. Nur
 *     Platzhalter-Rechnungen und geklammerte Bedingungen können tiefer
 *     werden.
 *   - Knoten aus verschiedenen Modulen werden nie gemischt; jede Datei hat
 *     ein eigenes Programm-Objekt.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *   F-029/F-030/F-031: „sonst“-Zweige, Gleichheit, und/oder und alle
 *          Einzelaktionen gehören zur Grammatik (REQ-SYN-15, REQ-SEM-05).
 *   F-033: Satz mit „und“ → mehrere Anweisungen (EBNF statement).
 *   F-036: Wörter ohne Anführungszeichen sind immer Namen; ein eigener
 *          Knoten für unquotierte Wörter entfällt.
 *   F-045/F-046: Einheiten nach REQ-SYN-17, Wertnomen nach REQ-SYN-10.
 *   F-050/F-052: Parametertypen REQ-SYN-07, implizite Ergebnisse
 *          REQ-SYN-14.
 *   F-055: Umbenennung wirkt wie „heißt“ (REQ-SYN-11).
 *   F-056: Der Arrayname ist beim Schreiben und Lesen Pflicht (REQ-SYN-12).
 *   F-058: tiefe Kopie, nur „zeigt“ teilt die Liste (REQ-SYN-03).
 */

#endif // AST_HPP
