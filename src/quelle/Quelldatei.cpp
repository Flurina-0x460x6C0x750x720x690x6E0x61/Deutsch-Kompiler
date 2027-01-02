/**
 * Datei:       src/quelle/Quelldatei.cpp
 * Komponente:  quelle (Namensraum deutsch::quelle)
 *
 * Verantwortung
 * -------------
 * Implementierung von Quelldatei und Quellverwaltung (Schnittstelle siehe
 * include/deutsch/quelle/Quelldatei.hpp): Einlesen, BOM-Behandlung,
 * Aufbau des Zeilenindex, Umrechnung von Byte-Offsets in Zeile/Spalte.
 */

#include "deutsch/quelle/Quelldatei.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// 1. Einlesen (Quellverwaltung::dateiLaden)
//    - Datei im Binärmodus vollständig lesen (std::ifstream bzw.
//      std::filesystem für Existenz-/Typprüfung), damit die Vorprüfung die
//      echten Bytes sieht.
//    - Vorher prüfen: existiert der Pfad, ist er eine reguläre Datei?
//      Fehler werden als Ladefehler zurückgegeben, nicht als Ausnahme. Ein
//      Ladefehler bricht den Lauf nicht ab: Die übrigen Dateien werden
//      weiter geladen und geprüft (REQ-FILE-04, NFR-03).
//    - Die Datei wird nach dem Lesen geschlossen; Schreibrechte werden nicht
//      geprüft, da der Kompiler nur liest (REQ-FILE-07).
//
// 2. Registrieren (nach erfolgreicher Vorprüfung)
//    - UTF-8-BOM (EF BB BF) am Anfang erkennen und entfernen; Flag merken
//      (REQ-FILE-06). ByteOffsets beziehen sich danach auf den Text ohne
//      BOM, damit Spalte 1 wirklich das erste sichtbare Zeichen ist.
//    - Bibliothekname aus dem Dateinamen ableiten (Stamm ohne letzte Endung,
//      std::filesystem::path::stem, REQ-MOD-01). Eine Prüfung gegen die
//      reservierten Wörter findet nicht statt (REQ-LEX-01). Ist der Stamm
//      kein Bezeichner („mathe.deu“), kann die Datei nicht eingebunden
//      werden (EBNF module_import); eine eigene Meldung dafür gibt es nicht.
//
// 3. Zeilenindex
//    - Einmal linear über den Inhalt laufen; Zeilenanfang 0 ist immer
//      enthalten.
//    - LF beendet eine Zeile; CR gefolgt von LF zählt als EIN Umbruch
//      (Zeilenanfang hinter dem LF), NFR-02. Ein einzelnes CR ohne LF nennt
//      die Spezifikation nicht; geplant: kein Zeilenumbruch.
//    - Zeilenende-Zeichen gehören nicht zum Zeilentext.
//
// 4. positionVon(ByteOffset)
//    - Zeile: obere Schranke (upper_bound) in der Zeilenanfangs-Tabelle,
//      minus eins → Index; Zeile = Index + 1.
//    - Spalte: Codepoints zwischen Zeilenanfang und Offset zählen
//      (UTF-8-Startbytes zählen, d. h. alle Bytes, die nicht die Form
//      10xxxxxx haben) + 1. Da der Inhalt vorab als gültiges UTF-8
//      validiert wurde, ist das ausreichend. Ein Tabulator ist ein Codepoint
//      und damit eine Spalte (NFR-02).
//    - Laufzeit O(log Zeilen + Zeilenlänge); für Diagnosen ausreichend.
//      Der Lexer kann Zeile/Spalte zusätzlich inkrementell mitführen, um
//      die Umrechnung pro Token zu vermeiden (Optimierung, optional).
//
// 5. zeilentext(Zeile)
//    - Bereich zwischen Zeilenanfang und nächstem Zeilenanfang abzüglich
//      CR/LF.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Offset genau am Dateiende → letzte Zeile, Spalte hinter letztem Zeichen.
// - Offset hinter dem Dateiende → Programmierfehler (assert), kein
//   Benutzerfehler.
// - Datei nur aus BOM → nach Entfernen leer (REQ-FILE-08).
// - Sehr große Dateien: kein Sonderfall vorgesehen.
// - Verzeichnis → wie eine fehlende Datei (REQ-FILE-07). Andere nicht
//   reguläre Dateien (FIFO, Gerätedatei) nennt die Spezifikation nicht;
//   geplant: ebenfalls Ladefehler.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-003: Bibliothekname = Dateiname ohne Endung (REQ-MOD-01).
// - F-008: BOM überspringen (REQ-FILE-06); leere Dateien (REQ-FILE-08).
// - F-011: Codepoints, Tabulator = eine Spalte (NFR-02).
