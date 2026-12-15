/**
 * @file Eingabe.cpp
 * @brief Komponente: Laufzeitbibliothek – Benutzereingaben.
 *
 * Verantwortung:
 *   Umsetzung von „X fragt nach einer Zahl/einem Alter/einer Eingabe ...“
 *   mit optionalem Prompt (`: "..."`, Beispiel 17–19).
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück der EinAusgabe-Knoten (Eingabeteil). Der Zieltyp
 *   ist zur Compile-Zeit festgelegt (Tabelle value_noun → Typ, F-066).
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Funktionen:
//   - deu_eingabe_text(Prompt oder null, Fehlerort) → Text
//   - deu_eingabe_int(Prompt oder null, Fehlerort) → int
//   - deu_eingabe_double(Prompt oder null, Fehlerort) → double
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   1. Prompt (falls vorhanden) ohne Zeilenumbruch ausgeben, Ausgabepuffer
//      leeren.
//   2. Eine ganze Zeile von stdin lesen (vorläufig wie Python input(), nicht
//      wortweise wie C++ cin >> – Widerspruch in Beispiel 18, F-066).
//      Zeilenende („\n“ bzw. „\r\n“) entfernen.
//   3. Text: als Textobjekt zurückgeben (UTF-8-Validierung offen).
//   4. int: Leerraum am Rand entfernen, optionales Minus, nur Ziffern,
//      Bereichsprüfung 64 Bit.
//   5. double: wie int, zusätzlich Dezimalkomma (und vorläufig auch Punkt)
//      akzeptieren; Umwandlung locale-unabhängig (std::from_chars nach
//      Ersetzen des Kommas).
//   6. Ungültige Zahl: keine erneute Abfrage, sondern Umwandlung in die
//      UTF-8-Byte-Summe (REQ-SYN-02, deu_text_bytesumme) mit dem Hinweis
//      auf stdout (REQ-SYN-18, FF-098):
//        [HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die
//        Zahl <Wert> umgewandelt.
//      <Wert> im Format der Zielvariable (double mit Dezimalkomma, z. B.
//      „1234,0“).
//   7. Klammern in der Eingabe („<Anna>“) werden nie als Platzhalter
//      ausgewertet (FF-101).
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - EOF auf stdin (z. B. Eingabe aus leerer Datei): wie eine leere
//     Eingabe (0, 0,0 bzw. String aus dem NUL-Zeichen), das Programm läuft
//     weiter (REQ-SYN-18, FF-082).
//   - Sehr lange Zeilen: dynamisch wachsender Puffer.
//   - Windows-Konsole: Eingabe in UTF-8 erfordert Umstellung der
//     Eingabe-Codepage in deu_programmstart.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-018 (Dezimaltrenner), F-064, F-066, F-070.
