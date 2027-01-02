#ifndef MODULAUFLOESUNG_HPP
#define MODULAUFLOESUNG_HPP
/**
 * Datei:       include/deutsch/module/Modulaufloesung.hpp
 * Komponente:  module (Namensraum deutsch::module)
 *
 * Verantwortung
 * -------------
 * Ordnet jede Importanweisung („Das Modul <Bibliothekname> wird
 * eingebunden.“) einer konkreten Quelldatei des aktuellen Kompilerlaufs zu
 * und prüft das Verhältnis zwischen den auf der Kommandozeile übergebenen
 * Bibliotheken und den tatsächlich eingebundenen (REQ-MOD-01 bis REQ-MOD-04,
 * REQ-MOD-07). Meldet außerdem fehlende, unlesbare und leere Dateien, soweit
 * die Meldung von der Einbindung abhängt (REQ-FILE-07, REQ-FILE-08).
 *
 * Rolle in der Pipeline
 * ---------------------
 * Nach dem Parsen ALLER Dateien (die Importanweisungen stehen erst im AST
 * fest), vor dem Aufbau des Abhängigkeitsgraphen. Läuft auch dann, wenn es
 * bereits Datei- oder Syntaxfehler gibt. Ergebnis ist eine Tabelle
 * Modul → Liste eingebundener Module, die module/Abhaengigkeitsgraph
 * sortiert.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Struktur Modul
//   - name (Bibliothekname = Dateiname ohne Endung, REQ-MOD-01), DateiId,
//     Verweis auf den AST (Programm-Knoten), Flag istHauptprogramm, Liste der
//     Importe (je ModulImport-Knoten: Zielname + Quellbereich für
//     Diagnosen), nach der Auflösung: Liste der Ziel-Module.
//
// Klasse Modulaufloesung
//   - Konstruktor: Quellverwaltung, Liste der geparsten Programme (Index 0 =
//     Hauptprogramm, REQ-CLI-01), Liste der nicht ladbaren Dateien
//     (Ladefehler), DiagnoseSammler.
//   - Methode loese() → Liste von Modulen mit aufgelösten Importen.
//     Meldet:
//       FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN        (REQ-MOD-02)
//       HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN      (REQ-MOD-03)
//       Hinweis zur mehrfachen Einbindung in derselben Datei (REQ-MOD-04;
//         Text in der Spezifikation noch nicht festgelegt)
//       FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME,
//       FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME,
//       FEHLER_BIBLIOTHEK_MEHRERE_PFADE,
//       FEHLER_HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN  (REQ-MOD-07)
//       FEHLER_DATEI_FEHLT,
//       FEHLER_EINGEBUNDENE_DATEI_FEHLT,
//       FEHLER_DATEI_KEINE_LESERECHTE             (REQ-FILE-07)
//       HINWEIS_BIBLIOTHEK_LEER                   (REQ-FILE-08)
//
// Exportierte Namen (Schnittstelle für die Semantik, REQ-MOD-05)
//   - Die Modulauflösung entscheidet NICHT über Sichtbarkeit; sie liefert
//     nur, wer wen einbindet. Die Semantik setzt die Regeln um: Funktionen,
//     Strukturen und Top-Level-Variablen werden exportiert und nur
//     qualifiziert angesprochen (<Bibliothekname>.<Name>), und nur aus
//     Bibliotheken, die die Datei selbst einbindet (nicht transitiv). Was
//     nach dem Marker oder dem festen Endpunkt steht, wird nicht exportiert
//     (REQ-MOD-06, REQ-SEM-07).

// =============================================================================
// Algorithmen / Ablauf
// =============================================================================
//
// 1. Tabelle Bibliothekname → übergebene Dateien aufbauen.
// 2. Mehrfach übergebenes Hauptprogramm (derselbe absolute Pfad wie die erste
//    Datei): nur FEHLER_HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN, genau einmal.
// 3. Für jeden Importknoten jeder Datei den Namen nachschlagen:
//    - nicht übergeben → FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN, auch wenn nichts
//      aus der Bibliothek verwendet wird. Im Dateisystem wird nicht gesucht.
//    - mehrfach übergeben → FEHLER_BIBLIOTHEK_MEHRERE_PFADE an jeder
//      Einbindung.
//    - übergeben, aber nicht vorhanden → FEHLER_EINGEBUNDENE_DATEI_FEHLT mit
//      dem Namen der einbindenden Datei.
//    - in derselben Datei schon eingebunden → Hinweis, sonst ohne Wirkung.
//    Mit den reservierten Wörtern wird der Name nicht abgeglichen
//    (REQ-LEX-01).
// 4. Dateien, die keine andere Datei einbindet:
//    - mehrfach übergeben → eine Meldung FEHLER_ZWEI_… bzw. bei mehr als zwei
//      Dateien FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME.
//    - nicht vorhanden → FEHLER_DATEI_FEHLT (auch beim Hauptprogramm).
//    - sonst HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN; die Bibliothek gilt danach
//      als nicht übergeben und wird weder analysiert noch eingebaut. Ihre
//      Dateifehler bleiben Fehler (REQ-FILE-04, REQ-FILE-07).
// 5. Bibliothek ohne Anweisung → HINWEIS_BIBLIOTHEK_LEER, bei Bedarf
//    zusätzlich zum Hinweis aus 4 (REQ-FILE-08).

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - ast: liest ModulImport-Knoten (nur oberste Ebene; in Blöcken und
//   Funktionskörpern lehnt der Parser sie ab, EBNF simple_statement).
// - module/Abhaengigkeitsgraph: erhält die aufgelösten Kanten.
// - semantik/Symboltabelle: verwendet die Modulliste für Sichtbarkeit.
// - treiber/Treiber: ruft auf.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-003: Bibliothekname = Dateiname ohne Endung, keine Suchpfade, fehlende
//   Übergabe ist ein Fehler, überflüssige ein Hinweis (REQ-MOD-01 bis
//   REQ-MOD-03).
// - F-004: Mehrfache Einbindung (REQ-MOD-04), Zyklen erlaubt (REQ-MOD-10).
// - F-005: Nur qualifizierter Zugriff, nicht transitiv (REQ-MOD-05).
// - F-006: Top-Level-Code von Bibliotheken wird nie ausgeführt (REQ-MOD-08).
// - F-007: Gesamtprogramm in einer Binärdatei (REQ-MOD-09).
// - F-027: „eingebunden“ und „aufgerufen“ sind gleichwertig, weitere
//   Synonyme in Synonyme.md, Abschnitt 4 (REQ-LEX-08).
// - F-038: Einbindungen nur auf oberster Ebene (EBNF simple_statement).

#endif // MODULAUFLOESUNG_HPP
