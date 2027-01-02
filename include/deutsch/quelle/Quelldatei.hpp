#ifndef QUELLDATEI_HPP
#define QUELLDATEI_HPP
/**
 * Datei:       include/deutsch/quelle/Quelldatei.hpp
 * Komponente:  quelle (Namensraum deutsch::quelle)
 *
 * Verantwortung
 * -------------
 * Verwaltung des Inhalts aller Eingabedateien im Speicher. Eine Quelldatei
 * hält den (bereits validierten) UTF-8-Text einer Datei, ihren Pfad, ihren
 * Bibliotheknamen und einen Zeilenindex. Die Quellverwaltung besitzt alle
 * Quelldateien eines Kompilerlaufs und vergibt DateiIds.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Erste Station nach der Kommandozeile: Der Treiber lädt jede Datei über die
 * Quellverwaltung, lässt sie von der Vorprüfung (vorpruefung/Dateipruefung)
 * validieren und übergibt den Text anschließend dem Lexer. Danach dient die
 * Quellverwaltung nur noch zum Nachschlagen (Dateinamen und Positionen in
 * Diagnosen).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Klasse Quelldatei
//   - Unveränderlich nach dem Erzeugen.
//   - Daten: DateiId, Pfad (wie auf der Kommandozeile angegeben und als
//     absoluter Pfad), Bibliothekname (Dateiname ohne Endung, REQ-MOD-01),
//     Inhalt als UTF-8-Byte-Folge (ohne BOM, REQ-FILE-06), Flag „hatte BOM“,
//     Zeilenanfangs-Tabelle (ByteOffsets aller Zeilenanfänge).
//   - Methode inhalt – liefert eine nicht besitzende Sicht auf den Text.
//   - Methode positionVon(ByteOffset) – rechnet in Quellposition um
//     (Zeile per Binärsuche in der Zeilentabelle, Spalte durch Zählen der
//     Codepoints ab Zeilenanfang, NFR-02).
//   - Methode zeilentext(Zeile) – liefert eine Zeile ohne Zeilenende.
//   - Methode anzahlZeilen.
//
// Klasse Quellverwaltung
//   - Besitzt alle Quelldateien eines Laufs; DateiIds sind Indizes.
//   - Methode dateiLaden(Pfad) – liest die Datei binär vollständig ein.
//     Liefert entweder die rohen Bytes (für die Vorprüfung) oder einen
//     Ladefehler. Relative Pfade gelten ab dem Arbeitsverzeichnis, in dem
//     der Kompiler aufgerufen wird (REQ-CLI-01). Die eigentliche Quelldatei
//     wird erst nach erfolgreicher Vorprüfung mit der Methode
//     registrieren(Pfad, Bytes) angelegt.
//   - Methode datei(DateiId) – Zugriff.
//   - Methode dateienNachBibliothekname(Name) – für die Modulauflösung;
//     liefert alle Dateien mit diesem Namen, da eine doppelte Übergabe
//     möglich ist und dort gemeldet wird (REQ-MOD-07).
//   - Methode positionVon(DateiId, ByteOffset) als Bequemlichkeit.
//
// Struktur Ladefehler
//   - Art (NichtGefunden, KeineLeserechte, IstVerzeichnis, LeseFehler). Ein
//     Verzeichnis wird wie eine fehlende Datei gemeldet (REQ-FILE-07).
//     Welche Meldung erscheint, steht in module/Modulaufloesung, da der Text
//     für eine fehlende Datei davon abhängt, ob sie eingebunden wird.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - vorpruefung/Dateipruefung erhält die rohen Bytes VOR der Registrierung,
//   damit Binärdateien gar nicht erst als Quelldatei auftauchen.
// - lexer/Lexer liest über die Sicht auf den Inhalt und erhält die DateiId.
// - diagnose/DiagnoseSammler verwendet die Quellverwaltung, um Dateinamen in
//   Meldungen auszugeben.
// - module/Modulaufloesung fragt Bibliotheknamen und absolute Pfade ab.
// - quelle/Utf8 wird zur Spaltenberechnung (Codepoints zählen) verwendet.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Leere Datei (0 Bytes oder nur BOM): wird registriert, eine Zeile, kein
//   Inhalt. Die Folgen hängen von der Rolle der Datei ab (REQ-FILE-08):
//   Hinweis bei einer Bibliothek, fehlender Endpunkt beim Hauptprogramm.
// - Datei endet ohne Zeilenumbruch: letzte Zeile trotzdem im Index.
// - CRLF: siehe Quelldatei.cpp.
// - Dieselbe Datei mehrfach übergeben (auch einmal relativ, einmal absolut)
//   oder zwei Dateien mit gleichem Bibliotheknamen: immer ein Fehler, den
//   module/Modulaufloesung meldet (REQ-MOD-07). Die Quellverwaltung merkt
//   sich jede Übergabe einzeln, da die Anzahl in der Meldung steht.

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-003: Bibliothekname = Dateiname ohne Endung, auch bei fremder Endung
//   (REQ-MOD-01).
// - F-004: Doppelte Übergabe ist ein Fehler (REQ-MOD-07).
// - F-008: UTF-8-BOM wird übersprungen (REQ-FILE-06); leere Dateien sind
//   zulässig, solange nichts aus ihnen benötigt wird (REQ-FILE-08).
// - F-011: Zeilen und Spalten ab 1, Spalten in Codepoints, Tabulator = eine
//   Spalte, CRLF und LF sind je ein Zeilenumbruch (NFR-02).

#endif // QUELLDATEI_HPP
