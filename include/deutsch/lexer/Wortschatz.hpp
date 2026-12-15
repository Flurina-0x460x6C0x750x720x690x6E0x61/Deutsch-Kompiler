#ifndef WORTSCHATZ_HPP
#define WORTSCHATZ_HPP
/**
 * Datei:       include/deutsch/lexer/Wortschatz.hpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Zentrale, datengetriebene Sammlung aller Wörter und Phrasen der Sprache:
 * Pronomen, Artikel, Einheiten, Wertnomen, Ordinalzahlen, Zahlwörter,
 * Komparatoren, Kommunikationsverben, Synonyme und die vollständige Liste
 * reservierter Wörter. Neue Verben/Einheiten (MINOR-Versionen laut
 * REQ-VER-01) sollen möglichst nur hier ergänzt werden.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Der Lexer fragt für jedes Wort die Wortklassen ab; der Parser verwendet
 * die Phrasentabellen und Synonymgruppen für den Phrasenabgleich; die
 * Semantik verwendet die Tabellen „Wertnomen → Eingabetyp“ (F-066) und
 * „Ordinalzahl → Index“.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Klasse Wortschatz (unveränderlich, einmal statisch aufgebaut)
//   - Methode klassen(normiertes Wort) → Wortklassen-Bitmenge.
//   - Methode ordinalwert(Wort) → optional 1..10 (alle Flexionsformen).
//   - Methode zahlwortwert(Wort) → optional Zahl („zwei“ → 2, F-019).
//   - Methode istReserviert(Wort) → ob ein großgeschriebenes Wort NICHT als
//     Bezeichner verwendet werden darf (F-014/F-015, Entscheidung offen).
//   - Methode synonymgruppe(Wort) → kanonischer Vertreter, z. B.
//     „schreit“/„brüllt“ → „ruft“; „tuschelt“ → „flüstert“;
//     „multipliziert“ → „berechnet das Produkt“ (Parser-Ebene).
//
// Wortlisten laut EBNF (normierte Kleinschreibung für den Vergleich;
// Originalschreibweise in Klammern, wo sie groß ist):
//   Pronomen      ihr ihren ihrem ihres sein seinen seinem seines er sie es
//                 sich
//   Artikel       der die das ein eine einen einem einer
//                 (am Satzanfang auch groß: Der/Die/Das/Ein/Eine, F-014)
//   Einheit       km, Jahre, kilo, €   (F-045; „Jahre“ großgeschrieben!)
//   Wertnomen     Namen Wert Alter Größe Gewicht Reichweite Ergebnis Zahl
//                 Eingabe   (alle großgeschrieben → Kollision F-014/F-015)
//   Ordinalzahl   erste … zehnte; zusätzlich Flexionen ersten/erster/
//                 erstes/erstem (F-028), ebenso für zweite … zehnte
//                 (unregelmäßig: erste, dritte, siebte, achte)
//   Komparator    größer älter schwerer kleiner jünger leichter (+ „als“)
//                 Erweiterungskandidaten: gleich, ungleich (F-030)
//   Kommunikationsverben  sagt gibt(…aus) ruft schreit brüllt flüstert
//                 tuschelt „leise sprechen“ fragt antwortet notiert
//                 schreibt (F-021: danach ist "..." ein String)
//   Groß-/Kleinschreibungsgruppen (REQ-SYN-04):
//                 GROSS: ruft, schreit, brüllt; KLEIN: flüstert, tuschelt,
//                 leise sprechen (F-027: „tuscheln“?)
//   Zahlwörter    eins/ein … zwölf (Vorschlag F-019), mind. „zwei“
//                 (Beispiel 21, parameter_ref „diese zwei Zahlen“).
//
// Phrasentabellen (Mehrwortphrasen als Wortfolgen, F-023), z. B.
//   „berechnet das Produkt“, „berechnet die Summe“, „berechnet die
//   Differenz“, „berechnet den Quotienten“, „wird nun der Wert“,
//   „merkt sich folgende Schritte“, „Dieses Programm wird nur dann
//   ausgeführt , wenn es aufgerufen wird“, „Das Modul … wird eingebunden“,
//   „sagt eine zufällige Zahl zwischen“, „eine Liste . Auf der Liste stehen
//   die Zahlen“ (Sonderfall Terminator, F-023), „löscht die letzte Zahl
//   der Liste“, „fügt der Liste … hinzu“, „und merkt sich was drinnen
//   steht“, „solange , bis“, „solange das“, „wo Buchstaben
//   hineingeschrieben/hinengeschrieben werden können“, „rechnet es aus“.
//   Die Tabellen werden vom Parser (parser/Phrasenabgleich) verwendet; sie
//   liegen hier, damit alle Wörter an einer Stelle gepflegt werden und die
//   Liste reservierter Wörter automatisch daraus abgeleitet werden kann.
//
// Reservierte großgeschriebene Wörter (abgeleitet, F-014)
//   Wenn Falls Eine Ein Im Das Der Die Dieses Modul Programm Zahl Zahlen
//   Wert Namen Alter Größe Gewicht Reichweite Ergebnis Eingabe Liste Feld
//   Feldern Zeile Buchstaben Schritte Produkt Summe Differenz Quotienten
//   Jahre Auf (aus „Auf der Liste“).
//   Ob diese Wörter als Bezeichner verboten sind (F-014 (a)) oder nur
//   kontextabhängig erkannt werden (F-014 (b)), entscheidet der Parser; der
//   Wortschatz liefert lediglich die Information.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - lexer/Lexer: klassen(), ordinalwert(), zahlwortwert().
// - parser: Phrasentabellen, synonymgruppe().
// - semantik/Typpruefung: Wertnomen → Eingabetyp (F-066).
// - semantik/DialogAnalyse: Schlüsselwörter für erfragte Rechenarten
//   (F-062) – diese Liste sollte ebenfalls hier stehen.

// =============================================================================
// Abhängigkeiten von offenen Fragen
// =============================================================================
//
// - F-014, F-015: reservierte Wörter / Bezeichnerkonflikte.
// - F-016: Pronomen-Kollisionen („es“, „sich“, „sein“).
// - F-019: Zahlwörter.
// - F-027: geschlossene Synonymlisten („etc“ in Beispielen).
// - F-028: Flexionsformen.
// - F-030, F-034: zusätzliche Wörter (falls, dann, sonst, gleich, besitzt).
// - F-045: Einheitenliste.

#endif // WORTSCHATZ_HPP
