#ifndef NAMENSMANGLING_HPP
#define NAMENSMANGLING_HPP

/**
 * @file Namensmangling.hpp
 * @brief Komponente: codegen (intern) – Erzeugung eindeutiger Symbolnamen.
 *
 * Verantwortung:
 *   Bildet Bezeichner der Quellsprache (Funktionen, globale Variablen,
 *   Strukturtypen, Modulinitialisierer) auf eindeutige, linkerfreundliche
 *   Symbolnamen ab.
 *
 * Rolle in der Pipeline:
 *   Hilfsdienst des ZwischencodeGenerator; wird auch von Tests verwendet,
 *   um erwartete Symbolnamen im Zwischencode zu prüfen.
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Freie Funktionen bzw. eine zustandslose Klasse „Namensmangler“:
//   - Name für Funktionsinstanz: aus Modulname, Funktionsname und der Liste
//     der Parametertypen (für Überladung nach Arität/Typ, REQ-SYN-01, und
//     für generische Instanzen, F-050).
//   - Name für globale Variable: aus Modulname und Variablenname.
//   - Name für Strukturtyp: aus Modulname und Typname.
//   - Name für Modulinitialisierer: aus Modulname.
//   - Hilfsfunktion: Bezeichner in ASCII-sichere Form überführen.
//
// Geplantes Schema (vorläufig):
//   Präfix „deu“ + Kennbuchstabe der Art (f = Funktion, v = Variable,
//   s = Struktur, i = Initialisierer) + Längenpräfix je Namensteil (wie
//   beim Itanium-Mangling, damit Teile eindeutig trennbar sind) +
//   bei Funktionen Kürzel der Parametertypen (i = int, d = double,
//   t = str, z = zeichen, l… = Liste von …, a = array, S… = Struktur).
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - Typkürzel kommen aus semantik/Typ.
//   - Modulnamen kommen aus module/Modulaufloesung (F-003).
//   - Laufzeitfunktionen verwenden das Präfix „deu_“ mit Unterstrich und
//     werden NICHT gemangelt; das Mangling-Schema darf deshalb nie
//     „deu_“ erzeugen (Kennbuchstabe direkt nach „deu“).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-005 (Namensräume zwischen Modulen), F-013 (erlaubte Zeichen),
//   F-050 (Überladung/Instanzen).

#endif // NAMENSMANGLING_HPP
