#pragma once

/**
 * @file Werkzeugkette.hpp
 * @brief Komponente: codegen – Aufruf von LLVM-Backend und Linker.
 *
 * Verantwortung:
 *   Wandelt den vom LlvmIrGenerator erzeugten IR-Text in eine native,
 *   ausführbare Datei um. Vorläufige Entscheidung (F-071, Variante a):
 *   Das IR wird in eine temporäre .ll-Datei geschrieben und mit „clang“
 *   übersetzt; clang übernimmt dabei Optimierung, Objekterzeugung und den
 *   Linkeraufruf inklusive Laufzeitbibliothek.
 *
 * Rolle in der Pipeline:
 *   Letzter Schritt nach der Codeerzeugung, aufgerufen vom treiber/Treiber.
 */

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Struktur WerkzeugkettenOptionen
//   - Pfad/Name der Ausgabedatei (F-001: vorläufig Name des Hauptprogramms
//     ohne Endung im aktuellen Verzeichnis; unter Windows mit „.exe“).
//   - Zielplattform (Host, Linux x86-64, Windows x86-64; F-001).
//   - Optimierungsstufe (Standard -O2 für Benutzerprogramme).
//   - Pfad zur Laufzeitbibliothek (statische Bibliothek
//     „libdeutsch_laufzeit.a“ bzw. „deutsch_laufzeit.lib“); Standard:
//     relativ zum Installationsort des Kompilers, überschreibbar per
//     Umgebungsvariable (z. B. DEUTSCH_LAUFZEIT) für Tests im Build-Baum.
//   - Optional expliziter Pfad zu clang (Umgebungsvariable DEUTSCH_CLANG).
//   - Schalter „Zwischendateien behalten“ (für Fehlersuche).
//
// Klasse Werkzeugkette
//   - Operation „findeClang“: sucht das Werkzeug (siehe .cpp), meldet
//     einen verständlichen Fehler, wenn es fehlt.
//   - Operation „erzeugeBinaerdatei“: nimmt IR-Text und Optionen, liefert
//     Erfolg/Misserfolg; Fehler werden über den DiagnoseSammler gemeldet.
//
// ---------------------------------------------------------------------------
// Zusammenspiel mit anderen Komponenten
// ---------------------------------------------------------------------------
//
//   - treiber/Treiber ruft die Werkzeugkette nach dem LlvmIrGenerator auf.
//   - diagnose/DiagnoseSammler und diagnose/Meldungskatalog: Meldungen wie
//     „clang wurde nicht gefunden“, „Linken fehlgeschlagen“.
//   - runtime/: Die Laufzeitbibliothek wird vom Build-System erzeugt; ihr
//     Pfad muss der Werkzeugkette bekannt sein (CMake kann ihn als
//     Kompilierzeitkonstante bereitstellen).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-001 (Ausgabename, Ziel), F-007 (Bibliotheksartefakte), F-071
//   (clang vs. LLVM-API, Linker, Windows-SDK).
