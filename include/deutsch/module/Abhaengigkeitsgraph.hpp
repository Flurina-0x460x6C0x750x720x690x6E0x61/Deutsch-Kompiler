#ifndef ABHAENGIGKEITSGRAPH_HPP
#define ABHAENGIGKEITSGRAPH_HPP
/**
 * Datei:       include/deutsch/module/Abhaengigkeitsgraph.hpp
 * Komponente:  module (Namensraum deutsch::module)
 *
 * Verantwortung
 * -------------
 * Umsetzung von REQ-FILE-03: Die über „Das Modul <Bibliothekname> wird
 * eingebunden.“ (und Synonyme) definierten Abhängigkeiten bilden einen
 * gerichteten Graphen. Ohne Zyklus ergibt seine topologische Sortierung die
 * Kompilierreihenfolge. Zyklische Einbindungen sind erlaubt (REQ-MOD-10);
 * die Dateien eines Zyklus werden in der Reihenfolge verarbeitet, in der sie
 * auf der Kommandozeile stehen. Die Reihenfolge bestimmt die semantische
 * Analyse (eingebundene Bibliotheken zuerst – ihre exportierten Funktionen,
 * Strukturen und Top-Level-Variablen müssen bekannt sein). Zur Laufzeit hat
 * sie keine Bedeutung, da Top-Level-Code von Bibliotheken nie ausgeführt
 * wird (REQ-MOD-08).
 *
 * Rolle in der Pipeline
 * ---------------------
 * Nach module/Modulaufloesung, vor der Semantik.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Klasse Abhaengigkeitsgraph
//   - Knoten = Modulindizes (aus der Modulauflösung), Kanten
//     „A bindet B ein“ (A → B).
//   - Methode kanteHinzufuegen(von, nach).
//   - Methode kompilierreihenfolge() → Liste der Modulindizes. Abhängigkeiten
//     stehen VOR den abhängigen Modulen, also B vor A; innerhalb eines
//     Zyklus gilt die Reihenfolge der Kommandozeile. Die Methode gelingt
//     immer und meldet nichts, da die Einbindung selbst nie ein Fehler ist.
//   - Methode zyklen() → Gruppen von Modulen, die einander (auch über weitere
//     Module) einbinden. Die Semantik muss in einer solchen Gruppe zuerst
//     die exportierten Namen aller Dateien sammeln, bevor sie Rümpfe prüft.

// =============================================================================
// Algorithmen / Ablauf (Details in Abhaengigkeitsgraph.cpp)
// =============================================================================
//
// Zyklen zu Gruppen zusammenfassen, dann die Gruppen topologisch sortieren,
// mit deterministischer Auswahl (bei mehreren Kandidaten die Gruppe mit der
// kleinsten Kommandozeilen-Position zuerst), damit die Ausgabe
// reproduzierbar ist (wichtig für Tests).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - module/Modulaufloesung liefert Knoten und Kanten.
// - semantik/SemantischeAnalyse analysiert in dieser Reihenfolge.
// - semantik/Namensaufloesung meldet FEHLER_AUFRUF_UEBER_ZYKLUS für jeden
//   qualifizierten Namen mit mehr als einem Bibliotheknamen (A.B.<Name>),
//   auch wenn A und B keinen Zyklus bilden (REQ-MOD-05, REQ-MOD-10). Der
//   Graph wird dafür nicht benötigt.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-004, FF-002, FF-045: Zyklen sind erlaubt (REQ-MOD-10); mehrfache
//   Einbindung wirkt nur einmal (REQ-MOD-04).
// - F-006: Top-Level-Code von Bibliotheken wird nie ausgeführt (REQ-MOD-08);
//   es gibt keine Initialisierungsreihenfolge.
// - F-007: Alles wird zu einer Binärdatei verbunden (REQ-MOD-09); eine eigene
//   Linkreihenfolge gibt es nicht.

#endif // ABHAENGIGKEITSGRAPH_HPP
