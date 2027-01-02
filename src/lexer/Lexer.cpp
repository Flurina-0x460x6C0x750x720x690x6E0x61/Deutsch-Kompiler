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
// 0. Whitespace überspringen (Leerzeichen, Tab, CR, LF; REQ-LEX-02).
//    Position fortschreiben (Zeile/Spalte inkrementell mitführen, CRLF als
//    ein Umbruch). Flag nachWhitespace für das folgende Token setzen.
//    Kommentare (F-025, z. B. „#“ bis Zeilenende) – erst nach Klärung
//    aktivieren; bis dahin ist „#“ ein unerwartetes Zeichen.
//
// 1. Dateiende → DATEIENDE.
//
// 2. Punkt „.“ (REQ-LEX-04)
//    - Folgt Whitespace oder Dateiende → TERMINATOR.
//    - Sonst: Punkt ist Teil eines Tokens. In der Praxis tritt das nur in
//      Dateinamen (siehe 5) und – falls zugelassen – in Dezimalzahlen
//      (F-018) auf; beides wird schon im jeweiligen Wort-/Zahlzweig
//      verarbeitet. Ein alleinstehender Punkt ohne Folgewhitespace (z. B.
//      „Ende.Weiter“) → Fehler E-LEX-001 mit Hinweis auf fehlendes
//      Leerzeichen.
//    - Im Zitatmodus Anweisungsblock/Funktionskörper gilt dieselbe Regel;
//      das Blockende wirkt zusätzlich als Terminator (REQ-LEX-06) – das
//      entscheidet aber der Parser (letzte Anweisung ohne Punkt).
//
// 3. Ziffer oder „-“ direkt gefolgt von Ziffer → Zahl
//    - Ziffern lesen. Folgt „,“ UND unmittelbar danach eine Ziffer (kein
//      Whitespace) → Dezimalzahl, Nachkommaziffern lesen → ZAHL_KOMMA.
//      Sonst ZAHL_GANZ; das Komma wird als eigenes KOMMA-Token gelesen
//      (Listenkomma). So wird „55, 55,8 und 4“ zu 55 , 55,8 und 4 (F-018).
//    - Folgt „.“ + Ziffer (z. B. „55.8“) → Fehler E-LEX-004 mit Hinweis
//      „Dezimaltrenner ist das Komma“ (F-018 (a)).
//    - Wertebereich: Ganzzahl in 64 Bit mit Vorzeichen parsen
//      (std::from_chars); Überlauf → E-LEX-005 (F-019). Kommazahl: Komma
//      durch Punkt ersetzen und mit std::from_chars als double lesen
//      (locale-unabhängig!).
//    - Direkt angehängtes „€“ („5000€“) wird NICHT Teil der Zahl; die
//      Schleife endet an „€“, das als EINHEIT_SYMBOL folgt (F-045).
//    - Direkt angehängte Buchstaben („100km“) → Fehler oder Aufteilung
//      (Vorschlag: Fehler mit Hinweis „Leerzeichen zwischen Zahl und
//      Einheit“).
//
// 4. Anführungszeichen " bzw. '
//    - Bis zum nächsten gleichen Anführungszeichen lesen (mehrzeilig
//      erlaubt, F-020; keine Escape-Sequenzen bis zur Klärung).
//    - Token ZITAT_DOPPELT bzw. ZITAT_EINFACH mit dem rohen Inhalt und der
//      Startposition des Inhalts (für den Sub-Lexer).
//    - Moduswächter: Im Modus Anweisungsblock ist " verboten (Blöcke nicht
//      verschachtelbar, F-021), im Modus Funktionskörper ist ' verboten
//      (F-022). Da der Block-/Körperinhalt bereits durch das äußere Zitat
//      begrenzt wurde, kann ein verbotenes Zeichen hier eigentlich nur
//      auftreten, wenn der äußere Lexer das Ende zu früh gefunden hat –
//      deshalb ist die WICHTIGERE Prüfung im äußeren Lexer: Endet ein
//      '...'-Zitat direkt nach „Zahl“ und folgt unmittelbar ein Bezeichner
//      + ' (Muster aus Beispiel 23: „Zahl 'Emma' und“), gezielte Meldung
//      E-SYN-003 statt eines unverständlichen Folgefehlers.
//    - Nicht geschlossenes Anführungszeichen → E-LEX-002 an der Position
//      des öffnenden Zeichens; Token bis Dateiende, damit der Parser
//      weiterarbeiten kann.
//    - Typografische Anführungszeichen („ “ ” » « ‚ ‘ ’) → E-LEX-003.
//
// 5. Großbuchstabe → Wort (Bezeichner-Kandidat, REQ-LEX-01)
//    - Folgezeichen nach utf8::istBezeichnerFolge (F-013).
//    - Dateinamen-Sonderfall (REQ-LEX-05): Folgt unmittelbar „.txt“ und
//      danach kein Buchstabe/keine Ziffer → DATEINAME „<Wort>.txt“. Weitere
//      Endungen erst nach F-024. Damit wird „Emma.txt notiert“ korrekt
//      erkannt, während „Emma. Paul“ (Punkt + Leerzeichen) ein Terminator
//      bleibt.
//    - Sonst WORT_GROSS mit normierter Form und Wortklassen.
//
// 6. Kleinbuchstabe → WORT_KLEIN
//    - Analog; Wortklassen (Pronomen, Artikel, …) aus dem Wortschatz.
//      Pronomen werden NICHT verworfen (F-016 (a)); der Parser überspringt
//      sie, wo sie nicht erwartet werden.
//    - Zahlwörter („zwei“) erhalten zahlwert (F-019).
//    - Sonderfall „km“, „kilo“ → Wortklasse EINHEIT.
//
// 7. Satzzeichen: „,“ → KOMMA, „:“ → DOPPELPUNKT, „*“ → STERN,
//    „/“ → SCHRAEGSTRICH, „-“ (nicht vor Ziffer) → MINUS, „€“ →
//    EINHEIT_SYMBOL.
//
// 8. Alles andere → E-LEX-001 „Unerwartetes Zeichen“, Token FEHLER, ein
//    Codepoint weiter (Fehlererholung).

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - „Wir sind zusammen 45.“ innerhalb eines Strings: Strings sind Zitat-
//   Token, deren Inhalt der Lexer nicht interpretiert – der Punkt ist kein
//   Terminator.
// - „"...".“ – Punkt nach schließendem Anführungszeichen, gefolgt von
//   Zeilenumbruch → TERMINATOR (Beispiel 11).
// - Fehlender Terminator am Dateiende (Beispiel 26): der Lexer meldet
//   nichts; der Parser erkennt DATEIENDE statt TERMINATOR und meldet
//   W-LEX-001 (F-026).
// - Phrase „eine Liste. Auf der Liste stehen die Zahlen“: Der Punkt wird
//   regulär als TERMINATOR gelext; der Parser behandelt den Sonderfall
//   (F-023).
// - Minus: „-8“ → ZAHL_GANZ −8; „- 8“ → MINUS, ZAHL_GANZ 8 (Parser meldet
//   Fehler, F-019).
// - Zahl direkt vor „.txt“? („2.txt“) – keine gültige Datei (Bezeichner
//   muss groß beginnen) → Fehler.
// - Sehr lange Zeilen/Wörter: keine Begrenzung nötig.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-013 (Zeichen), F-016 (Pronomen), F-018 (Komma/Punkt), F-019
//   (Wertebereich/Minus/Zahlwörter), F-020 (Escapes), F-021/F-022
//   (Zitate), F-023, F-024 (Dateinamen), F-025 (Kommentare), F-026,
//   F-045 („€“, „100km“).
