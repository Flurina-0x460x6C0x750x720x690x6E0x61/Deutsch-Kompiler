/**
 * Datei:       src/lexer/Wortschatz.cpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Aufbau und Abfrage der Wortlisten (Schnittstelle und Inhalt der Listen
 * siehe include/deutsch/lexer/Wortschatz.hpp).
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
//     normiertes Wort → (Wortklassen, Ordinalwert, Zahlwortwert) aufgebaut.
//     Wörter, die in mehreren Listen stehen, erhalten die Vereinigung der
//     Klassen.
//
// Normierung
//   - Vergleich erfolgt in Kleinschreibung (utf8::zuKlein), damit „Wenn“ am
//     Satzanfang und „wenn“ im Satz gleich behandelt werden. ACHTUNG: ß darf
//     dabei nicht verändert werden, und zuKlein darf nie die Länge ändern
//     (unkritisch, nur zuGross hat den ß-Sonderfall).
//   - Der Originaltext bleibt im Token erhalten, damit der Parser bei
//     Bedarf die Großschreibung prüfen kann (Bezeichner-Kandidat).
//
// Ableitung der reservierten Wörter
//   - Alle Wörter aus Phrasentabellen und Wortlisten, deren
//     Originalschreibweise in der Grammatik großgeschrieben ist, plus die
//     Satzanfangsformen der Schlüsselwörter. Dadurch kann die Liste nicht
//     veralten, wenn Phrasen ergänzt werden.
//
// Ordinalzahlen
//   - Stamm + Endung: „erst“, „zweit“, „dritt“, „viert“, „fünft“, „sechst“,
//     „siebt“, „acht“, „neunt“, „zehnt“ jeweils mit -e, -en, -er, -es, -em
//     (F-028). Für „acht“ Vorsicht: „acht“ (ohne Endung) ist das Zahlwort 8,
//     „achte“ die Ordinalzahl.
//
// Zahlwörter
//   - „null“ … „zwölf“ (Vorschlag F-019). Konflikt: „ein/eine/einen“ sind
//     Artikel UND Zahlwort „eins“. Daher „ein…“ nur als Artikel klassifizieren;
//     „eins“ als Zahlwort. Der Parser kann „eine Zahl“ dann eindeutig lesen.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - „es“ ist Pronomen UND Teil fester Phrasen („rechnet es aus“, „wenn es
//   aufgerufen wird“). Der Wortschatz liefert beide Klassen; der Parser
//   prüft feste Phrasen zuerst (F-016).
// - „sich“ in „merkt sich“, „notiert sich“, „schreibt sich auf“ und
//   „nimmt aus sich“ – dito.
// - „Alter“ ist Wertnomen, könnte aber Feldname sein (Beispiel 30, F-015).
// - „Größe“ enthält ß/ö: Normierung muss UTF-8-korrekt sein.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-014, F-015, F-016, F-019, F-027, F-028 (siehe Header).
