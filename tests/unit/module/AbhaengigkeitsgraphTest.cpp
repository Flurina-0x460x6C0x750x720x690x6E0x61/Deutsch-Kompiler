/**
 * @file AbhaengigkeitsgraphTest.cpp
 * @brief Tests für module/Abhaengigkeitsgraph und module/Modulaufloesung
 *        (REQ-FILE-03, REQ-FILE-07, REQ-FILE-08, REQ-MOD-01 bis REQ-MOD-10).
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Kompilierreihenfolge (REQ-FILE-03)
//   1. Ein Modul ohne Importe → Reihenfolge [Haupt].
//   2. Haupt bindet Multiplikation ein (Beispiel 24) → [Multiplikation,
//      Haupt].
//   3. Rautenform: Haupt → A, Haupt → B, A → C, B → C → C vor A und B,
//      Haupt zuletzt; C genau einmal (REQ-MOD-04).
//   4. Deterministische Reihenfolge bei unabhängigen Modulen: Reihenfolge der
//      Kommandozeile als Gleichstandsregel.
//
// Zyklen (REQ-MOD-10)
//   5. A → B → A → keine Meldung; A und B in der Reihenfolge der
//      Kommandozeile.
//   6. Selbsteinbindung A → A → keine Meldung.
//   7. Haupt → A → Haupt → keine Meldung.
//
// Einbindung und Übergabe
//   8. Doppelte Einbindung in derselben Datei → ein Hinweis je weiterer
//      Einbindung, nur eine Kante (REQ-MOD-04).
//   9. Eingebundene Bibliothek nicht übergeben →
//      FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN an der Stelle der Einbindung, auch
//      ohne Verwendung (REQ-MOD-02).
//  10. Übergebene Bibliothek wird nie eingebunden →
//      HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN (REQ-MOD-03).
//  11. Leere, nirgends eingebundene Bibliothek → zusätzlich
//      HINWEIS_BIBLIOTHEK_LEER (REQ-FILE-08).
//  12. Fehlende Datei: ohne Einbindung FEHLER_DATEI_FEHLT, mit Einbindung
//      FEHLER_EINGEBUNDENE_DATEI_FEHLT (REQ-FILE-07).
//
// Bibliotheknamen und doppelte Übergabe
//  13. „Multiplikation.deu“ → Bibliothekname „Multiplikation“ (REQ-MOD-01).
//  14. „Liste.deu“ → „Das Modul Liste wird eingebunden.“ ist gültig.
//  15. A.deu und x/A.deu, nirgends eingebunden →
//      FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME; mit y/A.deu →
//      FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME mit „drei“ (REQ-MOD-07).
//  16. Wie 15, aber an zwei Stellen eingebunden → zweimal
//      FEHLER_BIBLIOTHEK_MEHRERE_PFADE, der Fehler aus 15 entfällt.
//  17. Hauptprogramm relativ und absolut übergeben → nur
//      FEHLER_HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN mit absolutem Pfad.
//  18. „Das Modul X wird aufgerufen.“ und die Synonyme aus Synonyme.md,
//      Abschnitt 4, sind gleichwertig zu „eingebunden“.
