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
 *  Struktur, Array) von einer Variablen in eine andere gelangt, wird als
 *  KOPIE oder REFERENZ gekennzeichnet. Außerdem wird bestimmt, welche
 *  Quellen nach dem Kopieren geleert werden und wo Referenzen vor einem
 *  Scope-Ende eine tiefe Kopie erhalten.
 *
 *  Rolle in der Pipeline: letzter Semantik-Pass.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Schnittstelle
 * ----------------------------------------------------------------------------
 *  - Weitergabeart (Aufzählung): KOPIE_TIEF, KOPIE_TIEF_UND_LEEREN,
 *    REFERENZ, WERT (Skalare).
 *  - „analysiereReferenzen“: setzt die Annotation an Zuweisungen,
 *    ListeUebergeben, ListeWeitergeben, ListeZeigen, Aufrufargumenten und
 *    Rückgaben; setzt am Symbol „istReferenz“; vermerkt an Scope-Enden die
 *    nötigen Kopien.
 *
 * ----------------------------------------------------------------------------
 *  Regeln (REQ-SYN-03)
 * ----------------------------------------------------------------------------
 *  - „übergibt“, „kopiert“ und Synonyme, normale Zuweisungen und die
 *    Übergabe von Strukturen → KOPIE_TIEF.
 *  - „schenkt“, „vermacht“, „vererbt“ → KOPIE_TIEF_UND_LEEREN: Ist die
 *    Quelle eine Variable, enthält sie danach eine leere Liste bzw. den
 *    Standardwert ihres Typs. Eine Liste, die direkt in der Anweisung
 *    steht, wird nicht geleert; beide Variablen behalten sie.
 *  - „zeigt“ und Synonyme (Synonyme.md, Abschnitt 5, z. B. „teilt … mit“) →
 *    REFERENZ: beide Namen verweisen auf dieselbe Laufzeitinstanz (Bsp. 27:
 *    Löschen über Emma wirkt auf Flurina).
 *  - Funktionsargumente → KOPIE_TIEF, außer der Parameter ist als Referenz
 *    deklariert („… und eine Referenz ist“); dann REFERENZ, auch bei
 *    Zahlen und Texten.
 *  - int, double und str sonst immer WERT.
 *  - Scope-Ende: Zeigen Referenzen von außen auf eine lokale Variable, deren
 *    Scope endet, erhalten sie vorher eine tiefe Kopie; danach gibt der
 *    Garbage Collector die lokale Variable frei. Eine Referenz hält kein
 *    Objekt künstlich am Leben.
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - Typpruefung: liefert, welche Werte zusammengesetzt sind.
 *  - Symboltabelle: Scopes und Referenz-Beziehungen.
 *  - codegen: erzeugt die Laufzeitaufrufe für Kopieren und Leeren gemäß
 *    Annotation.
 *  - runtime/src/Speicher.cpp: Garbage Collector. Die Freigabe selbst
 *    braucht keine Kennzeichnung durch diesen Pass.
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-047 Scopes sind Funktionen, Schleifen und Verzweigungen (REQ-SYN-08).
 *  F-057 Listen weitergeben (REQ-SYN-13).
 *  F-058 Kopie oder Referenz, Scope-Ende (REQ-SYN-03).
 *  F-059 Garbage Collector, keine Referenzzählung (REQ-SYN-03).
 *  SF-094 „schenkt“, „vermacht“, „vererbt“ leeren die Quelle (REQ-SYN-03).
 */

#endif // REFERENZANALYSE_HPP
