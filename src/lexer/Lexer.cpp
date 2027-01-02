/**
 * Datei:       src/lexer/Lexer.cpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Implementierung des Lexers (Schnittstelle siehe
 * include/deutsch/lexer/Lexer.hpp). Handgeschriebener, zeichenweiser
 * Scanner über Unicode-Codepoints; keine Generatoren (flex o. ä.), keine
 * regulären Ausdrücke zur Laufzeit.
 */

#include "deutsch/lexer/Lexer.hpp"

// =============================================================================
// Algorithmen / Ablauf – Hauptschleife naechstesToken()
// =============================================================================
//
// 0. Leerraum (REQ-LEX-02a)
//    - Position fortschreiben (Zeile/Spalte ab 1, Spalten in Codepoints,
//      Tabulator = eine Spalte, CRLF und LF = ein Umbruch; NFR-02). Flags
//      nachLeerzeichen und nachZeilenumbruch für das nächste Token setzen.
//    - Leerraum am Zeilenende wird ignoriert; vor dem Melden wird deshalb
//      geprüft, ob in der Zeile noch etwas folgt.
//    - Leerraum am Zeilenanfang wird innerhalb von Blöcken und
//      Funktionskörpern (INNERHALB_ZITAT) als Einrückung ignoriert, in
//      beliebiger Anzahl und gemischt. Die Ausnahme für Leerzeichen gilt
//      laut Spezifikation nur innerhalb von Anführungszeichen.
//    - Sonst ist genau ein Leerzeichen erlaubt, auch zwischen zwei Sätzen.
//      Je Leerraumfolge gibt es höchstens eine Meldung, und zwar für das
//      erste überzählige Zeichen: FEHLER_ZU_VIELE_LEERZEICHEN oder
//      FEHLER_TABULATOR, mit der Spalte dieses Zeichens. Überzählig ist
//      jeder Tabulator und jedes Leerzeichen, das nicht am Anfang der Folge
//      steht.
//    - Ein Zeilenumbruch im Satz ist ein Fehler, den der Parser meldet
//      (FEHLER_ZEILENUMBRUCH_IM_SATZ); er kennt den Satzanfang.
//
// 1. Dateiende → DATEIENDE.
//
// 2. Anmerkung (REQ-LEX-07): Folgt am Satzanfang auf das Wort „Anmerkung“
//    direkt „:“, wird kein Token erzeugt:
//    - Steht danach in derselben Zeile ein öffnendes Anführungszeichen (eine
//      der sechs Arten), ist sie mehrzeilig: bis zum zugehörigen
//      schließenden Zeichen lesen; danach ist ein Punkt Pflicht, sonst
//      Syntaxfehler.
//    - Sonst gehört der Rest der Zeile dazu; er darf leer sein.
//    - Innerhalb einer Anmerkung ist jedes Zeichen erlaubt (REQ-FILE-05).
//
// 3. Punkt „.“ (REQ-LEX-04)
//    - Folgt Leerzeichen, Tabulator, Zeilenumbruch oder Dateiende →
//      TERMINATOR. Ein Tabulator dahinter beendet den Satz ebenfalls, ist
//      aber ein Fehler, wenn in der Zeile noch etwas folgt (siehe 0).
//    - Sonst ist er Teil eines DATEINAME (siehe 4), auch am Anfang eines
//      relativen Pfads („./“, „../“).
//    - Am Ende des Inhalts eines Blocks oder Funktionskörpers gilt das Ende
//      des Inhalts wie das Dateiende.
//
// 4. DATEINAME (REQ-LEX-05) – wird vor Zahl und Wort geprüft
//    - Vorausschau ab einem Wort-, Ziffern-, Pfad- oder Punktanfang: Enthält
//      die Folge bis zum nächsten Leerraum einen Punkt, dem unmittelbar kein
//      Leerraum und kein Ende folgt, ist sie ein DATEINAME. Der Name darf
//      beliebig beginnen (klein, Ziffer, Pfad); die Endung ist Pflicht,
//      welche es ist, ist egal.
//    - „\ “ (Backslash, Leerzeichen) ist ein Leerzeichen im Namen; ein
//      Leerzeichen ohne „\“ beendet das Token. Ein Punkt am Ende, dem
//      Leerraum folgt, gehört nicht dazu. Ebenso beenden Komma,
//      Doppelpunkt, Anführungszeichen und Klammern das Token (Vorschlag;
//      die Spezifikation nennt nur das Leerzeichen).
//    - Pfadtrenner unter Linux ist „/“; der ganze Pfad ist ein Token.
//    - „Multiplikation.Flurina“ und „Zug.Hallo“ sind hier ebenfalls
//      DATEINAME; die Unterscheidung vom qualifizierten Namen folgt später
//      (REQ-MOD-05).
//    - Ein vergessenes Leerzeichen nach dem Punkt („5.Anna ...“) und ein
//      Dezimalpunkt („55.8“) ergeben damit ebenfalls ein DATEINAME-Token;
//      der Parser meldet dort einen Syntaxfehler. Eine eigene Meldung dafür
//      legt die Spezifikation nicht fest.
//
// 5. Ziffer oder „-“ direkt gefolgt von einer Ziffer → Zahl (REQ-LEX-03)
//    - Aufbau: [„-“] Ziffern [„,“ Ziffern] [(„e“|„E“) [„-“|„+“] Ziffern],
//      ohne Leerraum. Ein Komma ist nur Dezimaltrenner, wenn direkt davor
//      und dahinter eine Ziffer steht; sonst ist es ein KOMMA-Token
//      („55, 55,8 und 4“ → 55 , 55,8 und 4).
//    - Weitere Kommas ohne Leerzeichen („1,2,4“) gehören zur Zahl, werden
//      nicht gespeichert („1,24“) und ergeben eine Warnung:
//      WARNUNG_ZAHL_MIT_MEHREREN_KOMMAS.
//    - Art: Ohne Exponent ZAHL_KOMMA, wenn ein Dezimalkomma vorkommt. Mit
//      Exponent ZAHL_KOMMA, wenn die Zahl mehr Nachkommastellen hat, als der
//      Exponent angibt, oder wenn der Exponent kleiner als 0 ist (1,0e0;
//      1,00e1; 1e-5), sonst ZAHL_GANZ (1e5; 1,0e1; 1,5e3).
//    - Der Wert wird exakt dezimal gespeichert (Ziffern und Exponent). Den
//      Wertebereich prüft die Semantik, weil er vom Typ der Zielvariable
//      abhängt (1e80 ist in einer `double`-Variable gültig, REQ-SYN-01).
//    - Direkt angehängte Einheit („5g“, „5km“, „5Kilo“, „5Jahre“, „5000€“,
//      „1e5m“): Die Zahl endet davor, die Einheit wird ein eigenes
//      EINHEIT-Token. Keine Einheit beginnt mit „e“ oder „E“.
//    - Ziffern mit Ordinalendung („13te“, „13ten“, „13ter“, „13tes“) →
//      WORT_KLEIN mit der Wortklasse ORDINALZAHL (REQ-LEX-09).
//    - Andere direkt angehängte Buchstaben („5x“) passen zu keiner Regel →
//      zwei Token; der Parser meldet den Syntaxfehler.
//    - „-“ nicht direkt vor einer Ziffer → MINUS. In einer Rechnung ohne
//      Leerzeichen („<A -2>“) deutet der Parser das Vorzeichen als
//      Rechenzeichen (geplant).
//
// 6. Anführungszeichen → ZITAT (REQ-LEX-03, Abschnitt 3.3)
//    - Öffnend/schließend: " ", ' ', ´ ´, ` `, „ “, » «.
//    - Bis zum schließenden Zeichen derselben Art lesen; Zeilenumbrüche
//      sind erlaubt. Ein „\“ nimmt das folgende Zeichen von der Suche aus.
//    - Der Inhalt bleibt roh. Zeichen, Leerraum und Escape-Sequenzen darin
//      prüft der Lexer hier nicht: Ist das Zitat ein Block oder ein
//      Funktionskörper, lext der Sub-Lexer den Inhalt; ist es ein String,
//      wertet der Parser die Escape-Sequenzen und Platzhalter aus, und
//      jedes Zeichen und jeder Leerraum bleibt erhalten.
//    - Nicht geschlossen → Fehler an der Position des öffnenden Zeichens
//      (Text in der Spezifikation noch nicht festgelegt), Token FEHLER bis
//      zum Dateiende. Die Spezifikation stuft ihn als Syntaxfehler ein
//      (REQ-FILE-05); entsprechend eine nicht geschlossene Klammer, die der
//      Parser meldet.
//
// 7. Großbuchstabe → WORT_GROSS (REQ-LEX-01)
//    - Erstes Zeichen A–Z, Ä, Ö, Ü, ẞ; danach nur a–z, ä, ö, ü, ß, Ziffern
//      und „_“. Keine Unicode-Normalisierung.
//    - Währungskürzel aus lauter Großbuchstaben („CHF“) werden vorher im
//      Wortschatz nachgeschlagen → EINHEIT (Synonyme.md, Abschnitt 10).
//    - Ein Großbuchstabe im Wortinneren („HAllo“) passt nicht zum Muster und
//      beendet das Wort; ohne Leerraum folgende Wörter meldet der Parser als
//      Syntaxfehler.
//    - Das Genitiv-„s“ trennt der Lexer nicht ab („Pauls“ bleibt ein
//      Wort); ob es „Paul“ + „s“ ist, entscheidet sich an den bekannten
//      Variablen (REQ-LEX-09).
//
// 8. Kleinbuchstabe → WORT_KLEIN
//    - Wortklassen (Pronomen, Artikel, Einheit ...) aus dem Wortschatz.
//      Pronomen werden nicht verworfen (REQ-LEX-02).
//    - Zahlwörter „eins“ bis „zwölf“ und Ordinalzahlen erhalten zahlwert.
//
// 9. Satzzeichen: KOMMA, DOPPELPUNKT, PLUS, MINUS, STERN, SCHRAEGSTRICH,
//    KLAMMER_AUF/_ZU, SPITZ_AUF/_ZU, ECKIG_AUF/_ZU. Währungssymbole
//    (Kategorie Sc) → EINHEIT.
//
// 10. Alles andere → Token FEHLER, ein Codepoint weiter. Zeichen, die es im
//     Deutschen nicht gibt (REQ-FILE-05), ergeben je Zeichen
//     FEHLER_ZEICHEN_NICHT_ERLAUBT. Die Prüfung gehört in den Lexer, weil
//     erst beim Zerlegen in Strings, Blöcke und Anmerkungen feststeht, wo
//     jedes Zeichen erlaubt ist. Erlaubte Satzzeichen ohne Bedeutung in der
//     Grammatik („!“, „?“, „;“) meldet der Parser als Syntaxfehler.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - „Wir sind zusammen 45.“ innerhalb eines Strings: Der Punkt ist Teil des
//   ZITAT-Inhalts und kein Terminator.
// - „"...".“ – Punkt nach dem schließenden Anführungszeichen, gefolgt von
//   einem Zeilenumbruch → TERMINATOR (Beispiel 11).
// - Fehlender Punkt am Block- oder Dateiende: Der Lexer meldet nichts; der
//   Parser erkennt DATEIENDE statt TERMINATOR und meldet
//   FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT (REQ-LEX-06, REQ-LEX-06a).
// - „-8“ → ZAHL_GANZ −8; „- 8“ → MINUS, ZAHL_GANZ 8. Als Literal ist die
//   zweite Form ungültig (number_literal ohne Whitespace), in einer
//   Rechnung ist sie ein Rechenzeichen.
// - „+5“ ist im Quelltext kein Literal (PLUS, ZAHL_GANZ); ein führendes „+“
//   gilt nur in Zahl-Strings und Eingaben (REQ-SYN-02, REQ-SYN-18).
// - „2.txt“ ist ein gültiger Dateiname (REQ-LEX-05).
// - „5.“ am Satzende: Zahl und TERMINATOR, da dem Punkt Leerraum folgt.
// - Ein UTF-8-BOM hat schon die Komponente quelle/vorpruefung übersprungen
//   (REQ-FILE-06).
// - Diagnosen werden nur vorgemerkt; der Parser verwirft alle, die hinter dem
//   Programm- bzw. Funktionsende liegen (REQ-SEM-07). Im ignorierten Text
//   zählen nur die Anführungszeichen, damit das Blockende gefunden wird.
// - Sehr lange Zeilen/Wörter: keine Begrenzung nötig.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-013: Zeichenvorrat der Bezeichner (REQ-LEX-01).
// - F-016: Pronomen als Token (REQ-LEX-02).
// - F-018: Komma als Dezimaltrenner, Punkt nicht; „1,2,4“ mit Warnung
//   (REQ-LEX-03).
// - F-019: Vorzeichen, Exponent, Zahlwörter, 256 Bit (REQ-LEX-03,
//   REQ-SYN-01).
// - F-020: Escape-Sequenzen und mehrzeilige Strings (REQ-LEX-03).
// - F-021 / F-022: sechs Zitatarten, verschachtelbar (Abschnitt 3.3).
// - F-023: Die Listenphrase enthält keinen Punkt mehr, sondern ein Komma
//   (REQ-LEX-10).
// - F-024: Dateinamen und Pfade (REQ-LEX-05).
// - F-025: nur „Anmerkung:“ (REQ-LEX-07); „#“ ist kein Kommentarzeichen.
// - F-026: fehlender Punkt ist ein Fehler (REQ-LEX-06a).
// - F-045: „100km“ und „5000€“ sind gültig (REQ-SYN-17).
