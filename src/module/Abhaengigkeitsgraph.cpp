/**
 * Datei:       src/module/Abhaengigkeitsgraph.cpp
 * Komponente:  module (Namensraum deutsch::module)
 *
 * Verantwortung
 * -------------
 * Implementierung der Kompilierreihenfolge (Schnittstelle siehe
 * include/deutsch/module/Abhaengigkeitsgraph.hpp).
 */

#include "deutsch/module/Abhaengigkeitsgraph.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// Darstellung
//   - Adjazenzlisten (Vektor von Vektoren) über Modulindizes; doppelte
//     Kanten werden beim Hinzufügen verworfen (den Hinweis zur mehrfachen
//     Einbindung erzeugt bereits die Modulauflösung, REQ-MOD-04).
//
// 1. Zyklen zusammenfassen
//    - Starke Zusammenhangskomponenten bestimmen (Tarjan). Jedes Modul ohne
//      Zyklus bildet eine Gruppe für sich; die Module eines Zyklus bilden
//      gemeinsam eine Gruppe. Der Graph der Gruppen ist azyklisch.
//    - Module innerhalb einer Gruppe nach ihrer Position auf der
//      Kommandozeile ordnen (REQ-FILE-03, REQ-MOD-10).
//
// 2. Gruppen topologisch sortieren (Kahn)
//    - Grad(G) = Anzahl der Gruppen, die G einbindet.
//    - Alle Gruppen mit Grad 0 (binden nichts ein) in eine nach der
//      kleinsten Kommandozeilen-Position geordnete Prioritätswarteschlange
//      (Min-Heap) legen – deterministisch.
//    - Solange die Warteschlange nicht leer ist: kleinste Gruppe X entnehmen,
//      ihre Module an die Ergebnisliste hängen; für jede Gruppe G, die X
//      einbindet, Grad(G) verringern; erreicht er 0, G einfügen.
//    Laufzeit O((V + E) log V); bei typischen Programmgrößen irrelevant.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Einzelnes Modul ohne Importe → Reihenfolge [Hauptprogramm].
// - Selbstkante (eine Datei bindet sich selbst ein) → Gruppe aus einem
//   Modul, keine Meldung.
// - Das Hauptprogramm steht zuletzt, außer eine Bibliothek bindet es ein;
//   dann liegt es in der Regel in einem Zyklus und wird wie jede andere
//   Datei eingeordnet (REQ-MOD-10).
// - Nirgends eingebundene Bibliotheken sind nicht im Graphen: Sie gelten als
//   nicht übergeben (REQ-MOD-03).

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-004, FF-002, FF-045: Zyklen sind erlaubt (REQ-MOD-10).
// - F-006: Keine Initialisierung von Bibliotheken (REQ-MOD-08).
// - F-007: Eine einzige Binärdatei (REQ-MOD-09).
