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
//   6. Ungültige Zahl: vorläufig Hinweis „Bitte eine Zahl eingeben.“ und
//      erneute Abfrage (F-066 a). Alternative laut F-066: Byte-Summe
//      gemäß REQ-SYN-02 – dann wäre hier deu_text_bytesumme zu verwenden.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - EOF auf stdin (z. B. Eingabe aus leerer Datei): Laufzeitfehler mit
//     Fehlerort (vorläufig); bei erneuter Abfrage sonst Endlosschleife!
//   - Sehr lange Zeilen: dynamisch wachsender Puffer.
//   - Windows-Konsole: Eingabe in UTF-8 erfordert Umstellung der
//     Eingabe-Codepage in deu_programmstart.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-018 (Dezimaltrenner), F-064, F-066, F-070.
