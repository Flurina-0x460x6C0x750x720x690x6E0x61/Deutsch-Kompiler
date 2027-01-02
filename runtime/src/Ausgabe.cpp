/**
 * @file Ausgabe.cpp
 * @brief Komponente: Laufzeitbibliothek – Ausgabe auf die Konsole.
 *
 * Verantwortung:
 *   Alle Ausgaben des Programms: „sagt“, „gibt ... aus“, „antwortet:“,
 *   „fragt Y:“ (Fragetext), Eingabeaufforderungen, „ruft/schreit/brüllt“
 *   (GROSS), „flüstert/tuschelt/spricht leise“ (klein) und ihre Synonyme
 *   (REQ-SYN-04, REQ-SYN-18, Synonyme.md, Abschnitt 2).
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück der Knoten Ausgabe, Frage und Antwort sowie der
 *   Eingabeaufforderung des Knotens Eingabe.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Funktionen:
//   - deu_ausgabe_int(Wert, Modus)
//   - deu_ausgabe_double(Wert, Modus): Format über deu_text_aus_double
//     (Dezimalkomma, kürzeste exakte Darstellung, REQ-SYN-18).
//   - deu_ausgabe_text(Text, Modus): Modus GROSS/KLEIN wendet
//     deu_text_gross/deu_text_klein an, nur auf die Ausgabe; der
//     gespeicherte Wert bleibt unverändert (REQ-SYN-04).
//   - deu_ausgabe_liste(Liste, Modus): Elemente durch „, “ getrennt, die
//     letzten beiden durch „ und “ („1, 2 und 3“); eine leere Liste gibt
//     nichts aus, es bleibt der Zeilenumbruch (REQ-SYN-13).
//   - deu_ausgabe_zeilenende(): schreibt „\n“.
//
// Eine Ausgabeanweisung wird vom Kompiler als Folge von Teilaufrufen
// erzeugt (Textstücke und eingesetzte Platzhalter, REQ-SEM-01), gefolgt von
// genau einem deu_ausgabe_zeilenende. Das gilt auch für
// Eingabeaufforderungen (REQ-SYN-18, Beispiel 19). Die Werte eines
// Plural-Subjekts stehen in einer Zeile, getrennt wie bei Listen
// („55 und 26“, REQ-LEX-09).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   - Ausgabe auf stdout in UTF-8, gepuffert in einem eigenen Puffer und
//     geschrieben mit dem Systemaufruf write (keine libc, NFR-01). Vor
//     jeder Eingabe, vor jeder Warnung und jedem Laufzeitfehler auf stderr
//     und bei Programmende wird der Puffer geleert, damit alles in der
//     richtigen Reihenfolge erscheint.
//   - Bytes werden unverändert geschrieben; der Zeilenumbruch ist immer
//     „\n“.
//   - Auch die Hinweise bei Eingaben (Eingabe.cpp) laufen über diesen
//     Puffer, da sie auf stdout erscheinen (REQ-SYN-18).
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Schreibfehler (z. B. volle Platte) und SIGPIPE: Verhalten in der
//     Spezifikation nicht festgelegt; geplant ist das Standardverhalten von
//     Linux ohne eigene Meldung. Unvollständige Schreibvorgänge (write
//     liefert weniger Bytes) werden fortgesetzt.
//   - Ausgabe von Zahlen im Modus GROSS/KLEIN: keine Wirkung.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-039: Frage und Antwort werden beide ausgegeben; eine Antwort ohne
//     Frage ist erlaubt (REQ-SEM-01).
//   - F-057: Ausgabeformat von Listen (REQ-SYN-13).
//   - F-064: Dezimalkomma, „\n“ nach jeder Ausgabe, UTF-8 (REQ-SYN-18).
//   - F-065: nur die Ausgabe wird umgewandelt, ß → ẞ (REQ-SYN-04).
//   - F-070: Meldungen auf stderr (REQ-SEM-06).
