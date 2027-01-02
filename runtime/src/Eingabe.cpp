/**
 * @file Eingabe.cpp
 * @brief Komponente: Laufzeitbibliothek – Benutzereingaben.
 *
 * Verantwortung:
 *   Umsetzung von „X fragt nach einer Zahl/einem Alter/einer Eingabe ...“
 *   (REQ-SYN-18, Beispiele 17–19; Synonyme: Synonyme.md, Abschnitt 1).
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück des Knotens Eingabe. Der Typ der Variable steht beim
 *   Kompilieren fest; die Eingabe hat keinen Einfluss auf ihn (REQ-SYN-01,
 *   REQ-SYN-18).
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Funktionen:
//   - deu_eingabe_int(Ziel), deu_eingabe_double(Ziel)
//   - deu_eingabe_text(Zahlenabfrage) → Text. Zahlenabfrage = 1, wenn nach
//     einer Zahl gefragt wurde, die Variable aber eine Textvariable ist.
//
// Die Eingabeaufforderung gibt der generierte Code vorher mit
// deu_ausgabe_* und deu_ausgabe_zeilenende aus: Sie kann Platzhalter
// enthalten und endet mit einem Zeilenumbruch (REQ-SEM-01, REQ-SYN-18).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   Alle Hinweise erscheinen sofort, auf stdout und ohne Ortsangabe
//   (REQ-SYN-18); die Warnung und der Laufzeitfehler auf stderr.
//
//   1. Ausgabepuffer leeren, genau eine Zeile von stdin lesen, den
//      Zeilenumbruch entfernen. Bei einem eingefügten mehrzeiligen Text
//      zählt nur die erste Zeile; der Rest des Eingabepuffers wird
//      verworfen.
//   2. Textvariable, Abfrage eines Werts: die Eingabe unverändert als Text,
//      ohne Hinweis, auch wenn sie leer ist oder nur aus Leerraum besteht.
//   3. Zahlenabfrage:
//      a) Leere Eingabe (nur Enter): 0 bzw. 0,0; HINWEIS_EINGABE_LEER.
//      b) Nur Leerzeichen und Tabulatoren: 0 bzw. 0,0;
//         HINWEIS_EINGABE_KEINE_ZAHL.
//      c) Zahl-Literal (EBNF number_literal: Dezimalkomma, auch mit e/E und
//         Exponent), davor auch ein „+“; Leerraum am Rand zählt dabei nicht
//         mit: in den Typ der Variable umwandeln, ohne Hinweis. Eine
//         Gleitkommazahl in einer int-Variable wird zur geraden Zahl
//         gerundet, mit WARNUNG_LAUFZEIT_GLEITKOMMAZAHL_ALS_GANZZAHL
//         (REQ-SYN-02).
//      d) Alles andere („e5“, „5e“, „5.5“, „abc“): UTF-8-Byte-Summe der
//         ganzen Eingabe samt Leerraum; HINWEIS_EINGABE_KEINE_ZAHL.
//      <Eingabe> steht im Hinweis so, wie sie eingegeben wurde, <Wert> im
//      Format der Variable („218“ bzw. „218,0“).
//   4. Zahlenabfrage in eine Textvariable: dieselben Hinweise wie in 3 a, b
//      und d (mit <Wert> als Ganzzahl), die Variable erhält aber die Eingabe
//      unverändert als Text.
//   5. Klammern in der Eingabe („<Anna>“) werden nie als Platzhalter
//      ausgewertet (REQ-SYN-18). Dafür ist hier nichts zu tun: Platzhalter
//      wertet nur der Kompiler aus, und zwar in Literalen des Quelltexts.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Zahl außerhalb des Wertebereichs des Typs der Variable:
//     LAUFZEITFEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH bzw.
//     LAUFZEITFEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH, Exit-Code 7.
//     „1e80“ ist für eine double-Variable gültig, für eine int-Variable
//     nicht; in einer Textvariable bleibt die Eingabe Text.
//   - Dateiende (EOF): Wert wie bei leerer Eingabe (0, 0,0 bzw. ""), das
//     Programm läuft weiter, bei jeder Art der Abfrage genau ein Hinweis:
//       Tastatur oder Pipe → HINWEIS_EINGABE_LEER
//       reguläre Datei → HINWEIS_EINGABEDATEI_LEER mit dem Dateinamen ohne
//       Pfad (unter Linux über /proc/self/fd/0)
//       Name nicht ermittelbar oder Datei gelöscht (Anzahl der Links 0) →
//       HINWEIS_EINGABEDATEI_NAME_NICHT_ERMITTELBAR
//   - Dateiende nach Text ohne Zeilenumbruch: Der Text ist eine normale
//     Eingabe.
//   - Verwerfen des Eingabepuffers: eindeutig nur für eingefügten Text an
//     der Tastatur. Ob es auch für Dateien und Pipes gilt (dort gingen die
//     Zeilen für spätere Abfragen verloren), legt die Spezifikation nicht
//     fest; geplant ist es nur für die Tastatur.
//   - Ungültiges UTF-8 in der Eingabe: in der Spezifikation nicht
//     festgelegt.
//   - Sehr lange Zeilen: dynamisch wachsender Puffer.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-018: Dezimaltrenner ist nur das Komma (REQ-LEX-03).
//   - F-064: Die Aufforderung endet mit einem Zeilenumbruch (REQ-SYN-18).
//   - F-066: ganze Zeile, Typ aus dem Quelltext, Hinweise statt erneuter
//     Abfrage (REQ-SYN-18).
//   - F-070: Exit-Code 7 außerhalb des Wertebereichs (REQ-SEM-06).
