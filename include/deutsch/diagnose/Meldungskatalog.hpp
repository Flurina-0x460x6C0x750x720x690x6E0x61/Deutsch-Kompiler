#ifndef MELDUNGSKATALOG_HPP
#define MELDUNGSKATALOG_HPP
/**
 * Datei:       include/deutsch/diagnose/Meldungskatalog.hpp
 * Komponente:  diagnose (Namensraum deutsch::diagnose)
 *
 * Verantwortung
 * -------------
 * Einzige Stelle im Kompiler, an der Meldungstexte stehen. Jede Meldung hat
 * einen eindeutigen, stabilen Code, eine Standard-Schwere, eine Textvorlage
 * mit Platzhaltern und die Angabe, ob eine Positionsangabe vorangestellt
 * wird.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Wird von diagnose/Diagnose (Fabrikfunktion erzeuge) und vom
 * DiagnoseSammler (Formatierung) gelesen. Alle anderen Komponenten
 * referenzieren nur Codes.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Struktur Meldungsvorlage
//   - code              – z. B. „E-LEX-003“.
//   - schwere           – Standard-Schwere.
//   - vorlage           – Text mit Platzhaltern {0}, {1}, ...
//   - anzahlArgumente   – zur Prüfung im Debug-Build.
//   - mitPosition       – ob „Datei:Zeile:Spalte:“ vorangestellt wird.
//   - wortlautNormiert  – true, wenn der Text wörtlich aus der
//                         Spezifikation stammt und nicht verändert werden
//                         darf (Tests prüfen diese Texte exakt).
//
// Funktion vorlage(Code) → Meldungsvorlage
// Funktion alleVorlagen() → Liste (für Tests: Eindeutigkeit der Codes,
//                           Platzhalteranzahl, keine leeren Texte).
//
// Code-Schema
//   <Schwere>-<Bereich>-<laufende Nummer>
//   Schwere:  E = Fehler, W = Warnung, H = Hinweis
//   Bereich:  CLI (Kommandozeile), DAT (Datei/Vorprüfung), LEX, SYN
//             (Parser), MOD (Module), NAM (Namen/Scopes), TYP (Typen),
//             SEM (sonstige Semantik), GEN (Codegenerierung), WZK
//             (Werkzeugkette/Linker).
//   Codes werden nie umnummeriert oder wiederverwendet (REQ-VER-01:
//   neue Warnungen = MINOR).

// =============================================================================
// Wörtlich spezifizierte Meldungen (müssen exakt so ausgegeben werden)
// =============================================================================
//
//   W-DAT-001  REQ-FILE-02
//              „Die Datei besitzt nicht die Endung '.deu'.“
//              (Das Präfix „[WARNUNG]:“ und die Position erzeugt der
//              Sammler nach NFR-03; sie stehen nicht in der Vorlage.)
//
//   E-DAT-001  REQ-FILE-04
//              „Die Datei {0} ist nicht in UTF-8 codiert.“ (FF-098)
//
//   E-DAT-002  REQ-FILE-05
//              „Falscher Dateityp.“ (mit Dateinamen nach NFR-03)
//
//   W-TYP-001  REQ-SYN-02
//              „String wird implizit in eine Zahl konvertiert
//              (UTF-8-Byte-Summe).“
//              Zeile und Spalte stehen nach NFR-03 vor dem Text; „In der
//              Zeile …“ steht in keiner Vorlage (FF-120).
//
//   W-TYP-003  REQ-SYN-01 („heißt“ mit einer Zahl)
//              „Die Zahl {0} wird bei „heißt“ in einen Text umgewandelt.“
//              (FF-134; {0} bei Laufzeitwerten 0 bzw. 0,0, FF-136,
//              FF-138; bei „Paul heißt Emma + 2.“ das Ergebnis, FF-138)
//
//   W-TYP-004  REQ-SYN-14 (Rechnen mit Texten)
//              „Es wird mit Texten subtrahiert.“ bzw. „… multipliziert.“,
//              „… dividiert.“ (FF-139)
//
//   E-TYP-001  REQ-SYN-14 (Text mal negative Zahl)
//              „Es wird versucht einen Text weniger als null mal
//              auszugeben.“ (FF-139); zur Laufzeit als
//              „[LAUFZEITFEHLER]: …“, Exit-Code 8 (FF-141)
//
//   W-NAM-001  REQ-SYN-01 (Deklaration ohne Wert, gelesen vor der ersten
//              Zuweisung)
//              „Die Variable {0} hat hier noch keinen Wert.“ (FF-140)
//
//   E-LEX-001  REQ-FILE-05 (Zeichen, die es im Deutschen nicht gibt)
//              „Das Zeichen '{0}' ist außerhalb eines Strings nicht
//              erlaubt.“ (FF-133)
//
//   W-SEM-001  REQ-SEM-01 (automatische Ersetzung)
//              „Keine Zahl in der Antwort entspricht dem Ergebnis der
//              erfragten Rechnung ({0}).“ (FF-130)
//
//   W-TYP-002  REQ-SYN-02 (Struktur-Fallback) – Text NICHT spezifiziert,
//              Vorschlag: „Der Wert wird dem Feld '{0}' der Struktur '{1}'
//              zugewiesen.“ (F-054)

// =============================================================================
// Geplante, nicht spezifizierte Meldungen (Auswahl; Texte vorläufig)
// =============================================================================
//
//   E-CLI-001  Kein Hauptprogramm angegeben.                      (F-002)
//   E-CLI-002  Unbekannte Option '{0}'.                           (F-002)
//   E-DAT-003  Die Datei '{0}' existiert nicht.                   (F-008)
//   E-DAT-004  Die Datei '{0}' kann nicht gelesen werden: {1}     (F-008)
//   W-DAT-002  Die Datei '{0}' ist leer.                          (F-008)
//   E-LEX-002  Nicht geschlossenes Anführungszeichen.             (F-020)
//   E-LEX-003  Typografische Anführungszeichen sind nicht erlaubt (F-020)
//   E-LEX-004  Ungültige Zahl '{0}' (Dezimaltrenner ist das Komma)(F-018)
//   E-LEX-005  Zahl '{0}' ist zu groß.                            (F-019)
//   W-LEX-001  Fehlender Punkt am Ende der Anweisung.             (F-026)
//   E-SYN-001  Unbekannte Anweisung. / Erwartet wurde '{0}'.
//   E-SYN-002  Blöcke können nicht verschachtelt werden.          (F-021)
//   E-SYN-003  Funktionskörper endet vorzeitig ('...' im Körper)  (F-022)
//   E-MOD-001  Modul '{0}' wurde nicht gefunden.                  (F-003)
//   E-MOD-002  Zyklische Abhängigkeit: {0}                        (F-004)
//   W-MOD-001  Bibliothek '{0}' wird nie eingebunden.             (F-003)
//   E-NAM-001  '{0}' ist unbekannt.                               (F-048)
//   E-NAM-002  '{0}' ist bereits eine Funktion.                   (F-049)
//   E-TYP-xxx  Typkonflikte, Division durch 0, Feld unbekannt ... (F-041 ff.)
//   E-SEM-001  Leeres Zufallsintervall (B − A < 2).               (REQ-SEM-03)
//   W-SEM-002  Bedingungsschleife ohne Änderung von '{0}' –
//              Endlosschleife.                                    (F-060)
//   E-WZK-001  Der Linker ld wurde nicht gefunden.                (NFR-01)
//   E-WZK-002  Linker meldet Fehler: {0}                          (NFR-01)
//
// Diese Liste ist der Ausgangspunkt; jede Implementierung einer Prüfung
// ergänzt hier ihren Code.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-010: Präfix für Fehler, Positionsformat.
// - F-072: vollständige Warnungsliste, Abschaltbarkeit.
// - F-073: Sprache, Fachbegriffe.
// - F-009: Bezeichnungen der erkannten Codierungen/Dateitypen.

#endif // MELDUNGSKATALOG_HPP
