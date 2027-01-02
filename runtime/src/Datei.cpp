/**
 * @file Datei.cpp
 * @brief Komponente: Laufzeitbibliothek – Dateioperationen.
 *
 * Verantwortung:
 *   Umsetzung von REQ-SYN-06 (Beispiel 26; Synonyme: Synonyme.md,
 *   Abschnitt 7):
 *     „Emma.txt notiert sich: ...“ / „schreibt sich auf: ...“ → Anhängen
 *     „Emma.txt wird mit: ... überschrieben“                  → Überschreiben
 *     „Flurina liest Emma.txt und merkt sich was drinnen steht“ → Lesen
 *   Alles UTF-8, beim Schreiben mit automatischem Zeilenumbruch.
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück der Knoten DateiSchreiben und DateiLesen.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Funktionen:
//   - deu_datei_anhaengen(Name, Text)
//   - deu_datei_schreiben(Name, Text)
//   - deu_datei_lesen(Name) → Text (gesamter Inhalt)
//
// Name: nullterminierter UTF-8-Text aus dem FILE_TOKEN, mit oder ohne Pfad;
// der Kompiler hat „\ “ bereits in ein Leerzeichen umgewandelt
// (REQ-LEX-05). Er steht immer fest im Quelltext; Dateinamen aus Variablen
// oder Eingaben gibt es in der Erstversion nicht (REQ-SYN-06).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   - Jede Operation öffnet und schließt die Datei selbst (wie im
//     Python-Äquivalent mit „with open“); kein Dateizustand zwischen
//     Anweisungen. Zugriff über direkte Systemaufrufe (NFR-01).
//   - Relative Pfade: vom Ordner aus auflösen, in dem das Programm liegt,
//     nicht vom Arbeitsverzeichnis (REQ-SYN-06). Der Ordner wird einmal
//     ermittelt (unter Linux z. B. über /proc/self/exe).
//   - Schreiben: Bytes des Textes + „\n“ (immer LF). Variablen hat der
//     generierte Code vorher in einen Text umgewandelt, Platzhalter
//     „<Name>“/„[Name]“ im Literal bereits ersetzt (REQ-SEM-01).
//   - Lesen: ganze Datei in einen Text; Zeilenumbrüche bleiben enthalten.
//     Danach Prüfung auf gültiges UTF-8.
//   - Es werden keine Erfolgsmeldungen ausgegeben.
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen (REQ-SYN-06)
// ---------------------------------------------------------------------------
//
//   Alle Dateifehler sind Laufzeitfehler auf stderr ohne Zeilenangabe, aber
//   mit dem Exit-Code 3 (REQ-SEM-06). Texte: Makros LAUFZEITFEHLER_DATEI_*.
//
//   - Datei existiert beim Schreiben nicht: wird samt fehlender
//     Verzeichnisse angelegt, danach prüfen, ob sie existiert; sonst
//     LAUFZEITFEHLER_DATEI_NICHT_ANGELEGT.
//   - Datei existiert beim Lesen nicht: nicht anlegen;
//     LAUFZEITFEHLER_DATEI_NICHT_VORHANDEN.
//   - Fehlende Rechte: LAUFZEITFEHLER_DATEI_KEINE_SCHREIBRECHTE bzw.
//     LAUFZEITFEHLER_DATEI_KEINE_LESERECHTE.
//   - Gelesene Datei ist kein gültiges UTF-8: Datei zuerst sauber
//     schließen, dann LAUFZEITFEHLER_DATEI_NICHT_UTF8.
//   - Verzeichnis statt Datei, Platte voll, Lesefehler: ebenfalls
//     Dateifehler; Text in der Spezifikation noch nicht festgelegt.
//   - Leere Datei → leerer Text. Ein UTF-8-BOM am Anfang: Behandlung in der
//     Spezifikation nur für Quelldateien festgelegt (REQ-FILE-06).
//   - Sehr große Dateien: Größe vorab ermitteln, sonst schrittweise lesen.
//
// ---------------------------------------------------------------------------
// Geklärte Fragen
// ---------------------------------------------------------------------------
//
//   - F-024: Pfade erlaubt, beliebige Endung, fest im Quelltext
//     (REQ-LEX-05, REQ-SYN-06).
//   - F-067: Anlegen beim Schreiben, Fehler beim Lesen, Zeilenumbruch „\n“
//     (REQ-SYN-06).
//   - F-070: Exit-Code 3 bei Dateifehlern (REQ-SEM-06).
