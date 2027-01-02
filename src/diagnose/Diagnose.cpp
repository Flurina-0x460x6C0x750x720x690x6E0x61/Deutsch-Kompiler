/**
 * Datei:       src/diagnose/Diagnose.cpp
 * Komponente:  diagnose (Namensraum deutsch::diagnose)
 *
 * Verantwortung
 * -------------
 * Implementierung der Fabrikfunktionen für Diagnosen (Schnittstelle siehe
 * include/deutsch/diagnose/Diagnose.hpp).
 */

#include "deutsch/diagnose/Diagnose.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// erzeuge(Code, Bereich, Argumente...)
//   1. Vorlage zum Code im Meldungskatalog nachschlagen. Unbekannter Code
//      ist ein Programmierfehler (assert im Debug-Build; im Release eine
//      generische Fehlermeldung mit dem Code, damit nie still verschluckt
//      wird).
//   2. Platzhalter ersetzen. Geplantes Platzhalterformat: nummerierte
//      geschweifte Klammern ({0}, {1}, ...), damit die Reihenfolge in einer
//      späteren Übersetzung (F-073) geändert werden kann. Umsetzung mit
//      einer kleinen eigenen Ersetzungsfunktion für {n}: <format> ist zwar
//      C++20, wird aber nicht von jeder Standardbibliothek gleich lange
//      unterstützt (libstdc++ erst ab GCC 13). Eine eigene Funktion hält
//      den Kompiler unabhängig vom verwendeten C++-Compiler.
//   3. Prüfen, ob die Anzahl der Argumente zur Vorlage passt (Debug-Prüfung;
//      der Katalog hinterlegt die erwartete Anzahl).
//   4. Schwere aus dem Katalog übernehmen.
//
// Hinweise anhängen
//   - Methode mitHinweis(Text, optionaler Bereich) gibt eine erweiterte
//     Kopie zurück (Diagnose bleibt Werttyp).

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Argumente, die selbst geschweifte Klammern enthalten (z. B. Strings aus
//   dem Quelltext), dürfen nicht erneut interpretiert werden – std::vformat
//   ersetzt nur in der Vorlage, nicht in den Argumenten; Vorlagen selbst
//   müssen wörtliche Klammern verdoppeln.
// - Sehr lange Argumente (ganze Zeichenketten aus dem Quelltext) werden für
//   die Meldung gekürzt (z. B. 60 Zeichen + „…“), UTF-8-sicher an
//   Codepoint-Grenzen.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-073: Platzhalter-Reihenfolge nur relevant, falls übersetzt wird.
