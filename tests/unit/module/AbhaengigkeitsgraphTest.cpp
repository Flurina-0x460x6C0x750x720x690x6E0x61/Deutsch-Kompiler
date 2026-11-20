/**
 * @file AbhaengigkeitsgraphTest.cpp
 * @brief Tests für module/Abhaengigkeitsgraph und module/Modulaufloesung
 *        (REQ-FILE-03).
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Topologische Sortierung
//   1. Ein Modul ohne Importe → Reihenfolge [Haupt].
//   2. Haupt bindet Multiplikation ein (Beispiel 24) → [Multiplikation,
//      Haupt].
//   3. Rautenform: Haupt → A, Haupt → B, A → C, B → C → C vor A und B,
//      Haupt zuletzt; C genau einmal.
//   4. Deterministische Reihenfolge bei unabhängigen Modulen (z. B.
//      Reihenfolge der Kommandozeile als Gleichstandsregel), damit Builds
//      reproduzierbar sind.
//
// Fehlerfälle
//   5. Zyklus A → B → A → Fehler mit Ausgabe „A → B → A“ [V:F-004].
//   6. Selbstimport A → A → Fehler [V:F-004].
//   7. Doppelte Einbindung desselben Moduls in einer Datei → Warnung
//      [V:F-004].
//   8. Eingebundenes Modul nicht auf der Kommandozeile → Fehler
//      [V:F-003].
//   9. Übergebene Bibliothek wird nie eingebunden → Warnung [V:F-003].
//
// Modulnamen
//  10. „Multiplikation.deu“ → Modulname „Multiplikation“ [V:F-003].
//  11. Zwei Dateien mit gleichem Modulnamen in verschiedenen
//      Verzeichnissen → Fehler [V:F-003].
//  12. „Das Modul X wird aufgerufen.“ ist gleichwertig zu „eingebunden“
//      [V:F-027].
