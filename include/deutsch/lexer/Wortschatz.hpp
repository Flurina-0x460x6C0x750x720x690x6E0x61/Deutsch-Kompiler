#ifndef WORTSCHATZ_HPP
#define WORTSCHATZ_HPP
/**
 * Datei:       include/deutsch/lexer/Wortschatz.hpp
 * Komponente:  lexer (Namensraum deutsch::lexer)
 *
 * Verantwortung
 * -------------
 * Zentrale, datengetriebene Sammlung aller Wörter und Phrasen der Sprache:
 * Pronomen, Artikel, Einheiten, Währungen, Wertnomen, Schlüsselnomen,
 * Ordinalzahlen, Zahlwörter, Vergleichswörter, Fragewörter und die
 * Synonymgruppen aus Synonyme.md. Die Listen sind abschließend: Ein
 * Ausdruck, der zu keiner Phrase passt, ist ungültig (REQ-LEX-08). Neue
 * Verben/Einheiten (MINOR-Versionen laut REQ-VER-01) werden zuerst in
 * Synonyme.md und dann möglichst nur hier ergänzt.
 *
 * Rolle in der Pipeline
 * ---------------------
 * Der Lexer fragt für jedes Wort die Wortklassen ab; der Parser verwendet
 * die Phrasentabellen und Synonymgruppen für den Phrasenabgleich; die
 * Semantik verwendet die Kategorien der Wertnomen, die Prüfung auf
 * reservierte Wörter und die Fragewörter.
 */

// =============================================================================
// Geplante Typen und Schnittstellen
// =============================================================================
//
// Klasse Wortschatz (unveränderlich, einmal statisch aufgebaut)
//   - Methode klassen(Wort) → Wortklassen-Bitmenge.
//   - Methode ordinalwert(Wort) → optional Zahl ab 1 (alle Flexionsformen,
//     ab 13 als Ziffern mit Endung).
//   - Methode zahlwortwert(Wort) → optional 1..12 („zwei“ → 2).
//   - Methode reservierteWortart(Wort) → optional SCHLUESSELNOMEN,
//     WERTNOMEN, PRONOMEN, ARTIKEL oder SCHLUESSELWORT. Ein reserviertes
//     Wort darf kein Variablen-, Funktions- oder Strukturname sein; die
//     Wortart steht in der Meldung (FEHLER_VERBOTENES_WORT_ALS_NAME,
//     FEHLER_VERBOTENER_ARTIKEL_ALS_NAME; REQ-LEX-01). Ein Wertnomen gilt
//     auch dann als Wertnomen, wenn es zusätzlich in einer Phrase steht.
//   - Methode wertnomenKategorie(Wort) → NUR_ZAHLEN, NUR_TEXT, JEDER_TYP.
//   - Methode grundform(Wertnomen) → Nominativ Singular („Namen“ → „Name“)
//     für die Meldungen aus REQ-SYN-10.
//   - Methode istWaehrung(Text), istEinheit(Text), einheitIstDouble(Text).
//   - Methode synonymgruppe(Phrase) → Operation, z. B. „schreit“/„grölt“ →
//     Ausgabe in Großbuchstaben (Parser-Ebene).
//   - Methode fragewortOperation(Wort) → optional Rechenart.
//
// Wortlisten (EBNF, Abschnitt 3.2, und Synonyme.md)
//   Pronomen      ihr ihren ihrem ihres sein seinen seinem seines er sie es
//                 sich (EBNF pronoun)
//   Artikel       der die das den dem des ein eine einen einem einer
//   Einheit       km m g kilo Kilo (Wert wird `double`), Jahr Jahre (kein
//                 Einfluss auf den Typ) und Währungsangaben (REQ-SYN-17)
//   Währung       alle Unicode-Symbole der Kategorie Sc (Unicode 15.0) und
//                 für Währungen ohne eigenes Symbol die Codes nach ISO 4217,
//                 z. B. „CHF“ (Synonyme.md, Abschnitt 10; `double`).
//                 Ausgeschriebene Namen („Euro“) sind gewöhnliche
//                 Bezeichner.
//   Wertnomen     (Synonyme.md, Abschnitt 8)
//     nur Zahlen  Alter Größe Gewicht Reichweite Zahl Länge Höhe Menge
//                 Anzahl Betrag
//     nur Text    Name Namen Eingabe Titel Spruch Satz Bezeichnung Wortlaut
//                 Text
//     jeder Typ   Wert Ergebnis Inhalt Angabe Information Stand
//   Ordinalzahl   erste … zwölfte in allen Flexionsformen, ab 13 „13te“,
//                 „13ten“, „13ter“, „13tes“ … bis zur Grenze des
//                 Ganzzahlbereichs (REQ-LEX-09)
//   Zahlwort      eins zwei drei vier fünf sechs sieben acht neun zehn elf
//                 zwölf (nur außerhalb von Anführungszeichen, REQ-LEX-03)
//   Größer        größer älter schwerer höher länger weiter stärker
//   Kleiner       kleiner jünger leichter niedriger kürzer geringer
//                 schwächer („länger“/„kürzer“ vergleichen bei Strings die
//                 Länge, REQ-SYN-15); dazu gleich, ungleich, größer gleich,
//                 kleiner gleich
//   Bedingung     Wenn Falls Sofern Insofern „Wenn nun“ „Falls nun“
//   Rechenwörter  plus minus mal durch
//   Fragewörter   (Synonyme.md, Abschnitt 9; REQ-SEM-01)
//     Summe       zusammen Summe
//     Produkt     mal Produkt
//     Differenz   mehr weniger Differenz und alle Vergleichswörter für
//                 Größer und Kleiner
//     Quotient    Faktor wievielmal Quotient geteilt
//
// Phrasentabellen (Mehrwortphrasen als Wortfolgen, REQ-LEX-10)
//   - Eine Gruppe je Zeile von Synonyme.md, Abschnitte 1–7 und 11, mit
//     Grundformen und Alternativen; dazu zu jedem Verb seine Pluralform
//     (3. Person Plural, Abschnitt 0: „sagen“, „geben … aus“, „sind“,
//     „haben den Wert“, „antworten:“).
//   - Gruppen: Zuweisung einer Zahl (ist ...), eines Texts (heißt ...),
//     Typ aus dem Wert (hat den Wert ..., „von“ optional), Neuzuweisung,
//     Feld ändern, Deklaration, Eingabe einer Zahl / eines Werts; Ausgabe
//     normal / groß / klein, Frage, Antwort; Summe, Differenz, Produkt,
//     Quotient, Texte aneinanderhängen, Ausrechnen vor Antwort, Erhöhen,
//     Vermindern; Funktionsdefinition, Parameter, Rückgabe, Aufrufe,
//     Einbindung; tiefe Kopie (mit Kennzeichen „leert die Quelle“ für
//     schenkt, vermacht, vererbt), Referenz, Listenzugriffe, Auswahl;
//     Durchlauf überspringen, Schleife beenden; Dateioperationen;
//     Programmende, Funktionsende und die übrigen Phrasen aus Abschnitt 11.
//   - Gleiche Verben in mehreren Gruppen („übergibt“, „nimmt“, „gibt“,
//     „trägt“, „führt“, „zieht“, „meldet“, „ergänzt“, „besteht aus“)
//     unterscheidet der Parser an den Wörtern um das Verb (REQ-LEX-08).
//   Die Tabellen werden vom Parser (parser/Phrasenabgleich) verwendet; sie
//   liegen hier, damit alle Wörter an einer Stelle gepflegt werden.
//
// Schlüsselnomen (abschließende Liste aus Synonyme.md, Abschnitt 12)
//   Anmerkung Array Arrays Auskunft Buchstabe Buchstaben Differenz Faktor
//   Feld Feldern Funktion Ganzzahl Ganzzahlen Gleitkommazahl
//   Gleitkommazahlen Jahr Jahre Kilo Kopf Liste Modul Negative Parameter
//   Position Produkt Programm Quotient Quotienten Referenz Schleife
//   Schleifendurchgang Schritt Schritte Stelle Struktur Summe Texte Variable
//   Variablen Zahlen Zeichenkette Zeichenketten Zeile
//   Andere Formen (z. B. „Listen“, „Summen“) sind gewöhnliche Namen. Die
//   Wertnomen stehen nicht in dieser Liste.

