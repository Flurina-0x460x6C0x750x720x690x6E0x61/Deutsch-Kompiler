#ifndef TOKEN_HPP
#define TOKEN_HPP
/**
 * Datei:       include/deutsch/lexer/Token.hpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Definition des Token-Modells, das der Lexer erzeugt und der Parser
 * konsumiert.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Schnittstelle zwischen lexikalischer und syntaktischer Analyse.
 *
 * Grundsatzentscheidung
 * ---------------------
 * Wegen der natürlichsprachlichen Syntax entscheidet der Lexer nicht
 * endgültig, ob ein großgeschriebenes Wort ein Bezeichner ist. Er liefert
 * neutrale Wort-Token (WORT_GROSS / WORT_KLEIN) und hängt die Wortklassen
 * aus dem Wortschatz an. Der Parser entscheidet aus dem Zusammenhang; nur
 * ein WORT_GROSS kann ein Bezeichner sein (REQ-LEX-01). Großgeschriebene
 * Schlüsselwörter, Artikel und Pronomen am Satzanfang („Wenn“, „Das“)
 * erkennt er nach REQ-LEX-01a. Pronomen werden als Token geliefert, nicht
 * verworfen (REQ-LEX-02).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Aufzählung TokenArt
//   WORT_GROSS      – Wort nach dem Muster aus REQ-LEX-01: Großbuchstabe am
//                     Anfang, danach nur Kleinbuchstaben, Ziffern und „_“.
//                     Bezeichner-Kandidat; kann auch ein großgeschriebenes
//                     Grammatikwort sein.
//   WORT_KLEIN      – Wort mit Kleinbuchstaben am Anfang (Schlüsselwort,
//                     Verb, Pronomen, Artikel, Zahlwort, Ordinalzahl ...);
//                     auch Ordinalzahlen ab 13 in Ziffern („13te“,
//                     REQ-LEX-09).
//   ZAHL_GANZ       – Zahl-Literal vom Typ `int`, optional mit Minus direkt
//                     davor und mit Exponent („-8“, „1e5“, „1,5e3“,
//                     REQ-LEX-03).
//   ZAHL_KOMMA      – Zahl-Literal vom Typ `double` („55,8“, „1e-5“,
//                     „1,0e0“, REQ-LEX-03).
//   ZITAT           – roher Inhalt zwischen zwei zusammengehörenden
//                     Anführungszeichen; die Art steht im Feld zitatart. Ob
//                     es ein String, ein Block oder ein Funktionskörper ist,
//                     entscheidet der Parser (Abschnitt 3.3).
//   DATEINAME       – FILE_TOKEN: jede Folge mit innerem Punkt und jeder
//                     Pfad mit Dateiname („Emma.txt“, „/home/a/Emma.txt“,
//                     „Multiplikation.Flurina“; REQ-LEX-05). Ob es ein
//                     Dateiname oder ein qualifizierter Name ist, steht erst
//                     mit den Einbindungen fest (REQ-MOD-05).
//   TERMINATOR      – Punkt, dem Whitespace oder das Dateiende folgt
//                     (REQ-LEX-04).
//   KOMMA           – Satz-/Listenkomma.
//   DOPPELPUNKT     – „:“ (z. B. „antwortet:“, „merkt sich:“, REQ-LEX-10).
//   PLUS, MINUS, STERN, SCHRAEGSTRICH
//                   – Rechenzeichen (calc_op); STERN auch in „3 * 3
//                     Feldern“. MINUS steht für ein „-“, dem nicht direkt
//                     eine Ziffer folgt.
//   KLAMMER_AUF/_ZU – „(“ und „)“ in Bedingungen (REQ-SYN-15).
//   SPITZ_AUF/_ZU, ECKIG_AUF/_ZU
//                   – „<“ „>“ bzw. „[“ „]“: Platzhalter ohne
//                     Anführungszeichen (EBNF placeholder,
//                     calc_placeholder).
//   EINHEIT         – Währungssymbol oder -kürzel („€“, „CHF“) und jede
//                     Einheit, die direkt an einer Zahl steht („5km“,
//                     „5000€“, „5Jahre“; REQ-SYN-17). Nach einem Leerzeichen
//                     sind „km“, „Jahre“ usw. Wort-Token mit der Wortklasse
//                     EINHEIT.
//   DATEIENDE       – Ende des Token-Stroms (Datei bzw. Zitat-Inhalt).
//   FEHLER          – nicht erlaubtes Zeichen oder nicht geschlossenes
//                     Zitat; die Diagnose ist bereits vorgemerkt, der Parser
//                     behandelt das Token wie eine Störung und
//                     synchronisiert.
//   Anmerkungen (REQ-LEX-07) verbraucht der Lexer; dafür gibt es kein Token.
//   „!“ und „?“ sind keine Terminatoren (REQ-LEX-06a); außerhalb von Strings
//   und Anmerkungen kommen sie in keiner Grammatikregel vor und ergeben
//   deshalb ein FEHLER-Token.
//
// Aufzählung Zitatart (REQ-LEX-03, Abschnitt 3.3)
//   DOPPELT "...", EINFACH '...', AKUT ´...´, GRAVIS `...`,
//   DEUTSCH „...“, GUILLEMET »...«
//
// Aufzählung Wortklasse (Bitmenge; ein Wort kann mehreren Klassen angehören,
// z. B. „Kilo“ = Einheit und Schlüsselnomen)
//   PRONOMEN, ARTIKEL, EINHEIT, WERTNOMEN (mit Kategorie: nur Zahlen, nur
//   Text, jeder Typ), SCHLUESSELNOMEN, SCHLUESSELWORT, ORDINALZAHL,
//   ZAHLWORT, VERGLEICHSWORT, PHRASENWORT (kommt in einer Phrase vor).
//
// Struktur Token
//   - art          – TokenArt.
//   - text         – Originaltext als Sicht in die Quelldatei (bei ZITAT:
//                    Inhalt OHNE Anführungszeichen, Escape-Sequenzen und
//                    Platzhalter noch nicht ausgewertet).
//   - normiert     – kleingeschriebene Form des Wortes zum Phrasenvergleich
//                    („Wenn“ → „wenn“); bei anderen Arten leer.
//   - wortklassen  – Bitmenge aus dem Wortschatz.
//   - zitatart     – nur bei ZITAT.
//   - bereich      – Quellbereich (bei ZITAT INKLUSIVE Anführungszeichen;
//                    zusätzlich Startposition des Inhalts für den
//                    Sub-Lexer, siehe Quellposition.hpp).
//   - zahlwert     – bei ZAHL_GANZ eine Ganzzahl, bei ZAHL_KOMMA eine
//                    Gleitkommazahl (beide exakt als Dezimalwert; in 256 Bit
//                    wandelt erst die Semantik um, weil der Wertebereich vom
//                    Typ der Zielvariable abhängt, REQ-SYN-01); bei
//                    Zahlwörtern („zwei“) und Ordinalzahlen der Wert, die
//                    Art bleibt WORT_KLEIN.
//   - nachLeerzeichen – ob vor dem Token ein Leerzeichen stand (nötig z. B.
//                    für „sagt: "…"“, REQ-SYN-18).
//   - nachZeilenumbruch – ob zwischen dem vorigen Token und diesem ein
//                    Zeilenumbruch stand; damit meldet der Parser
//                    Zeilenumbrüche im Satz (REQ-LEX-02a).
//
// Funktion beschreibe(TokenArt) → deutscher Name für Meldungen („Punkt“,
// „String“, „Zahl“, ...).
// Funktion alsText(Token) → Darstellung für Debug-Ausgaben / Tests.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - lexer/Lexer erzeugt Token; lexer/Wortschatz liefert wortklassen.
// - parser verwendet „normiert“ und „wortklassen“ zum Phrasenabgleich und
//   wertet Escape-Sequenzen und Platzhalter eines ZITAT aus, wenn es ein
//   String ist.
// - Token halten Sichten auf den Quelltext; die Quellverwaltung muss daher
//   bis zum Ende des Parsens leben (sie lebt über den gesamten Lauf).

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-014: neutrale Wort-Token; reservierte Wörter sind als Namen verboten
//   (REQ-LEX-01, REQ-LEX-01a).
// - F-016: Pronomen sind eigene Token (REQ-LEX-02).
// - F-018: Dezimaltrenner ist nur das Komma zwischen zwei Ziffern
//   (REQ-LEX-03).
// - F-019: Ganzzahlen mit 256 Bit, Gleitkommazahlen als binary256,
//   Zahlwörter „eins“ bis „zwölf“ (REQ-SYN-01, REQ-LEX-03).
// - F-021 / F-022: sechs Anführungszeichenarten; String oder Block
//   entscheidet der Zusammenhang (REQ-LEX-03, Abschnitt 3.3).
// - F-023: Doppelpunkt und Komma sind eigene Token (REQ-LEX-10).
// - F-024: jede Endung, auch Pfade, ohne Anführungszeichen (REQ-LEX-05).
// - F-027: Der Schrägstrich in den Beispielen trennt Alternativen und ist
//   kein Zeichen der Phrase (REQ-LEX-08); SCHRAEGSTRICH ist nur
//   Rechenzeichen.
// - F-036: Ein Wert in Anführungszeichen ist ein String, ein
//   großgeschriebenes Wort ohne Anführungszeichen ein Name (EBNF value).
// - F-045: Einheiten und Währungen (REQ-SYN-02, REQ-SYN-17).

#endif // TOKEN_HPP
