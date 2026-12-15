/**
 * Datei:       src/module/Abhaengigkeitsgraph.cpp
 * Komponente:  module (Namensraum deutsch::module)
 *
 * Verantwortung
 * -------------
 * Implementierung der topologischen Sortierung und Zykluserkennung
 * (Schnittstelle siehe include/deutsch/module/Abhaengigkeitsgraph.hpp).
 */

#include "deutsch/module/Abhaengigkeitsgraph.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// Darstellung
//   - Adjazenzlisten (Vektor von Vektoren) über Modulindizes; doppelte
//     Kanten werden beim Hinzufügen verworfen (die Warnung zur doppelten
//     Einbindung erzeugt bereits die Modulauflösung).
//
// Topologische Sortierung (Kahn)
//   1. Eingangsgrad jedes Knotens bezüglich der UMGEKEHRTEN Kanten
//      bestimmen (B muss vor A stehen, wenn A → B): Grad(A) = Anzahl der
//      Module, die A einbindet.
//   2. Alle Knoten mit Grad 0 (binden nichts ein) in eine nach
//      Kommandozeilen-Position geordnete Prioritätswarteschlange (Min-Heap)
//      legen – deterministisch.
//   3. Solange die Warteschlange nicht leer ist: kleinsten Knoten X
//      entnehmen, an die Ergebnisliste hängen; für jedes Modul A, das X
//      einbindet, Grad(A) verringern; erreicht er 0, A einfügen.
//   4. Enthält die Ergebnisliste weniger Knoten als der Graph, existiert ein
//      Zyklus.
//   Laufzeit O((V + E) log V); bei typischen Programmgrößen irrelevant.
//
// Zyklusbericht
//   - Unter den nicht sortierten Knoten einen Zyklus finden: Tiefensuche
//     mit Farbmarkierung (weiß/grau/schwarz) und Elternverweisen; beim
//     Treffen eines grauen Knotens den Pfad zurückverfolgen.
//   - Meldung E-MOD-002 am Quellbereich des Imports, der den Zyklus
//     schließt; Hinweise an den übrigen beteiligten Importen.
//   - Es wird nur EIN Zyklus gemeldet (weitere wären Folgefehler).
//
// Hauptprogramm zuletzt
//   - Da nichts das Hauptprogramm einbinden sollte, steht es automatisch
//     am Ende. Bindet eine Bibliothek das Hauptprogramm ein, entsteht
//     (fast immer) ein Zyklus; andernfalls wird ein Fehler gemeldet, da das
//     Hauptprogramm keine Bibliothek sein kann (zu bestätigen, F-003).

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Einzelnes Modul ohne Importe → Reihenfolge [Hauptprogramm].
// - Selbstkante → Zyklus der Länge 1, Meldung „Das Modul X bindet sich
//   selbst ein.“
// - Nicht erreichbare Bibliotheken bleiben in der Sortierung enthalten;
//   ob sie initialisiert/gelinkt werden, entscheidet der Treiber (F-003).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-004 (Zyklen), F-006 (Initialisierung), F-007 (Linkreihenfolge).
