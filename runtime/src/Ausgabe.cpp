/**
 * @file Ausgabe.cpp
 * @brief Komponente: Laufzeitbibliothek – Ausgabe auf die Konsole.
 *
 * Verantwortung:
 *   Alle Ausgaben des Programms: „sagt“, „gibt ... aus“, „antwortet:“,
 *   „fragt Y:“ (Fragetext), „ruft/schreit/brüllt“ (GROSS),
 *   „flüstert/tuschelt/leise sprechen“ (klein), REQ-SYN-04.
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück der EinAusgabe-Knoten (Ausgabeteil).
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Funktionen:
//   - deu_ausgabe_int(Wert, Modus)
//   - deu_ausgabe_double(Wert, Modus): Format über deu_text_aus_double
//     (Dezimalkomma, F-064).
//   - deu_ausgabe_text(Text, Modus): Modus GROSS/KLEIN wendet
//     deu_text_gross/klein an (nur auf die Ausgabe, der gespeicherte Wert
//     bleibt unverändert, F-065).
//   - deu_ausgabe_zeichen(Codepoint, Modus)
//   - deu_ausgabe_liste(Liste, Modus): Format offen (F-057/F-064),
//     vorläufig „1, 2 und 3“ (passend zur Listenschreibweise der Sprache).
//   - deu_ausgabe_zeilenende(): schreibt „\n“.
//
// Eine Ausgabeanweisung wird vom Kompiler als Folge von Teilaufrufen
// erzeugt (z. B. Dialog-Interpolation „Wir sind zusammen “ + Zahl + „.“),
// gefolgt von genau einem deu_ausgabe_zeilenende. Ausnahme: Eingabe-
// Prompts (Beispiel 19) ohne Zeilenumbruch.
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   - Ausgabe gepuffert über stdout (C-Stdio, ein eigener Puffer).
//     Vor jeder Eingabe (Eingabe.cpp), vor Laufzeitfehlern (Fehler.cpp)
//     und bei Programmende wird der Puffer geleert, damit Prompts und
//     Meldungen in der richtigen Reihenfolge erscheinen.
//   - Bytes werden unverändert als UTF-8 geschrieben.
//   - Windows: Die Konsole wird in deu_programmstart auf UTF-8
//     (Codepage 65001) umgestellt; stdout im Binärmodus, damit „\n“ nicht
//     unkontrolliert umgewandelt wird – ob unter Windows „\r\n“ gewünscht
//     ist, ist offen (F-064).
//   - Keine Abhängigkeit von der C-Locale.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Schreibfehler (z. B. geschlossene Pipe, volle Platte): vorläufig
//     ignorieren, bei Programmende einmal prüfen und mit Exit-Code ≠ 0
//     beenden (F-070).
//   - SIGPIPE unter Linux: Standardverhalten (Prozessende) beibehalten.
//   - Ausgabe von Zahlen im Modus GROSS/KLEIN: keine Wirkung.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-039, F-057, F-064, F-065, F-070.
