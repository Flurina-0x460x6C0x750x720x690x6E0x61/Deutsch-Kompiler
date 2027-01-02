#ifndef QUELLDATEI_HPP
#define QUELLDATEI_HPP
/**
 * Datei:       include/deutsch/quelle/Quelldatei.hpp
 * Komponente:  quelle (Namensraum deutsch::quelle)
 *
 * Verantwortung
 * -------------
 * Verwaltung des Inhalts aller Eingabedateien im Speicher. Eine Quelldatei
 * hält den (bereits validierten) UTF-8-Text einer .deu-Datei, ihren Pfad,
 * ihren Modulnamen und einen Zeilenindex. Die Quellverwaltung besitzt alle
 * Quelldateien eines Kompilerlaufs und vergibt DateiIds.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Erste Station nach der Kommandozeile: Der Treiber lädt jede Datei über die
 * Quellverwaltung, lässt sie von der Vorprüfung (vorpruefung/Dateipruefung)
 * validieren und übergibt den Text anschließend dem Lexer. Danach dient die
 * Quellverwaltung nur noch zum Nachschlagen (Diagnosen, Zeilenausschnitte).
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Klasse Quelldatei
//   - Unveränderlich nach dem Erzeugen.
//   - Daten: DateiId, Pfad (wie auf der Kommandozeile angegeben und als
//     absoluter Pfad), Modulname (Dateiname ohne Endung, siehe F-003),
//     Inhalt als UTF-8-Byte-Folge (ohne BOM), Flag „hatte BOM“,
//     Zeilenanfangs-Tabelle (ByteOffsets aller Zeilenanfänge).
//   - Methode inhalt – liefert eine nicht besitzende Sicht auf den Text.
//   - Methode positionVon(ByteOffset) – rechnet in Quellposition um
//     (Zeile per Binärsuche in der Zeilentabelle, Spalte durch Zählen der
//     Codepoints ab Zeilenanfang).
//   - Methode zeilentext(Zeile) – liefert eine Zeile ohne Zeilenende, für
//     die Darstellung von Diagnosen mit Markierung (^~~~).
//   - Methode anzahlZeilen.
//
// Klasse Quellverwaltung
//   - Besitzt alle Quelldateien eines Laufs; DateiIds sind Indizes.
//   - Methode dateiLaden(Pfad) – liest die Datei binär vollständig ein.
//     Liefert entweder die rohen Bytes (für die Vorprüfung) oder einen
//     Ladefehler (existiert nicht, keine Leserechte, ist Verzeichnis).
//     Die eigentliche Quelldatei wird erst nach erfolgreicher Vorprüfung
//     mit Methode registrieren(Pfad, Bytes) angelegt.
//   - Methode datei(DateiId) – Zugriff.
//   - Methode dateiNachModulname(Name) – für die Modulauflösung.
//   - Methode positionVon(DateiId, ByteOffset) als Bequemlichkeit.
//
// Struktur Ladefehler
//   - Art (NichtGefunden, KeinZugriff, IstVerzeichnis, LeseFehler) und
//     Betriebssystem-Fehlertext. Wird vom Treiber in eine Diagnose aus dem
//     Meldungskatalog übersetzt.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - vorpruefung/Dateipruefung erhält die rohen Bytes VOR der Registrierung,
//   damit Binärdateien gar nicht erst als Quelldatei auftauchen.
// - lexer/Lexer liest über die Sicht auf den Inhalt und erhält die DateiId.
// - diagnose/DiagnoseSammler verwendet die Quellverwaltung, um Dateinamen
//   und Zeilenausschnitte in Meldungen auszugeben.
// - module/Modulaufloesung fragt Modulnamen ab.
// - quelle/Utf8 wird zur Spaltenberechnung (Codepoints zählen) verwendet.

// =============================================================================
// Randfälle und Fehlerbedingungen
// =============================================================================
//
// - Leere Datei: gültig, eine Zeile, kein Inhalt (Warnung? F-008).
// - Datei endet ohne Zeilenumbruch: letzte Zeile trotzdem im Index.
// - CRLF und einzelnes CR: siehe Quelldatei.cpp.
// - Zwei Kommandozeilenargumente, die auf dieselbe Datei zeigen (gleicher
//   absoluter Pfad): Fehler oder Warnung (F-004, doppelte Einbindung).
// - Zwei Dateien mit gleichem Modulnamen aus verschiedenen Verzeichnissen:
//   Konflikt, Fehler (F-003).

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-003: Modulname = Dateiname ohne Endung? Was ist der Modulname einer
//   Datei mit fremder Endung (REQ-FILE-02)?
// - F-008: BOM erlaubt? Leere Datei erlaubt?
// - F-011: Spaltenzählung, Tabulatoren, CRLF.

#endif // QUELLDATEI_HPP
