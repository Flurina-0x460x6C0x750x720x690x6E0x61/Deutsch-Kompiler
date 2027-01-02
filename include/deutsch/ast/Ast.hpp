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
 *  Phrasenvariante. Synonyme Formulierungen (z. B. „berechnet das Produkt“
 *  und „multipliziert“) ergeben denselben Knoten; die ursprüngliche
 *  Formulierung wird nur als Information für Diagnosen mitgeführt.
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
 *       * typ          – Zeiger auf semantik::Typ (vom AST aus nur als
 *                        undurchsichtiger Verweis; der AST hängt NICHT von
 *                        der Semantik-Komponente ab, daher Vorwärtsbezug
 *                        bzw. Typ-Id)
 *       * symbol       – Id des aufgelösten Symbols (Symboltabelle)
 *       * konstante    – optionaler Compile-Zeit-Wert (Konstantenfaltung)
 *       * konvertierung – vermerkte implizite Konvertierung (z. B.
 *                        „String→Zahl per Byte-Summe“, REQ-SYN-02), damit
 *                        Codegen sie umsetzt.
 *
 *  2. Hilfsstrukturen (keine Knoten, Wertobjekte)
 *
 *   - Bezeichner: Name (UTF-8), Quellbereich.
 *   - Einheit: Aufzählung {KM, JAHRE, KILO, EURO, KEINE} + Originaltext
 *     (F-045: vorerst dekorativ, aber gespeichert).
 *   - Wertnomen: Aufzählung der value_nouns {NAMEN, WERT, ALTER, GROESSE,
 *     GEWICHT, REICHWEITE, ERGEBNIS, ZAHL, EINGABE} + Originaltext.
 *     Wird gespeichert, weil es Feldzugriff (F-015), Eingabetyp (F-066) und
 *     Bewegungsziel (F-068) beeinflussen kann.
 *   - PronomenInfo: Originalwort, Genus/Kasus (nur informativ, REQ-LEX-02),
 *     Bezugsknoten (wird von Pronomenaufloesung gesetzt).
 *   - Ordinal: Zahl 1–10 + Originalwort (F-028, F-056).
 *   - Rechenart: {SUMME, DIFFERENZ, PRODUKT, QUOTIENT}.
 *   - Vergleichsart: {GROESSER, KLEINER} sowie vorgesehen (F-030):
 *     {GLEICH, UNGLEICH}; dazu das Originalwort (größer/älter/schwerer ...).
 *   - Schreibweise der Ausgabe: {NORMAL, GROSS, KLEIN} (REQ-SYN-04).
 *   - Dateimodus: {ANHAENGEN, UEBERSCHREIBEN, LESEN} (REQ-SYN-06).
 *
 *  3. Ausdrucksknoten
 *
 *   - ZahlLiteral        – ganzzahlig (int64) oder Komma-Zahl (double),
 *                          Originaltext für exakte Diagnose; Vorzeichen.
 *   - ZeichenketteLiteral – UTF-8-Inhalt ohne Anführungszeichen;
 *                          Anführungszeichenart (doppelt/einfach) vermerkt.
 *   - ZeichenLiteral     – Einzelzeichen für Buchstaben-Arrays (Bsp. 28,
 *                          F-036, F-056).
 *   - VariablenRef       – Bezeichner; Annotation: Symbol.
 *   - UnquotiertesWort   – großgeschriebenes Wort, dessen Deutung (Variable
 *                          oder String) erst die Namensaufloesung entscheidet
 *                          (F-036). Wird von der Semantik durch VariablenRef
 *                          oder ZeichenketteLiteral ersetzt bzw. markiert.
 *   - FeldZugriff        – Basis-Ausdruck + Feldname (aus „sein Alter“,
 *                          Pronomen-Attributzugriff, REQ-LEX-02).
 *   - PronomenRef        – Pronomen, das für einen Wert steht (z. B. „er“
 *                          als Subjekt in Bsp. 6, „sich“); Bezug wird von
 *                          Pronomenaufloesung gesetzt.
 *   - DiesRef            – „dies“ in Bedingungen (F-061).
 *   - ListenLiteral      – Elemente als Ausdrücke (list_literal).
 *   - BinaerAusdruck     – Rechenart + linker/rechter Operand (aus
 *                          calculation_stmt, function_arith, Dialog-
 *                          Interpolation REQ-SEM-01).
 *   - Vergleich          – Vergleichsart + zwei Operanden (condition).
 *   - LogischerAusdruck  – UND/ODER + Operanden (VORGESEHEN, F-030; wird
 *                          erst nach Klärung vom Parser erzeugt).
 *   - ZufallsZahl        – untere/obere Grenze (Literale), Annotation:
 *                          effektiver Bereich, ggf. gefaltete Konstante
 *                          (REQ-SEM-03, F-063).
 *   - ZufallsAuswahl     – Listenausdruck (wählt ... aus).
 *   - Funktionsaufruf    – Funktionsname + Argumentliste; Annotation:
 *                          gewählte Überladung (F-050, F-051).
 *   - ParameterRef       – „diese zwei Zahlen“/„diese Zahlen“ (wird in der
 *                          Semantik zu den konkreten Parametern expandiert).
 *   - ImplizitesErgebnis – „das Ergebnis“/„das Produkt“/„die Summe“ ...
 *                          als Rückgabewert (F-052); Rechenart optional.
 *   - InterpolierteZeichenkette – Folge aus Text- und Ausdrucksteilen;
 *                          entsteht ausschließlich durch die DialogAnalyse
 *                          (REQ-SEM-01), nie direkt durch den Parser.
 *   - Konvertierung      – expliziter Konvertierungsknoten, den die
 *                          Typpruefung einfügen DARF (Alternative zum
 *                          Annotationsslot; Entscheidung bei der
 *                          Implementierung: Einfügen eines Knotens ist für
 *                          Codegen einfacher).
 *
 *  4. Anweisungsknoten (gruppiert nach EBNF-Abschnitten)
 *
 *   Module / Programmstruktur
 *   - ModulImport        – Modulname (module_import, F-003, F-027).
 *   - Einstiegspunkt     – Marker „Dieses Programm wird nur dann
 *                          ausgeführt, ...“ (entry_point, F-006, F-069).
 *   - Programm (Wurzel, kein Anweisungsknoten) – DateiId, Modulname,
 *     Liste der Anweisungen; Index des Einstiegspunkts (falls vorhanden),
 *     damit die Semantik „Code vor/nach dem Marker“ unterscheiden kann.
 *
 *   Zuweisungen
 *   - Zuweisung          – Ziel (Bezeichner, ggf. Artikel), Wert-Ausdruck,
 *                          Einheit, „alt“-Flag, Wertnomen, Verb
 *                          {HEISST, IST, HAT_DEN_WERT, HAT_MENGE,
 *                          WIRD_NUN_UEBERGEBEN, BESITZT (F-034)}. Ein
 *                          Flag „istErstzuweisung“ setzt die Semantik.
 *   - Umbenennung        – Ziel, Pronomen, neuer Name/String (F-055).
 *   - ListenZuweisung    – list_literal „sind“ Ziel (Bsp. 33).
 *
 *   Strukturen und Arrays
 *   - StrukturDefinition – Typname, Liste der Felder (Bezeichner + Artikel
 *                          als Original; F-028, F-040).
 *   - StrukturInstanz    – Variablenname, Typname, Liste von FeldInit
 *                          (Feldname, Wert-Ausdruck, Einheit, Form
 *                          {BESITZT, PRONOMEN_IST, HAT_VON}).
 *   - FeldAenderung      – Variable, Pronomen, Feldname, neuer Wert
 *                          (struct_field_reassign).
 *   - ArrayDefinition    – Name, Zeilen, Spalten, Elementart
 *                          {BUCHSTABEN, ZAHLEN, UNBESTIMMT} (F-056).
 *   - ArraySchreiben     – Feld-Ordinal, Zeilen-Ordinal, Wert, optional
 *                          Zielarray (fehlt in der EBNF; wird von der
 *                          Namensaufloesung ergänzt, F-056).
 *
 *   Berechnungen
 *   - Berechnung         – Subjekt (Ergebnisvariable), BinaerAusdruck,
 *                          Flag „und sagt das Ergebnis“ (F-044).
 *   - ZufallsAnweisung   – Subjekt + ZufallsZahl; Flag „ausgeben“
 *                          (Bsp. 31, F-063).
 *
 *   Ein-/Ausgabe
 *   - Ausgabe            – Sprecher, auszugebender Ausdruck (Default:
 *                          Wert des Sprechers), Wertnomen, Pronomen,
 *                          Schreibweise (REQ-SYN-04), optionale
 *                          nachgestellte Bedingung (inline_condition,
 *                          F-061), Verbform {SAGT, GIBT_AUS, RUFT, ...}.
 *   - Eingabe            – Zielvariable, Wertnomen (bestimmt Typ, F-066),
 *                          optionaler Prompt-String.
 *   - Frage              – Frager, Gefragter, Fragetext (A fragt B: "...").
 *   - Antwort            – Antwortender, Antworttext, Flag „rechnet es
 *                          aus“ (REQ-SEM-01), Verweis auf zugehörige Frage
 *                          (setzt DialogAnalyse).
 *
 *   Kontrollstrukturen
 *   - Wenn               – Bedingung, Dann-Block (Liste von Anweisungen),
 *                          vorgesehen: Sonst-Zweige (F-030, F-031).
 *   - Schleife           – Körper (Liste), Art {ZAEHLSCHLEIFE_BIS,
 *                          BEDINGUNG_KLEINER}, Laufvariable, Grenze
 *                          (Ausdruck; Literal laut EBNF, F-060), Flag
 *                          „Körper war Block“ vs. Einzelaktion.
 *   - Block              – Hilfsknoten für "..."-Blöcke mit eigenem
 *                          Quellbereich (Diagnose „leerer Block“, F-026).
 *
 *   Funktionen
 *   - FunktionsDefinition – Name, Parameterliste (Namen; automatisch
 *                          Zahl1, Zahl2 ... bei fehlender Benennung,
 *                          REQ-SYN-07), Körper (Liste von Anweisungen),
 *                          angegebene Arität. Annotation: inferierte
 *                          Parameter-/Rückgabetypen bzw. Instanzen (F-050).
 *   - ParameterDeklaration – nur als Zwischenform im Körper (wird vom
 *                          Parser in FunktionsDefinition übernommen;
 *                          doppelte/späte Deklaration → Fehler).
 *   - FunktionsRechnung  – function_arith; wie Berechnung, aber Ziel ist
 *                          die implizite Ergebnisvariable (F-052).
 *   - Rueckgabe          – Rückgabeausdruck (return_stmt).
 *   - AufrufAnweisung    – Funktionsaufruf als Anweisung; optional
 *                          Zielvariable („und merkt sich ...“) und
 *                          Wertnomen (F-052).
 *
 *   Listen
 *   - ListeUebergeben    – Geber, Empfänger, ListenLiteral (Deep Copy).
 *   - ListeZeigen        – Quelle, Ziel (Referenz, REQ-SYN-03).
 *   - ListeLetztesLoeschen, ListeHinzufuegen (Wert), ListeHerausnehmen
 *     (Wert, Pronomen) – jeweils Listenvariable.
 *   - ZufallsAuswahlAnweisung – Zielvariable + Listenvariable (Bsp. 33).
 *
 *   Bewegung
 *   - Befoerderung       – Akteur, Ziel, Betrag, Einheit, optional
 *                          Verlust (Betrag, Einheit, Wertnomen) (F-068).
 *   - Verlust            – Akteur, Betrag, Einheit, Wertnomen.
 *
 *   Dateien
 *   - DateiSchreiben     – Dateiname (FILE_TOKEN-Text), Modus
 *                          {ANHAENGEN, UEBERSCHREIBEN}, Inhalt.
 *   - DateiLesen         – Zielvariable, Dateiname.
 *
 *  5. Fehlerknoten
 *   - FehlerAnweisung    – Platzhalter für eine nicht parsbare Anweisung
 *                          (Fehlererholung, F-074). Semantik und Codegen
 *                          überspringen ihn; seine Existenz verhindert
 *                          Folgefehler wie „Variable unbekannt“ nicht
 *                          vollständig – daher merkt die Semantik sich, dass
 *                          das Programm Parserfehler hatte, und unterdrückt
 *                          Folgefehler für in FehlerAnweisungen genannte
 *                          Bezeichner.
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel mit anderen Komponenten
 * ----------------------------------------------------------------------------
 *   - quelle: Quellbereich/Quellposition für jeden Knoten.
 *   - parser: einziger Erzeuger von Knoten (außer DialogAnalyse und
 *     Typpruefung, die Knoten ersetzen/einfügen dürfen).
 *   - semantik: liest und annotiert; ersetzt UnquotiertesWort,
 *     PronomenRef, ParameterRef, ImplizitesErgebnis durch aufgelöste
 *     Formen bzw. setzt deren Bezüge.
 *   - codegen: liest nur; erwartet einen vollständig annotierten Baum ohne
 *     unaufgelöste Knoten (UnquotiertesWort usw. → interner Fehler).
 *   - ast/AstBesucher, ast/AstAusgabe: Traversierung und Textdump.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle und Fehlerbedingungen
 * ----------------------------------------------------------------------------
 *   - Jeder Knoten MUSS einen gültigen Quellbereich haben; Knoten, die von
 *     der Semantik synthetisiert werden (z. B. automatisches Inkrement der
 *     Zählschleife, REQ-SEM-02), übernehmen den Bereich des auslösenden
 *     Knotens.
 *   - Tiefe des Baums ist begrenzt (Blöcke nicht verschachtelbar, F-021),
 *     rekursive Traversierung ist daher unkritisch.
 *   - Knoten aus verschiedenen Modulen werden nie gemischt; jede Datei hat
 *     ein eigenes Programm-Objekt.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *   F-029/F-030/F-031: Wenn mit Sonst-Zweigen, Gleichheit und logischen
 *          Verknüpfungen – Knoten vorgesehen, Erzeugung erst nach Klärung.
 *   F-033: Satzverkettung mit „und“ – würde mehrere Anweisungen aus einem
 *          Satz erzeugen (kein eigener Knoten nötig).
 *   F-036: UnquotiertesWort existiert nur wegen dieser offenen Frage; bei
 *          Entscheidung (b) entfällt der Knoten (immer VariablenRef).
 *   F-045/F-046: Einheit und Wertnomen werden vorsorglich gespeichert.
 *   F-050/F-052: Annotationen für Funktionsinstanzen und implizite
 *          Ergebnisse.
 *   F-055: Umbenennung – Semantik offen, Knoten trotzdem vorhanden.
 *   F-056: Zielarray in ArraySchreiben optional.
 *   F-058: Kopier-/Referenz-Kennzeichnung an Zuweisungen und
 *          Listenoperationen (Annotation „istReferenz“).
 */

#endif // AST_HPP
