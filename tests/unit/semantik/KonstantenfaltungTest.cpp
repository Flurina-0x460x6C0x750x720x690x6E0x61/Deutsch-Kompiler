/**
 * @file KonstantenfaltungTest.cpp
 * @brief Tests für semantik/Konstantenfaltung (REQ-SEM-03, REQ-SYN-02).
 *
 * Legende: [V:F-xxx] = Erwartung vorläufig, hängt von offener Frage ab.
 */

// ---------------------------------------------------------------------------
// Geplante Testfälle
// ---------------------------------------------------------------------------
//
// Zufallsgrenzen (REQ-SEM-03)
//   1. „zwischen 5 und 100“ (Beispiel 31) → effektiver Bereich [6, 99],
//      keine Faltung.
//   2. „zwischen 5 und 7“ → konstante Faltung zu 6.
//   3. „zwischen 5 und 6“ → Compile-Fehler (leeres Intervall).
//   4. „zwischen 7 und 5“ (A > B) → Compile-Fehler [V:F-063].
//   5. „zwischen 5,0 und 100,0“ (Beispiel 32) → [5,1; 99,9]
//      [V:F-063: Widerspruch zum Beispielcode (6, 99)].
//   6. „zwischen 5,0 und 6,0“ → Fehler (B − A < 2) oder gültig
//      [V:F-063].
//   7. „zwischen 5,0 und 7,0“ → keine Faltung bei double [V:F-063].
//   8. Gemischte Grenzen „zwischen 5 und 7,5“ → double [V:F-063].
//   9. Negative Grenzen „zwischen -10 und -8“ → Faltung zu −9.
//
// Konstante Ausdrücke für die Dialog-Analyse
//  10. „Flurina ist 20. Gelgia ist 25.“ → Werte bekannt; nach
//      „Flurina fragt nach einer Zahl.“ → Wert unbekannt.
//  11. Wert nach Schleife oder Bedingung → unbekannt (konservativ).
//  12. Byte-Summe zur Compile-Zeit: 'Apfel' → 65+112+102+101+108 = 488;
//      „Ä“ → 195+132 = 327 (Bytes, nicht Codepoint 196) [V:F-042].
//
// Division
//  13. Division durch die Konstante 0 → Compile-Fehler [V:F-043].
