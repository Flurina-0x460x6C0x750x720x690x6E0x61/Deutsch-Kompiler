#ifndef REFERENZANALYSE_HPP
#define REFERENZANALYSE_HPP
/**
 * ============================================================================
 *  Datei:        src/semantik/Referenzanalyse.hpp   (INTERN)
 *  Komponente:   semantik
 *  Namespace:    deutsch::semantik::intern
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Umsetzung von REQ-SYN-03 (Referenzen, Deep Copy, Speicherverwaltung) auf
 *  AST-Ebene: Jede Stelle, an der ein zusammengesetzter Wert (Liste,
 *  Struktur, Array, ggf. String) von einer Variablen in eine andere
 *  gelangt, wird als KOPIE oder REFERENZ gekennzeichnet. Außerdem werden
 *  die Stellen bestimmt, an denen der Codegen Referenzzählungs-Operationen
 *  einfügen muss.
 *
 *  Rolle in der Pipeline: letzter Semantik-Pass.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - Weitergabeart (Aufzählung): KOPIE_TIEF, REFERENZ, WERT (Skalare).
 *  - „analysiereReferenzen“: setzt die Annotation an Zuweisungen,
 *    ListeUebergeben, ListeZeigen, Aufrufargumenten und Rückgaben; setzt
 *    am Symbol „istAliasVon“.
 *
 * ----------------------------------------------------------------------------
 *  Regeln (Vorschlag gemäß F-058 a)
 * ----------------------------------------------------------------------------
 *  - „übergibt“, „kopiert“, „schenkt“ → KOPIE_TIEF (REQ-SYN-03); normale
 *    Zuweisung eines zusammengesetzten Werts ebenfalls KOPIE_TIEF.
 *  - „zeigt“, „teilt“ → REFERENZ: beide Namen verweisen auf dieselbe
 *    Laufzeitinstanz (Bsp. 27: Emma.pop() wirkt auf Flurina).
 *  - Funktionsargumente: Skalare als WERT; Listen gemäß F-058 (Vorschlag:
 *    KOPIE_TIEF, da „übergibt“ ein Kopierverb ist).
 *  - Skalare (int/double) immer WERT. Strings sind unveränderlich →
 *    Teilen der Instanz ist beobachtbar gleich einer Kopie (keine
 *    Kennzeichnung nötig).
 *
 *  „Verlässt eine referenzierte lokale Variable ihren Scope, wandelt der
 *  Kompiler sie vor Scope-Ende automatisch in eine tiefe Kopie um“:
 *  Mit Referenzzählung (F-059 a) bleibt das Objekt am Leben, solange eine
 *  Referenz existiert – beobachtbar gleichwertig. Der Pass muss daher nur
 *  sicherstellen, dass Referenzen über Scope-Grenzen (Rückgabe aus
 *  Funktionen, Zuweisung an globale Variable) korrekt gezählt werden.
 *  Falls F-058 eine echte Kopie verlangt (z. B. weil das Original danach
 *  weiterverändert und die Entkopplung beobachtbar sein soll), wird hier
 *  eine Escape-Analyse ergänzt, die an Scope-Enden Kopieroperationen
 *  einfügt.
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - Typpruefung: liefert, welche Werte zusammengesetzt sind.
 *  - Symboltabelle: Alias-Beziehungen.
 *  - codegen: erzeugt deu_*_kopiere, deu_referenz_erhoehen/-verringern
 *    (Laufzeit, Präfix deu_) gemäß Annotation.
 *  - laufzeit/Speicher: Referenzzählung.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-047 (was ist ein lokaler Scope), F-057 (Listen), F-058 (gesamte
 *  Semantik), F-059 (RAII vs. GC).
 */

#endif // REFERENZANALYSE_HPP
