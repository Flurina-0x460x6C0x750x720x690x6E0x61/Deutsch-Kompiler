/**
 * ============================================================================
 *  Datei:        src/ast/Ast.cpp
 *  Komponente:   ast
 *  Namespace:    deutsch::ast
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Implementierung der wenigen nicht-trivialen Teile der Knotenklassen aus
 *  include/deutsch/ast/Ast.hpp. Die meisten Knoten sind reine
 *  Datenbehälter; hier liegen nur:
 *    - die Annahme-Methoden für den Besucher (Double Dispatch), sofern sie
 *      nicht inline im Header stehen,
 *    - virtuelle Destruktoren (Verankerung der vtable in genau einer
 *      Übersetzungseinheit),
 *    - Hilfsfunktionen zum Ersetzen von Kindknoten,
 *    - Namensfunktionen für Aufzählungen (KnotenArt, Rechenart, Einheit,
 *      Wertnomen ...) für AstAusgabe und Diagnosen.
 *
 *  Rolle in der Pipeline: Infrastruktur, keine eigene Verarbeitungsstufe.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Funktionen (in Prosa)
 * ----------------------------------------------------------------------------
 *  - Kindknoten ersetzen: Die Semantik ersetzt z. B. eine WerteRef durch die
 *    gemeinten Variablen (REQ-SYN-14) und eine AufrufAnweisung durch eine
 *    Zuweisung, wenn das Ziel eine Variable ist (REQ-SYN-07); die
 *    Typpruefung fügt Konvertierungsknoten ein (REQ-SYN-02). Geplant ist
 *    ein generischer Mechanismus: Der besitzende unique_ptr-Slot wird über
 *    eine Referenz übergeben und neu belegt; der alte Knoten wird als Kind
 *    in den neuen übernommen (Konvertierung) oder verworfen (Ersetzung).
 *    Der Quellbereich des alten Knotens wird übernommen.
 *  - Textnamen der Aufzählungen: liefern stabile deutsche Bezeichnungen
 *    (z. B. „Zuweisung“, „Schleife(bis)“), die in AstAusgabe und in
 *    Testerwartungen verwendet werden. Änderungen an diesen Texten brechen
 *    Golden-Tests und sind bewusst vorzunehmen.
 *  - Synthese-Hilfen: Erzeugen von Knoten mit vom Auslöser übernommenem
 *    Quellbereich (z. B. automatische Schrittweite einer Schleife,
 *    REQ-SEM-02; Zuweisung B = A op B bei „rechnet es aus und merkt sich
 *    das Ergebnis“, REQ-SEM-01).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  Wird von parser, semantik, codegen und ast/AstAusgabe genutzt. Keine
 *  Abhängigkeit zu lexer oder semantik (Typ-Annotationen sind im AST nur
 *  undurchsichtige Verweise).
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - Ersetzen eines Knotens während einer laufenden Traversierung desselben
 *    Elternknotens ist nur über den Slot erlaubt, den der Besucher gerade
 *    bearbeitet; Iteratoren über Kinderlisten dürfen dabei nicht
 *    ungültig werden (Listen nicht während der Iteration verlängern;
 *    stattdessen Einfügungen sammeln und danach anwenden).
 *  - Ein synthetisierter Knoten ohne Quellbereich ist ein interner Fehler
 *    (Assertion im Debug-Build).
 *
 * ----------------------------------------------------------------------------
 *  Geklärte Fragen
 * ----------------------------------------------------------------------------
 *  F-036: Wörter ohne Anführungszeichen sind immer Namen; dafür ist keine
 *         Ersetzung nötig (EBNF value).
 *  F-052: Das implizite Ergebnis ist der zuletzt berechnete Wert
 *         (REQ-SYN-14).
 *  F-060: Die Schrittweite wird bei „bis“ und bei einem Vergleich mit „als“
 *         immer eingefügt (REQ-SEM-02).
 *  F-062: Platzhalter erkennt schon der Parser; Zahlen im Text werden nicht
 *         ersetzt (REQ-SEM-01).
 */

#include "deutsch/ast/Ast.hpp"
