#ifndef TESTRAHMEN_HPP
#define TESTRAHMEN_HPP

/**
 * @file TestRahmen.hpp
 * @brief Komponente: Tests – geplantes minimales Testframework.
 *
 * Verantwortung:
 *   Stellt allen Unit-Tests eine kleine, abhängigkeitsfreie Infrastruktur
 *   bereit: Registrierung von Testfällen, Prüfmakros, verständliche
 *   Ausgabe und einen Exit-Code, den CTest auswerten kann.
 *
 * Rolle im Projekt:
 *   Nur für tests/. Jede Test-Quelldatei unter tests/unit/ wird zusammen
 *   mit einer gemeinsamen Hauptfunktion (geplant: tests/support/
 *   TestHauptprogramm.cpp) zu einem Testprogramm je Komponente gebaut und
 *   in tests/CMakeLists.txt bei CTest registriert.
 */

// ---------------------------------------------------------------------------
// Warum kein GoogleTest / Catch2?
// ---------------------------------------------------------------------------
//
//   - Vorgabe: keine unnötigen externen Abhängigkeiten. GoogleTest müsste
//     per FetchContent (Netzwerkzugriff beim Konfigurieren) oder als
//     Systempaket eingebunden werden.
//   - Der Bedarf ist klein: Gleichheit von Werten, Token-Folgen, Diagnose-
//     Listen und Zwischencode-Textausschnitten prüfen. Das deckt ein
//     Framework mit wenigen hundert Zeilen ab.
//   - Die eigentliche Qualitätssicherung erfolgt über die dateibasierten
//     Integrationstests (tests/integration/), die kein Framework brauchen.
//   - Ein späterer Wechsel bleibt einfach, da die Makronamen an gängige
//     Frameworks angelehnt werden.
//
// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
//   - Testfall-Registrierung: Makro, das eine Testfunktion mit Namen
//     (Gruppe + Fall, z. B. „Lexer.DezimalkommaOhneLeerzeichen“) über ein
//     statisches Registrierungsobjekt in eine globale Liste einträgt.
//   - Prüfmakros:
//       PRUEFE(Bedingung)               – bricht den Testfall NICHT ab
//       PRUEFE_GLEICH(erwartet, ist)    – gibt beide Werte aus
//       VERLANGE(Bedingung)             – bricht den Testfall ab (wenn
//                                          weitere Prüfungen sinnlos sind)
//       PRUEFE_ENTHAELT(Text, Teil)     – für Zwischencode- und Meldungstexte
//     Jede Meldung enthält Datei und Zeile des Tests.
//   - Ausgabe von Werten: über eine überladbare Hilfsfunktion
//     „alsText“, die Komponenten für eigene Typen (Token, Diagnose,
//     Typ) bereitstellen können.
//   - Hauptprogramm: führt alle oder per Argument gefilterte Tests aus
//     (Filter = Namenspräfix), druckt Zusammenfassung „N bestanden,
//     M fehlgeschlagen“ und liefert Exit-Code 0 nur ohne Fehlschläge.
//   - Hilfen für Testdaten:
//       * Quelltext aus String erzeugen (ohne Dateisystem) – erfordert,
//         dass quelle/Quelldatei auch aus Speicher erzeugbar ist.
//       * Temporäres Verzeichnis für Dateiprüfungs-Tests.
//       * Vergleich von Diagnoselisten (Meldung, Zeile, Spalte) statt
//         vollständiger Texte, damit Textänderungen nicht alle Tests
//         brechen.
//
// ---------------------------------------------------------------------------
// Randfälle
// ---------------------------------------------------------------------------
//
//   - Ausnahmen in Testfällen werden gefangen und als Fehlschlag gemeldet.
//   - Statische Initialisierungsreihenfolge: Die globale Testliste wird
//     über eine Funktion mit lokaler statischer Variable bereitgestellt.
//   - Testfunktionen, die einen internen Fehlercode zurückgeben, verwenden
//     den negierten Wert aus diagnose/Fehlercodes.hpp. Diese negativen Codes
//     stehen in einer eigenen Header-Datei im Ordner tests (geplant) und
//     gelten nur als Rückgabewerte, nicht als Exit-Codes (NFR-04).

#endif // TESTRAHMEN_HPP
