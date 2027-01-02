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
// erzeuge(Meldung, Bereich, Argumente...)
//   1. Vorlage zur Meldung im Meldungskatalog nachschlagen. Die Aufzählung
//      stellt sicher, dass es nur bekannte Meldungen gibt.
//   2. Platzhalter ersetzen. Die Vorlagen aus Fehlermeldungen.hpp verwenden
//      benannte Platzhalter in spitzen Klammern (<Wert>, <Name> ...); die
//      Argumente werden deshalb als Paare (Platzhalter, Wert) übergeben.
//      Umsetzung mit einer kleinen eigenen Ersetzungsfunktion.
//      Ein Platzhalter mit Schrägstrichen (<Funktion/Struktur/Variable>)
//      steht für genau eine der genannten Möglichkeiten.
//   3. Prüfen, ob zu jedem Platzhalter der Vorlage ein Argument vorliegt
//      (Debug-Prüfung). <Datei>, <Zeile> und <Spalte> kommen aus dem Bereich
//      bzw. der Datei, nicht aus den Argumenten.
//   4. Schwere und Fehlercode aus dem Katalog übernehmen.
//
// Gemeinsame Hilfsfunktion zahlwort(Anzahl)
//   - Zahlwort bis „zwölf“, darüber Ziffern (<Anzahl> in den Meldungen zur
//     doppelten Übergabe, REQ-MOD-07). In den übrigen Texten stehen Ziffern.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Argumente, die selbst spitze Klammern enthalten (z. B. Strings aus dem
//   Quelltext mit „<Emma>“), dürfen nicht erneut ersetzt werden: Die Vorlage
//   wird einmal von links nach rechts durchlaufen, eingesetzte Werte werden
//   nicht noch einmal durchsucht.
// - Werte und Literale werden ungekürzt eingesetzt, so wie sie im Quelltext
//   stehen (z. B. <Literal>, REQ-SYN-01).
// - Steht ein Wert beim Kompilieren nicht fest, übergibt die meldende
//   Komponente den Standardwert des Typs (REQ-SYN-01, REQ-SYN-10).

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-073: Nur Deutsch (NFR-03); Platzhalter brauchen keine übersetzbare
//   Reihenfolge.
