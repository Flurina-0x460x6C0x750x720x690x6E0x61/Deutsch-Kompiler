#ifndef NAMENSMANGLING_HPP
#define NAMENSMANGLING_HPP

/**
 * @file Namensmangling.hpp
 * @brief Komponente: codegen (intern) – Erzeugung eindeutiger Symbolnamen.
 *
 * Verantwortung:
 *   Bildet Namen der Quellsprache (Funktionen, globale Variablen,
 *   Strukturtypen) auf eindeutige Symbolnamen ab. Funktions- und
 *   Bibliotheknamen dürfen im erzeugten Programm nicht im Klartext
 *   vorkommen (REQ-MOD-05).
 *
 * Rolle in der Pipeline:
 *   Hilfsdienst des ZwischencodeGenerator; wird auch von Tests verwendet,
 *   um erwartete Symbolnamen im Zwischencode zu prüfen.
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Klasse „Namensmangler“ (ein Objekt je Kompilierung):
//   - Name für Funktion: aus Bibliothek, Funktionsname und Anzahl der
//     Parameter. Überladen wird nur nach Arität, und die Parametertypen einer
//     Funktion stehen fest (REQ-SYN-01); Typen gehören deshalb nicht zum
//     Namen.
//   - Name für globale Variable: aus Bibliothek und Variablenname.
//   - Name für Strukturbeschreibung: aus Bibliothek und Typname.
//   - Name für den Programmeinstieg: fester Name, den der Startcode der
//     Laufzeit kennt (runtime/src/Programmstart.cpp).
//   - Rückübersetzung Symbolname → Name im Quelltext, nur für Meldungen
//     über interne Fehler.
//
// Geplantes Schema (Vorschlag):
//   Präfix „deu“ + Kennbuchstabe der Art (f = Funktion, v = Variable,
//   s = Struktur) + laufende Nummer, z. B. „deuf12“. Die Zuordnung von
//   Name zu Nummer bleibt im Kompiler und gelangt nicht in das Programm.
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - Bibliotheknamen kommen aus module/Modulaufloesung.
//   - Laufzeitfunktionen verwenden das Präfix „deu_“ mit Unterstrich und
//     werden NICHT umbenannt; das Schema darf deshalb nie „deu_“ erzeugen
//     (Kennbuchstabe direkt nach „deu“).
//   - codegen/ElfLinker schreibt keine Symboltabelle in das Programm.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-005: Zugriff über <Bibliothekname>.<Name>; Namen werden unkenntlich
//     gemacht (REQ-MOD-05).
//   - F-013: erlaubte Zeichen in Bezeichnern (REQ-LEX-01).
//   - F-050: Überladung nur nach Arität (REQ-SYN-01).

#endif // NAMENSMANGLING_HPP
