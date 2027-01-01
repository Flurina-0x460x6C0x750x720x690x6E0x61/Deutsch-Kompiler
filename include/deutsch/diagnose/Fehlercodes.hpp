#ifndef FEHLERCODES_HPP
#define FEHLERCODES_HPP
/**
 * Datei:       include/deutsch/diagnose/Fehlercodes.hpp
 * Komponente:  diagnose
 *
 * Alle Fehlercodes aus Spezifikationen.md (NFR-04): die internen Fehlercodes
 * (Fehlerfamilien) und die Exit-Codes des Kompilers und der erzeugten
 * Programme.
 *
 * Übliche Form: ein Name, ein Code. Weicht ein Eintrag davon ab, steht die
 * Begründung als Kommentar direkt über ihm oder am Anfang des Abschnitts.
 *
 * Namen: FEHLERCODE_<Beschreibung> für interne Codes, EXITCODE_<Beschreibung>
 * für Exit-Codes, in Großbuchstaben.
 */

// =============================================================================
// Interne Fehlercodes (NFR-04)
// =============================================================================
// Die internen Codes sind Rückgabewerte von Funktionen und bestimmen den
// Meldungstext (NFR-03). Codes über 255 sind keine Exit-Codes; jede Familie
// wird auf ihren Exit-Code abgebildet (siehe unten).

#define FEHLERCODE_ERFOLG 0
#define FEHLERCODE_ALLGEMEINER_KOMPILIERFEHLER 1

// Die Spezifikation legt für jede Fehlerfamilie nur einen Bereich fest und
// noch keine einzelnen Codes je Meldung. Statt eines einzelnen Codes stehen
// deshalb je Familie der erste (_ANFANG) und der letzte Code (_ENDE) des
// Bereichs.
#define FEHLERCODE_CLI_UND_AUFRUFFEHLER_ANFANG 100
#define FEHLERCODE_CLI_UND_AUFRUFFEHLER_ENDE 199
#define FEHLERCODE_DATEIFEHLER_ANFANG 200
#define FEHLERCODE_DATEIFEHLER_ENDE 299
#define FEHLERCODE_MODULE_UND_BIBLIOTHEKEN_ANFANG 300
#define FEHLERCODE_MODULE_UND_BIBLIOTHEKEN_ENDE 399
#define FEHLERCODE_LEXIK_UND_FORMATIERUNG_ANFANG 400
#define FEHLERCODE_LEXIK_UND_FORMATIERUNG_ENDE 499
#define FEHLERCODE_SYNTAX_UND_GRAMMATIK_ANFANG 500
#define FEHLERCODE_SYNTAX_UND_GRAMMATIK_ENDE 599
#define FEHLERCODE_TYPEN_UND_SEMANTIK_ANFANG 600
#define FEHLERCODE_TYPEN_UND_SEMANTIK_ENDE 699
#define FEHLERCODE_LAUFZEITFEHLER_ANFANG 700
#define FEHLERCODE_LAUFZEITFEHLER_ENDE 799

// Die Fehlercodes der Testfunktionen sind die negierten Werte dieser Codes.
// Sie stehen nicht hier, sondern nach NFR-04 in einer eigenen Header-Datei im
// Ordner tests.

// =============================================================================
// Exit-Codes des Kompilers und der erzeugten Programme (NFR-04)
// =============================================================================

#define EXITCODE_ERFOLG 0

// Gilt auch, wenn die gesammelten Fehler aus mehreren Familien stammen, und
// für alle Fehler bei den Master-Tabellen der Zufallszahlen (REQ-SEM-03).
#define EXITCODE_ALLGEMEINER_KOMPILIERFEHLER 1

#define EXITCODE_CLI_UND_AUFRUFFEHLER 2

// Gilt auch für Laufzeitfehler bei Dateioperationen des erzeugten Programms
// (Datei kann nicht angelegt werden, fehlende Rechte, ungültiges UTF-8),
// abweichend von den übrigen Laufzeitfehlern (REQ-SYN-06, REQ-SEM-06).
#define EXITCODE_DATEIFEHLER 3

#define EXITCODE_MODULE_UND_BIBLIOTHEKEN 4
#define EXITCODE_LEXIK_UND_FORMATIERUNG 5
#define EXITCODE_SYNTAX_UND_GRAMMATIK 6

// Gilt auch für einen Überlauf zur Laufzeit (Zahlenwert außerhalb des
// Wertebereichs), abweichend von den übrigen Laufzeitfehlern (REQ-SYN-01,
// REQ-SEM-06).
#define EXITCODE_TYPEN_UND_SEMANTIK 7

#define EXITCODE_LAUFZEITFEHLER 8

// Die folgenden Einträge sind keine einzelnen Exit-Codes, sondern Bereiche,
// die die Spezifikation reserviert; statt eines einzelnen Codes stehen
// deshalb der erste (_ANFANG) und der letzte Code (_ENDE) des Bereichs.
#define EXITCODE_RESERVIERT_KOMPILERFEHLER_ANFANG 9
#define EXITCODE_RESERVIERT_KOMPILERFEHLER_ENDE 63
// Optionale Nutzung gemäß sysexits.h.
#define EXITCODE_SYSEXITS_ANFANG 64
#define EXITCODE_SYSEXITS_ENDE 78
#define EXITCODE_RESERVIERT_ERWEITERUNGEN_ANFANG 79
#define EXITCODE_RESERVIERT_ERWEITERUNGEN_ENDE 125

// Diese beiden Codes vergibt nicht der Kompiler, sondern die Shell; sie
// stehen hier, weil die Spezifikation sie in der Tabelle der Exit-Codes
// führt.
#define EXITCODE_BEFEHL_NICHT_AUSFUEHRBAR 126
#define EXITCODE_BEFEHL_NICHT_GEFUNDEN 127

// Reserviert für Signalkonventionen bzw. Erweiterungen.
#define EXITCODE_RESERVIERT_SIGNALE_ANFANG 128
#define EXITCODE_RESERVIERT_SIGNALE_ENDE 192
#define EXITCODE_RESERVIERT_ANFANG 193
#define EXITCODE_RESERVIERT_ENDE 255

#endif // FEHLERCODES_HPP
