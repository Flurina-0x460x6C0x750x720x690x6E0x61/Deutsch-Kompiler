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
 *  - Kindknoten ersetzen: Die Semantik muss z. B. ein UnquotiertesWort durch
 *    eine VariablenRef oder ein ZeichenketteLiteral ersetzen (F-036), die
 *    DialogAnalyse ein ZeichenketteLiteral durch eine
 *    InterpolierteZeichenkette (REQ-SEM-01), die Typpruefung einen
 *    Konvertierungsknoten einfügen. Geplant ist ein generischer
 *    Mechanismus: Der besitzende unique_ptr-Slot wird über eine Referenz
 *    übergeben und neu belegt; der alte Knoten wird als Kind in den neuen
 *    übernommen (Konvertierung) oder verworfen (Ersetzung). Der
 *    Quellbereich des alten Knotens wird übernommen.
 *  - Textnamen der Aufzählungen: liefern stabile deutsche Bezeichnungen
 *    (z. B. „Zuweisung“, „Schleife(bis)“), die in AstAusgabe und in
 *    Testerwartungen verwendet werden. Änderungen an diesen Texten brechen
 *    Golden-Tests und sind bewusst vorzunehmen.
 *  - Synthese-Hilfen: Erzeugen von Knoten mit vom Auslöser übernommenem
 *    Quellbereich (z. B. Inkrement „X += 1“ der Zählschleife,
 *    REQ-SEM-02; Zuweisung B = A op B bei „rechnet es aus“, REQ-SEM-01).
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
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-036, F-052, F-062: bestimmen, welche Ersetzungen vorkommen.
 *  F-060: Synthese des Inkrements (immer oder nur ohne Modifikation im
 *         Körper).
 */

#include "deutsch/ast/Ast.hpp"
