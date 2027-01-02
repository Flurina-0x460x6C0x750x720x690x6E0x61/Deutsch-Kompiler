/**
 * Datei:       src/lexer/Wortschatz.cpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Aufbau und Abfrage der Wortlisten (Schnittstelle und Inhalt der Listen
 * siehe include/deutsch/lexer/Wortschatz.hpp; verbindliche Quelle ist
 * Synonyme.md, REQ-LEX-08).
 */

#include "deutsch/lexer/Wortschatz.hpp"

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// Datenhaltung
//   - Alle Listen als statische constexpr-Arrays von UTF-8-Zeichenketten
//     (std::string_view) mit zugeordneten Wortklassen bzw. Werten.
//   - Für die Abfrage beim Lexen wird einmalig (thread-sicher, z. B. über
//     eine funktionslokale statische Variable) eine Hash-Tabelle
//     Wort → (Wortklassen, Ordinalwert, Zahlwortwert) aufgebaut. Wörter,
//     die in mehreren Listen stehen, erhalten die Vereinigung der Klassen.
//
// Normierung
//   - Phrasen und Schlüsselwörter werden in Kleinschreibung verglichen
//     (utf8::zuKlein), damit „Wenn“ am Satzanfang und „wenn“ im Satz gleich
//     behandelt werden (REQ-LEX-01a).
//   - Bei Wertnomen, Schlüsselnomen und Einheiten zählt die geschriebene
//     Großschreibung: „Kilo“ ist Einheit und Schlüsselnomen, „kilo“ nur
//     Einheit; „km“, „m“ und „g“ werden nur kleingeschrieben (REQ-SYN-17).
//   - Der Originaltext bleibt im Token erhalten, damit der Parser die
//     Großschreibung prüfen kann.
//
// Reservierte Wörter (REQ-LEX-01)
//   - Wertnomen aus Synonyme.md, Abschnitt 8; Schlüsselnomen aus
//     Abschnitt 12; Pronomen, Artikel und Schlüsselwörter mit großem
//     Anfangsbuchstaben („Er“, „Der“, „Wenn“, „Solange“, „Im“, „Am“).
//   - Reihenfolge bei mehreren Arten: Ein Wertnomen wird immer als
//     Wertnomen gemeldet.
//   - Die Schlüsselnomen sind abschließend aufgezählt. Ein Test vergleicht
//     sie mit den großgeschriebenen Nomen der Phrasentabellen, damit die
//     Liste bei neuen Phrasen nachgeführt wird.
//
// Ordinalzahlen (REQ-LEX-09)
//   - Stamm + Endung: „erst“, „zweit“, „dritt“, „viert“, „fünft“, „sechst“,
//     „siebt“, „acht“, „neunt“, „zehnt“, „elft“, „zwölft“ jeweils mit -e,
//     -en, -er, -es, -em. „acht“ ohne Endung ist das Zahlwort 8, „achte“ die
//     Ordinalzahl.
//   - Ab 13: Ziffern + „te“, „ten“, „ter“, „tes“, „tem“.
//
// Zahlwörter (REQ-LEX-03)
//   - „eins“ … „zwölf“; „null“ gehört nicht dazu. „ein/eine/einen“ sind
//     Artikel; nur in der Parameter-Phrase stehen „eine“ und „einen“ für die
//     Anzahl 1 (EBNF param_count), das entscheidet der Parser.
//
// Pluralformen
//   - Werden als eigene Einträge je Verb geführt (Synonyme.md, Abschnitt 0),
//     nicht zur Laufzeit gebildet: Unregelmäßige Formen („sind“, „haben“,
//     „geben“) und trennbare Verben lassen sich nicht sicher ableiten.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - „es“ ist Pronomen UND Teil fester Phrasen („rechnet es aus“, „wenn es
//   aufgerufen wird“). Der Wortschatz liefert beide Klassen; der Parser
//   prüft feste Phrasen zuerst (REQ-LEX-02).
// - „sich“ in „merkt sich“, „notiert sich“, „schreibt sich auf“,
//   „beläuft sich auf“, „nennt sich“ und „erkundigt sich bei“ – dito.
// - „Alter“ ist Wertnomen und darf Feldname sein (Beispiel 30); hat die
//   Strukturvariable ein solches Feld, ist das Feld gemeint (REQ-SYN-10).
// - „mal“ und „zusammen“ sind Fragewörter und Teil von Rechenphrasen; die
//   Listen sind getrennt.
// - „Größe“ enthält ß/ö: Die Normierung muss UTF-8-korrekt sein.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-014, F-015, F-016, F-019, F-027, F-028: Ergebnisse siehe Header.
