/**
 * @file Datei.cpp
 * @brief Komponente: Laufzeitbibliothek – Dateioperationen.
 *
 * Verantwortung:
 *   Umsetzung von REQ-SYN-06 (Beispiel 26):
 *     „Emma.txt notiert sich: ...“ / „schreibt sich auf: ...“ → Anhängen
 *     „Emma.txt wird mit: ... überschrieben“                  → Überschreiben
 *     „Flurina liest Emma.txt und merkt sich was drinnen steht“ → Lesen
 *   Alles UTF-8, beim Schreiben mit automatischem Zeilenumbruch.
 *
 * Rolle in der Pipeline:
 *   Laufzeitgegenstück der DateiOperation-Knoten.
 */

#include "deutsch_laufzeit/Laufzeit.hpp"

// ---------------------------------------------------------------------------
// Geplante Typen und Schnittstellen
// ---------------------------------------------------------------------------
//
// Funktionen:
//   - deu_datei_anhaengen(Dateiname, Text, Fehlerort)
//   - deu_datei_schreiben(Dateiname, Text, Fehlerort)
//   - deu_datei_lesen(Dateiname, Fehlerort) → Text (gesamter Inhalt)
//
// Dateiname: nullterminierter UTF-8-Text aus dem FILE_TOKEN (z. B.
// „Emma.txt“), relativ zum Arbeitsverzeichnis des laufenden Programms
// (vorläufig, F-024).
//
// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
//   - Jede Operation öffnet und schließt die Datei selbst (wie im
//     Python-Äquivalent mit „with open“); kein Dateizustand zwischen
//     Anweisungen.
//   - Schreiben: Bytes des Textes + „\n“ (immer LF, auch unter Windows –
//     vorläufig, F-067). Binärmodus, damit keine Umwandlung erfolgt.
//   - Lesen: ganze Datei in einen Text; Zeilenumbrüche bleiben enthalten.
//   - Windows: Dateinamen von UTF-8 nach UTF-16 umwandeln und die
//     Wide-API verwenden, sonst scheitern Umlaute im Namen.
//   - Es werden KEINE Erfolgsmeldungen ausgegeben (anders als das
//     C++-Äquivalent von Beispiel 26, siehe F-064).
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen (F-067)
// ---------------------------------------------------------------------------
//
//   - Datei existiert beim Schreiben nicht: wird samt fehlender
//     Verzeichnisse angelegt, danach prüfen, ob sie existiert; sonst
//     „[LAUFZEITFEHLER]: Die Datei <Dateiname> konnte nicht angelegt
//     werden.“ (FF-109, FF-121).
//   - Datei existiert beim Lesen nicht: nicht anlegen, sondern
//     „[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht vorhanden.“,
//     Exit-Code 3 (FF-121).
//   - Relative Pfade: vom Ordner aus auflösen, in dem das Programm liegt,
//     nicht vom Arbeitsverzeichnis (FF-128). Den Ordner einmal beim
//     Programmstart ermitteln (unter Linux z. B. über /proc/self/exe).
//   - Keine Schreib-/Leserechte, Verzeichnis statt Datei, Platte voll:
//     Laufzeitfehler (Fehler.cpp) ohne Zeilenangabe, Exit-Code 3
//     (REQ-SYN-06, FF-071, FF-087); Texte: REQ-SYN-06 (FF-109).
//   - Gelesene Datei ist kein gültiges UTF-8: Laufzeitfehler, Datei
//     vorher sauber schließen (REQ-SYN-06), Exit-Code 3.
//   - Dateinamen stehen immer fest im Quelltext; Dateinamen aus Variablen
//     oder Eingaben gibt es in der Erstversion nicht (FF-092).
//   - Der zu schreibende Text kommt bereits interpoliert an: Platzhalter
//     „<Name>“/„[Name]“ werden auch beim Schreiben in Dateien ersetzt
//     (REQ-SEM-01, FF-101); das erledigt der generierte Code.
//   - Leere Datei → leerer Text.
//   - Sehr große Dateien: Größe vorab ermitteln, sonst schrittweise lesen.
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-024 (Pfade), F-067 (Fehlerverhalten, Zeilenumbruch), F-070.
