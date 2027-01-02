/**
 * @file Liste.cpp
 * @brief Komponente: Laufzeitbibliothek – Listen (Typ „list<T>“).
 *
 * Verantwortung:
 *   Dynamische, wachsende Listen mit homogenem Elementtyp (int, double,
 *   Text). Umsetzung aller Listenoperationen aus EBNF `list_operation`
 *   sowie „wählt ... aus“ (REQ-SEM-03).
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück zu den ListenOperation-Knoten im AST.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Listenobjekt: Objektkopf + Elementart + Länge + Kapazität + Zeiger auf
// zusammenhängenden Elementspeicher (8 Byte je Element: int64, double oder
// Textzeiger).
//
// Funktionen (Signaturen siehe Laufzeit.hpp):
//   - deu_liste_neu(Elementart)
//   - deu_liste_anhaengen_* („fügt der Liste ... hinzu“): Kapazität bei
//     Bedarf verdoppeln. Texte werden behalten (retain).
//     Die Typanpassung (int → double bei list<double>, Beispiel 27) erledigt
//     der Kompiler vor dem Aufruf; die Laufzeit prüft die Elementart nur im
//     Debug-Build.
//   - deu_liste_letztes_entfernen („löscht die letzte Zahl der Liste“).
//   - deu_liste_entferne_wert_* („nimmt aus sich die Zahl 55 heraus“):
//     entfernt das ERSTE Vorkommen; nicht gefunden → keine Wirkung
//     (vorläufig gemäß Python-Äquivalent von Beispiel 27, F-057).
//     Vergleich bei double exakt (55 == 55,0 ist wahr, da der Kompiler 55
//     vorher zu double konvertiert).
//   - deu_liste_tiefe_kopie („übergibt ... eine Liste“, REQ-SYN-03):
//     neue Liste, Elemente kopiert; Texte müssen wegen Unveränderlichkeit
//     nur behalten, nicht kopiert werden.
//   - deu_liste_laenge, deu_liste_element_*.
//   - deu_liste_zufaelliger_index („wählt ein Obst aus“): Index im
//     Bereich [0, Länge − 1] über Zufall.cpp.
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - Speicher.cpp (Kopf, Freigabefunktion: gibt Textelemente frei).
//   - Zufall.cpp (Zufallsindex), Fehler.cpp (Fehlerfälle),
//     Ausgabe.cpp (Ausgabe ganzer Listen, Format offen F-064/F-057).
//   - Referenz „zeigt ... diese Liste“: kein Laufzeitaufruf außer
//     deu_behalte – beide Variablen teilen dasselbe Listenobjekt, daher
//     wirkt in Beispiel 27 `Emma löscht die letzte Zahl` auch auf Flurina.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Entfernen aus leerer Liste → Laufzeitfehler mit Fehlerort (F-057,
//     vorläufig).
//   - Zufallsauswahl aus leerer Liste → Laufzeitfehler (F-063).
//   - Indexzugriff außerhalb der Grenzen → Laufzeitfehler.
//   - Speichermangel beim Wachsen → Laufzeitfehler (Fehler.cpp).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-057 (Semantik der Listenoperationen), F-058 (Referenz/Kopie),
//   F-063 (Zufallsauswahl), F-064 (Ausgabeformat).
