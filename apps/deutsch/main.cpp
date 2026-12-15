/**
 * Datei:       apps/deutsch/main.cpp
 * Komponente:  Anwendung „deutsch“ (Einstiegspunkt der Kommandozeile)
 *
 * Verantwortung
 * -------------
 * Einziger Einstiegspunkt des ausführbaren Kompilers `deutsch`. Diese Datei
 * soll so dünn wie möglich bleiben: Sie wandelt die Programmargumente in
 * eine Liste von UTF-8-Zeichenketten um, ruft die Gesamtschnittstelle des
 * Treibers auf (deutsch::treiber::fuehreAus, siehe
 * include/deutsch/treiber/Treiber.hpp) und gibt deren Exit-Code an das
 * Betriebssystem zurück. Jegliche Logik liegt in den Bibliotheken unter
 * src/, damit sie ohne diese Datei testbar ist.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Vor allen Phasen; ruft nur den Treiber.
 *
 * Build-Hinweis
 * -------------
 * Solange diese Datei nur Kommentare enthält, existiert keine Funktion
 * main – ein ausführbares Ziel ließe sich nicht linken. Das CMake-Ziel
 * `deutsch` wird deshalb nur gebaut, wenn die CMake-Option
 * DEUTSCH_TREIBER_BAUEN=ON gesetzt ist (Standard: OFF). Sobald main hier
 * implementiert ist, wird der Standard der Option auf ON umgestellt.
 */

#include "deutsch/treiber/Treiber.hpp"

// =============================================================================
// Geplanter Ablauf
// =============================================================================
//
// 1. Plattformvorbereitung
//    - Linux: argv ist bereits eine Bytefolge (in der Regel UTF-8) und wird
//      unverändert übernommen.
//    - Windows: Argumente als UTF-16 lesen (wmain oder GetCommandLineW +
//      CommandLineToArgvW) und nach UTF-8 umwandeln; Konsolen-Ausgabe auf
//      UTF-8 umstellen (SetConsoleOutputCP), damit Umlaute in Meldungen
//      korrekt erscheinen (F-064 betrifft dasselbe Thema in der Laufzeit).
//      Plattformcode in einer kleinen, getrennten Hilfsdatei kapseln.
// 2. Argumentliste (ohne Programmnamen) an den Treiber übergeben, zusammen
//    mit Referenzen auf std::cout/std::cerr.
// 3. Rückgabewert des Treibers (ExitCode, siehe Treiber.hpp) als Rückgabe
//    von main verwenden.
//
// Ausnahmen werden NICHT hier abgefangen, sondern bereits im Treiber
// (einheitliche Meldung „Interner Kompilerfehler“, Exit-Code 3).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-002: Verhalten bei leerem Aufruf/Optionen (im Treiber/Kommandozeile).
// - F-010: Exit-Codes.
