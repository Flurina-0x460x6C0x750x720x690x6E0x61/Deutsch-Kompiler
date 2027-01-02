/**
 * @file Liste.cpp
 * @brief Komponente: Laufzeitbibliothek – Listen (Typ „list<T>“).
 *
 * Verantwortung:
 *   Dynamische, wachsende Listen mit einheitlichem Elementtyp (int, double,
 *   Text). Umsetzung aller Listenoperationen aus REQ-SYN-13 (EBNF
 *   `list_operation`, `list_write`, `value_read`) sowie „wählt ... aus“
 *   (REQ-SEM-03).
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück zu den Listenknoten im AST (ListeAnlegen,
 *   ListeUebergeben, ListeWeitergeben, ListeHinzufuegen, WertSuchen, ...).
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Listenobjekt: Objektkopf + Elementart + Länge + Kapazität + Zeiger auf
// zusammenhängenden Elementspeicher (32 Byte je Zahl, 8 Byte je
// Textzeiger).
//
// Positionen und Stellen zählen ab 1 (REQ-SYN-13).
//
// Funktionen (Signaturen siehe Laufzeit.hpp):
//   - deu_liste_neu(Elementart): leere Liste; den Typ bestimmt der Kompiler
//     aus dem ersten zugeordneten Wert, sonst Text (REQ-SYN-13).
//   - deu_liste_laenge(Liste)
//   - deu_liste_anhaengen_*(Liste, Wert) („fügt der Liste ... hinzu“,
//     Plural-Subjekt mit einer Liste): Kapazität bei Bedarf verdoppeln. Die
//     Umwandlung in den Elementtyp samt Warnung (Beispiel 27: 8 → 8,0)
//     erledigt der Kompiler vor dem Aufruf.
//   - deu_liste_lies_* („liest aus ... die Stelle 2“, „ist der Wert, der an
//     der Position 2 von der Liste ... steht“), deu_liste_setze_* („Die
//     Position 2 von der Liste ... ist 5“; die Länge bleibt gleich).
//   - deu_liste_suche_* („liest aus ... die Zahl 55“): erstes Vorkommen,
//     liefert die Position; die Liste bleibt unverändert, den Wert liest
//     der generierte Code danach mit deu_liste_lies_*.
//   - deu_liste_entferne_wert_* („nimmt aus ... die Zahl 55 heraus“):
//     entfernt das erste Vorkommen.
//   - deu_liste_entferne_position („nimmt aus ... an Position 2 heraus“).
//   - deu_liste_letztes_entfernen („löscht den letzten Wert der Liste“).
//   - deu_liste_leeren: Quelle nach „schenkt“, „vermacht“, „vererbt“; die
//     Variable bleibt als leere Liste bestehen (REQ-SYN-03).
//   - deu_liste_zufaellige_position („wählt ein Obst aus“): Wert aus dem
//     Werte-Array der Ganzzahlen mod Länge, als Position ab 1 (Zufall.cpp).
//
// Vergleich beim Suchen und Herausnehmen: Zahlen nach ihrem Wert, Texte
// Zeichen für Zeichen. Passt das Wertnomen nicht zum Elementtyp, wandelt der
// generierte Code den gesuchten Wert vorher um, nie die Elemente; die
// Warnung erscheint einmal je Anweisung (REQ-SYN-13).
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - Speicher.cpp: Objektkopf, tiefe Kopie (deu_objekt_tiefe_kopie für
//     „übergibt/kopiert/schenkt“, REQ-SYN-03), Markieren der Textelemente
//     durch den Garbage Collector.
//   - Zufall.cpp (Zufallsindex), Fehler.cpp (Fehlerfälle), Ausgabe.cpp
//     (Ausgabe ganzer Listen).
//   - Referenz „zeigt ... diese Liste“: kein Laufzeitaufruf; beide
//     Variablen zeigen auf dasselbe Listenobjekt. Daher wirkt in Beispiel
//     27 „Emma löscht die letzte Zahl der Liste“ auch auf Flurina.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   Alle mit Exit-Code 8. Steht der Fehler beim Kompilieren fest, meldet ihn
//   der Kompiler.
//
//   - Position außerhalb, auch bei leerer Liste:
//     LAUFZEITFEHLER_LISTENINDEX_AUSSERHALB.
//   - Gesuchter Wert nicht enthalten: LAUFZEITFEHLER_WERT_NICHT_IN_LISTE.
//   - Herauszunehmender Wert nicht enthalten:
//     LAUFZEITFEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN, bei leerer Liste
//     LAUFZEITFEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN. <Wert> ist die Anzeige
//     („55“ in Beispiel 27, obwohl die Liste double-Werte enthält).
//   - Letztes Element einer leeren Liste löschen:
//     LAUFZEITFEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN.
//   - Zufallsauswahl aus leerer Liste:
//     LAUFZEITFEHLER_LEERE_LISTE_WERT_AUSWAEHLEN.
//   - Speichermangel beim Wachsen → Fehler.cpp.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-057: Typ, Zugriffe und Fehlerfälle; ein nicht gefundener Wert ist
//     ein Fehler (REQ-SYN-13).
//   - F-058: tiefe Kopie und Referenz (REQ-SYN-03).
//   - F-063: Zufallsauswahl (REQ-SEM-03).
//   - F-064: Ausgabe „1, 2 und 3“ (REQ-SYN-13).
