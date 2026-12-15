/**
 * @file Zeichenkette.cpp
 * @brief Komponente: Laufzeitbibliothek – Texte (Typ „str“).
 *
 * Verantwortung:
 *   Darstellung und Operationen für Zeichenketten zur Laufzeit:
 *   Erzeugung aus Literalen und Zahlen, implizite Konvertierung Text →
 *   Zahl (REQ-SYN-02), Groß-/Kleinschreibung (REQ-SYN-04), Verkettung,
 *   Vergleich.
 *
 * Rolle in der Pipeline:
 *   Wird vom generierten Code und von Ausgabe/Eingabe/Datei/Liste genutzt.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Textobjekt: Objektkopf (Speicher.cpp) + Länge in Bytes + UTF-8-Bytes +
// abschließendes Nullbyte (für bequeme Übergabe an C-Funktionen).
// Texte sind unveränderlich; jede „Änderung“ erzeugt ein neues Objekt.
// Dadurch ist das Teilen eines Textes zwischen Variablen immer sicher.
//
// Funktionen (siehe Laufzeit.hpp):
//   - deu_text_aus_literal(Bytes, Länge)
//   - deu_text_aus_int(Zahl): Dezimaldarstellung, „-“ bei negativen Zahlen
//     (REQ-SYN-02: 2 → „2“).
//   - deu_text_aus_double(Zahl): Format nach F-064 (vorläufig Dezimalkomma,
//     kürzeste Darstellung, die beim Zurücklesen denselben Wert ergibt;
//     ganzzahlige Werte mit „,0“). Implementierung über std::to_chars
//     (kürzeste Rundtrip-Darstellung) und Ersetzen des Punktes durch ein
//     Komma – unabhängig von der System-Locale.
//   - deu_text_bytesumme(Text): Summe aller Bytes als vorzeichenlose Werte
//     (REQ-SYN-02). Bewusst Bytes, nicht Codepoints (Widerspruch zu
//     Beispiel 34, F-042). Leerer Text → 0.
//   - deu_text_gross / deu_text_klein: neue Texte (REQ-SYN-04).
//   - deu_text_verketten, deu_text_vergleiche (bytweise lexikographisch,
//     F-032).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – Groß-/Kleinschreibung (F-065)
// ---------------------------------------------------------------------------
//
//   - Text wird als UTF-8 dekodiert (Codepoint für Codepoint).
//   - ASCII: einfache Verschiebung.
//   - Latin-1-Ergänzung (ä ö ü à é …): feste Tabelle (Differenz 0x20 im
//     Bereich U+00C0–U+00FE, ohne × und ÷).
//   - ß → „SS“ beim Großschreiben (vorläufig, F-065); „ẞ“ (U+1E9E) → „ß“
//     beim Kleinschreiben.
//   - Alle anderen Codepoints bleiben unverändert (bewusst keine
//     vollständige Unicode-Tabelle in Version 1).
//   - Ungültige UTF-8-Folgen (z. B. aus Dateien gelesen) werden
//     unverändert durchgereicht.
//   - Keine Abhängigkeit von der C-Locale (kein toupper/tolower), damit das
//     Ergebnis auf allen Systemen gleich ist.
//   Die Tabellen sind identisch mit denen in quelle/Utf8 des Kompilers;
//   eine gemeinsame Quelle (Header nur mit Daten) ist wünschenswert, da
//   die Konstantenfaltung sonst abweichen könnte.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Byte-Summe sehr langer Texte: Überlauf von 64 Bit erst ab ~3,6·10^16
//     Bytes – praktisch ausgeschlossen.
//   - NaN/Unendlich bei deu_text_aus_double: Darstellung offen (F-064),
//     vorläufig „keine Zahl“ bzw. „unendlich“.
//   - Negative Null: als „0,0“ ausgeben.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-032, F-042, F-044, F-064, F-065.
