/**
 * Datei:       apps/deutsch/main.cpp
 * Komponente:  Anwendung „deutsch“ (Einstiegspunkt der Kommandozeile)
 *
 * Verantwortung
 * -------------
 * Einziger Einstiegspunkt des ausführbaren Kompilers `deutsch`. Diese Datei
 * soll so dünn wie möglich bleiben: Sie wandelt die Programmargumente in
 * eine Liste von Zeichenketten um, ruft die Gesamtschnittstelle des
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
// 1. argv ist unter Linux, der einzigen unterstützten Plattform (NFR-01),
//    bereits eine Bytefolge (in der Regel UTF-8) und wird unverändert
//    übernommen.
// 2. Argumentliste (ohne Programmnamen) an den Treiber übergeben, zusammen
//    mit Referenzen auf std::cout/std::cerr.
// 3. Rückgabewert des Treibers (Exit-Code nach NFR-04, siehe
//    diagnose/Fehlercodes.hpp) als Rückgabe von main verwenden.
//
// Ausnahmen werden NICHT hier abgefangen, sondern bereits im Treiber
// (siehe Treiber.cpp, Randfälle).

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-002: Hilfetext und Exit-Code 2 bei leerem Aufruf (REQ-CLI-03, im
//   Treiber/Kommandozeile).
// - F-010: Exit-Codes (NFR-04).
