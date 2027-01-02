#ifndef KONSTANTENFALTUNG_HPP
#define KONSTANTENFALTUNG_HPP
/**
 * ============================================================================
 *  Datei:        src/semantik/Konstantenfaltung.hpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Ermittelt Compile-Zeit-Werte von Ausdrücken und Variablen und nutzt sie
 *  für:
 *   - die von der Spezifikation geforderte Faltung von Zufallszahlen mit
 *     genau einem gültigen Wert (REQ-SEM-03: „zwischen 5 und 7“ → 6),
 *   - die Bytesumme konstanter Strings (REQ-SYN-02) zur Compile-Zeit,
 *   - die Erkennung der Division durch die Konstante 0 (F-043),
 *   - die Bereitstellung der Werte von Frager/Gefragtem für die
 *     DialogAnalyse (REQ-SEM-01).
 *  Allgemeine Optimierung ist NICHT Ziel dieses Passes (eigene
 *  Optimierungen stehen, falls nötig, in codegen); gefaltet wird nur, wo die Spezifikation es verlangt oder die
 *  Diagnose es braucht.
 *
 *  Rolle in der Pipeline: nach Typpruefung, vor DialogAnalyse.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - KonstWert: variantartiger Wert {int64, double, UTF-8-String} oder
 *    „unbekannt“.
 *  - „falteKonstanten“: Programm(e), Symboltabelle, DiagnoseSammler;
 *    setzt den Annotationsslot „konstante“ an Ausdrücken.
 *  - „konstanterWertVon(Symbol, Programmpunkt)“: Abfrage für die
 *    DialogAnalyse – Wert einer Variablen an einer bestimmten Anweisung,
 *    falls statisch bekannt.
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - Typpruefung: liefert Typen und Konvertierungsknoten (Faltung muss
 *    Konvertierungen exakt wie die Laufzeit auswerten).
 *  - DialogAnalyse: einziger Kunde von konstanterWertVon, und nur für die
 *    automatische Ersetzung, die bestehen bleibt und eine Warnung erzeugt,
 *    wenn keine Zahl passt (FF-112, FF-124, FF-130).
 *  - codegen: verwendet gefaltete Konstanten statt Laufzeitaufrufen
 *    (insb. Zufall mit einem einzigen Wert).
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-019 (Überlauf bei Faltung), F-042 (Bytesumme), F-043 (Division),
 *  F-062 (welche Werte die DialogAnalyse braucht), F-063 (Faltungsregel
 *  für double).
 */

#endif // KONSTANTENFALTUNG_HPP