// =============================================================================
// Zusammenspiel mit anderen Komponenten
// =============================================================================
//
// - lexer/Lexer: klassen(), ordinalwert(), zahlwortwert(), istEinheit(),
//   istWaehrung().
// - parser: Phrasentabellen, synonymgruppe().
// - semantik: reservierteWortart() für Namen und Feldnamen sowie für
//   automatisch vergebene Parameternamen, die reservierte Wörter
//   überspringen (REQ-SYN-07); als Feldnamen sind Wertnomen erlaubt, als
//   Bibliotheknamen alle reservierten Wörter (REQ-LEX-01).
// - semantik/Typpruefung: Kategorien der Wertnomen (REQ-SYN-10), Einheiten
//   (REQ-SYN-17).
// - semantik/DialogAnalyse: Fragewörter für die erfragte Rechenoperation
//   (REQ-SEM-01).

// =============================================================================
// Geklärte Fragen
// =============================================================================
//
// - F-014, F-015: reservierte Wörter sind als Namen ein Fehler; Wertnomen
//   dürfen Feldnamen sein (REQ-LEX-01, REQ-SYN-10).
// - F-016: Feste Phrasen mit Pronomen haben Vorrang (REQ-LEX-02).
// - F-019: Zahlwörter „eins“ bis „zwölf“ (REQ-LEX-03).
// - F-023: Mehrwortphrasen gleicht der Parser ab (REQ-LEX-10).
// - F-027: „etc“ verweist auf Synonyme.md; die Listen sind abschließend
//   (REQ-LEX-08).
// - F-028: Flexion nur bei Ordinalzahlen und Verben, nicht bei Bezeichnern
//   (REQ-LEX-09).
// - F-030, F-034: falls, dann, sonst, gleich, ungleich, besitzt gehören zur
//   Grammatik (REQ-SYN-15, REQ-SEM-05, EBNF assignment).
// - F-045: Einheiten und Währungen (REQ-SYN-02, REQ-SYN-17).
// - F-062: Fragewörter in Synonyme.md, Abschnitt 9 (REQ-SEM-01).
// - F-066: Typ einer Eingabe nach REQ-SYN-18, nicht allein aus dem
//   Wertnomen.

#endif // WORTSCHATZ_HPP
