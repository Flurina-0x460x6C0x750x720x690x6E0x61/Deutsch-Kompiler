/**
 * @file Zeichenkette.cpp
 * @brief Komponente: Laufzeitbibliothek – Texte (Typ „str“).
 *
 * Verantwortung:
 *   Darstellung und Operationen für Strings zur Laufzeit: Erzeugung aus
 *   Literalen und Zahlen, Umwandlung String → Zahl (REQ-SYN-02),
 *   Groß-/Kleinschreibung (REQ-SYN-04), Rechnen mit Texten (REQ-SYN-14),
 *   Vergleich (REQ-SYN-15).
 *
 * Rolle in der Pipeline:
 *   Wird vom generierten Code und von Ausgabe/Eingabe/Datei/Liste genutzt.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Textobjekt: Objektkopf (Speicher.cpp) + Länge in Bytes + UTF-8-Bytes.
// Texte sind unveränderlich; jede „Änderung“ erzeugt ein neues Objekt.
// Dadurch ist das Teilen eines Textes zwischen Variablen immer sicher. Auch
// ein Buchstabe ist ein Text (REQ-LEX-03).
//
// Funktionen (siehe Laufzeit.hpp):
//   - deu_text_aus_literal(Bytes, Länge)
//   - deu_text_aus_int(a): Dezimaldarstellung (2 → „2“, REQ-SYN-02).
//   - deu_text_aus_double(a): Dezimalkomma, kürzeste Darstellung, die
//     denselben Wert ergibt, ganzzahlige Werte mit „,0“ („1,25“, „5,0“;
//     REQ-SYN-18). Eigene Umsetzung für binary256.
//   - deu_text_zu_int(Ziel, Text, Warnen), deu_text_zu_double(...): siehe
//     „String → Zahl“.
//   - deu_text_gross(Text), deu_text_klein(Text): neue Texte (REQ-SYN-04).
//   - deu_text_verketten(Text, Text): ohne Leerzeichen dazwischen.
//   - deu_text_rechne(Rechenart, Links, Art, Rechts, Art, Warnen): Rechnung
//     mit mindestens einem Text, deren Ergebnis in einem Text gespeichert
//     wird; siehe „Rechnen mit Texten“. Art ist INT, DOUBLE oder TEXT.
//   - deu_text_gleich(Text, Text): „gleich“/„ungleich“, Byte für Byte, ohne
//     Umwandlung und ohne Unicode-Normalisierung.
//   - deu_text_laenge(Text): für „länger“/„kürzer“; "" hat die Länge 0. Die
//     Spezifikation nennt die Länge nur für ASCII-Texte; geplant sind
//     Codepoints, nicht Bytes.
//   „größer“, „kleiner“ und ihre übrigen Synonyme wandeln Strings mit
//   deu_text_zu_* in Zahlen um (REQ-SYN-15).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – String → Zahl (REQ-SYN-02)
// ---------------------------------------------------------------------------
//
//   1. Leerzeichen und Tabulatoren am Rand zählen nicht mit. Ist der Rest
//      ein Zahl-Literal (Dezimalkomma, auch mit e/E), auch mit „+“ davor
//      („Zahl-String“): diese Zahl;
//      WARNUNG_LAUFZEIT_STRING_IN_ZAHL.
//   2. Besteht der String nur aus Leerraum: 0, mit derselben Warnung.
//   3. Sonst: Summe aller vorzeichenlosen UTF-8-Bytes samt Leerraum am Rand
//      („Anna“ → 382); WARNUNG_LAUFZEIT_STRING_IN_ZAHL_BYTE_SUMME.
//   Der leere String ergibt 0 (Byte-Summe 0, REQ-SYN-14).
//   deu_text_zu_int rundet eine Gleitkommazahl zur geraden Zahl. Die
//   Warnungen erscheinen nur mit Warnen = 1, sofort und auf stderr.
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – Rechnen mit Texten (REQ-SYN-14)
// ---------------------------------------------------------------------------
//
//   Addition zweier Texte hängt an, außer beide sind Zahl-Strings und
//   mindestens einer hat Leerraum am Rand; dann wird gerechnet. Bei der
//   Multiplikation wird ein Text, der kein Zahl-String ist, wiederholt; sind
//   beide keine Zahl-Strings, liefert der erste die Anzahl. Sonst wird mit
//   den umgewandelten Zahlen gerechnet.
//   Wiederholung: 0 mal ergibt ""; eine negative Anzahl ist
//   LAUFZEITFEHLER_TEXT_WENIGER_ALS_NULL_MAL (Exit-Code 8); eine
//   Gleitkommazahl wird zur geraden Zahl gerundet, mit
//   WARNUNG_LAUFZEIT_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT.
//
//   Leerraum von Zahl-Strings, je Seite getrennt (nur bei einem Ergebnis,
//   das in einem Text gespeichert wird):
//     - eine Zahl beteiligt: bei +, - und / bleibt der Leerraum auf seiner
//       Seite; bei * wird er so oft wiederholt, wie die Zahl angibt.
//     - Text + Text: Leerraum beider Operanden zusammengezählt.
//     - Text - Text: Leerraum des ersten abzüglich der Anzahl beim zweiten;
//       es entfallen die Zeichen, die der Zahl am nächsten stehen.
//     - Text * Text: Die Byte-Summe des Leerraums des zweiten wird zu seiner
//       Zahl gezählt (Leerzeichen 32, Tabulator 9); der Leerraum des ersten
//       wird so oft wiederholt, wie dieser Wert angibt.
//     - Text / Text: Leerraum des ersten bleibt unverändert.
//   Wird das Ergebnis in einer Zahl gespeichert, zählt der Leerraum nicht;
//   der generierte Code wandelt dann beide Operanden mit deu_text_zu_* um.
//   Dieselbe Regel nutzt die Konstantenfaltung des Kompilers; beide müssen
//   dasselbe Ergebnis liefern.
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – Groß-/Kleinschreibung (REQ-SYN-04)
// ---------------------------------------------------------------------------
//
//   - Text wird Codepoint für Codepoint umgewandelt, ohne Locale.
//   - ASCII und Umlaute: einfache Zuordnung (ä ↔ Ä usw.), geplant mit einer
//     Tabelle für U+00C0–U+00FE ohne × und ÷.
//   - ß → ẞ (U+1E9E) beim Großschreiben, ẞ → ß beim Kleinschreiben.
//   - Alle anderen Codepoints bleiben geplant unverändert; die
//     Spezifikation verlangt nur die Umlaute und ß.
//   Die Tabellen sind identisch mit denen in quelle/Utf8 des Kompilers;
//   eine gemeinsame Quelle (Header nur mit Daten) ist wünschenswert.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - NaN und ±Unendlich können nicht entstehen: Ein Überlauf ist vorher ein
//     Laufzeitfehler (REQ-SYN-01).
//   - Zahl-String außerhalb des Wertebereichs: Fehler mit Exit-Code 7
//     (REQ-SYN-01, REQ-SEM-06).
//   - Negative Null: geplant als „0,0“.
//   - Sehr lange Ergebnisse einer Wiederholung: Größe vor der Allokation
//     prüfen, sonst Speichermangel (Fehler.cpp).
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-032: Vergleich von Strings (REQ-SYN-15).
//   - F-042: Bytes, nicht Codepoints; Zahl-Strings zählen als Zahl
//     (REQ-SYN-02).
//   - F-044: Rechnen mit Texten (REQ-SYN-14).
//   - F-064: Zahlenformat (REQ-SYN-18).
//   - F-065: ß → ẞ (REQ-SYN-04).
