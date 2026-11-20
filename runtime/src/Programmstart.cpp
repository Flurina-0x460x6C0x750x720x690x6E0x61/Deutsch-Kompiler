/**
 * @file Programmstart.cpp
 * @brief Komponente: Laufzeitbibliothek – Initialisierung und Abbau.
 *
 * Verantwortung:
 *   deu_programmstart und deu_programmende, die vom generierten „main“
 *   als erstes bzw. letztes aufgerufen werden (siehe LlvmIrGenerator.cpp).
 *
 * Rolle in der Pipeline:
 *   Klammert die Ausführung jedes Deutsch-Programms:
 *     main → deu_programmstart → Modulinitialisierer (topologisch)
 *          → Code nach dem Einstiegspunkt → deu_programmende → Exit-Code 0.
 *   Die Reihenfolge der Modulinitialisierer bestimmt der Kompiler, nicht
 *   die Laufzeit (F-006).
 */

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – deu_programmstart
// ---------------------------------------------------------------------------
//
//   1. Windows: Konsolen-Codepages für Ein- und Ausgabe auf UTF-8 setzen,
//      alte Werte merken; stdout/stdin in den Binärmodus (F-064).
//   2. Ausgabepuffer einrichten (Ausgabe.cpp).
//   3. Zufallsgenerator initialisieren: Seed aus DEUTSCH_ZUFALL_SEED oder
//      Systemzeit; Master-Tabelle in int- und double-Tabelle überführen
//      (REQ-SEM-03, F-063). Bei langsamer Tabellenerzeugung könnte das
//      auch verzögert beim ersten Zufallsaufruf geschehen.
//   4. Optionale Diagnose-Schalter aus Umgebungsvariablen lesen (z. B.
//      Speicherstatistik, siehe Speicher.cpp).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf – deu_programmende
// ---------------------------------------------------------------------------
//
//   1. Ausgabepuffer leeren; Schreibfehler prüfen (Ausgabe.cpp).
//   2. Windows: ursprüngliche Codepages wiederherstellen.
//   3. Optional: Speicherstatistik ausgeben (nur Testmodus).
//   Der Exit-Code wird vom generierten main zurückgegeben (vorläufig 0,
//   F-069).
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - Laufzeitfehler (Fehler.cpp) beenden das Programm, ohne
//     deu_programmende zu durchlaufen; Fehler.cpp muss deshalb selbst
//     Puffer leeren und Codepages zurücksetzen (gemeinsame interne
//     Aufräumfunktion).
//   - Mehrfacher Aufruf von deu_programmstart: ignorieren (Schutzflag).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-006, F-063, F-064, F-069, F-070.
