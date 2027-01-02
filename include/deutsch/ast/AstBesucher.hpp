#ifndef ASTBESUCHER_HPP
#define ASTBESUCHER_HPP
/**
 * ============================================================================
 *  Datei:        include/deutsch/ast/AstBesucher.hpp
 *  Komponente:   ast
 *  Namespace:    deutsch::ast
 * ============================================================================
 *
 *  Verantwortung
 *  -------------
 *  Schnittstelle zur Traversierung des AST. Alle Semantik-Pässe, die
 *  AstAusgabe und der ZwischencodeGenerator traversieren den Baum über diese
 *  Schnittstelle.
 *
 *  Rolle in der Pipeline: Infrastruktur für alle Stufen nach dem Parser.
 *
 * ----------------------------------------------------------------------------
 *  Entwurfsentscheidung: klassisches Besucher-Muster statt std::variant
 * ----------------------------------------------------------------------------
 *  Betrachtete Alternativen:
 *   (1) Klassenhierarchie + Besucher-Muster (Double Dispatch)
 *   (2) std::variant aller Knotentypen + std::visit
 *
 *  Entscheidung: (1) Besucher-Muster.
 *  Begründung:
 *   - Die Knotenmenge ist groß (~50 Arten) und wird mit MINOR-Versionen
 *     wachsen (F-030, weitere Verben). Bei std::variant müsste jede
 *     Erweiterung die Variant-Definition und alle std::visit-Aufrufe
 *     gleichzeitig ändern; Kompilierzeiten und Fehlermeldungen werden bei
 *     großen Variants unhandlich.
 *   - Die Semantik muss Knoten ersetzen (UnquotiertesWort → VariablenRef,
 *     F-036; Dialog-Interpolation, REQ-SEM-01). Mit unique_ptr auf eine
 *     Basisklasse ist das einfach.
 *   - Ein Basis-Besucher mit leeren Standardimplementierungen („besuche
 *     alle Kinder“) erlaubt Pässe, die nur wenige Knotenarten
 *     interessieren (z. B. Referenzanalyse), ohne Boilerplate.
 *  Nachteil: Neue Knotenarten erfordern eine neue Methode im Besucher;
 *  das ist erwünscht, weil der Compiler dann alle Stellen meldet, die
 *  die neue Art (noch) nicht behandeln, sofern im Codegen-Besucher keine
 *  Standardimplementierung verwendet wird.
 *
 * ----------------------------------------------------------------------------
 *  Geplante Typen und Schnittstellen
 * ----------------------------------------------------------------------------
 *  - AstBesucher: abstrakte Klasse mit je einer virtuellen Methode
 *    „besuche“ pro konkreter Knotenart aus Ast.hpp (Anweisungen und
 *    Ausdrücke). Variante für veränderliche Knoten (Semantik) und für
 *    konstante Knoten (Codegen, AstAusgabe) – entweder zwei Klassen
 *    (AstBesucher / KonstAstBesucher) oder ein Template-Parameter für die
 *    Konstanz. Empfehlung: zwei Klassen, generiert aus einer gemeinsamen
 *    Liste der Knotenarten (X-Makro-Liste in einer internen Datei, damit
 *    Knotenarten nur an einer Stelle aufgezählt werden).
 *  - RekursiverBesucher: Standardimplementierung, die in jeder Methode die
 *    Kinder in Quelltextreihenfolge besucht. Pässe erben davon und
 *    überschreiben nur Relevantes.
 *  - Ersetzungsfähiger Besucher: Variante, deren Methoden zusätzlich den
 *    besitzenden Slot des besuchten Knotens erhalten, um ihn ersetzen zu
 *    können (für Namensaufloesung, Typpruefung, DialogAnalyse).
 *
 * ----------------------------------------------------------------------------
 *  Zusammenspiel
 * ----------------------------------------------------------------------------
 *  - Ast.hpp: jede Knotenklasse implementiert die Annahme-Methode.
 *  - semantik/...: Pässe als Unterklassen von RekursiverBesucher bzw. dem
 *    ersetzungsfähigen Besucher.
 *  - codegen/ZwischencodeGenerator: konstanter Besucher, der zu jedem
 *    Ausdruck einen Wert des Zwischencodes erzeugt (Rückgabewert über Member-Variable, da
 *    Besucher-Methoden keinen Rückgabewert haben, oder über eine
 *    Template-Variante mit Rückgabetyp – Entscheidung bei Implementierung).
 *  - ast/AstAusgabe: konstanter Besucher.
 *
 * ----------------------------------------------------------------------------
 *  Randfälle
 * ----------------------------------------------------------------------------
 *  - FehlerAnweisung muss ebenfalls eine Besucher-Methode haben; Standard:
 *    nichts tun.
 *  - Reihenfolge der Kinderbesuche muss dokumentiert und stabil sein (für
 *    deterministische Diagnosen und Golden-Tests): Quelltextreihenfolge.
 *
 * ----------------------------------------------------------------------------
 *  Abhängigkeiten von offenen Fragen
 * ----------------------------------------------------------------------------
 *  F-030: zusätzliche Besucher-Methoden für LogischerAusdruck/Sonst-Zweige
 *         sind vorgesehen, aber erst mit der Grammatik-Erweiterung aktiv.
 */

#endif // ASTBESUCHER_HPP
