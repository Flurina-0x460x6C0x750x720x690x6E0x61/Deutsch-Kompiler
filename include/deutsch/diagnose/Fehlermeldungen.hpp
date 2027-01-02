#ifndef FEHLERMELDUNGEN_HPP
#define FEHLERMELDUNGEN_HPP
/**
 * Datei:       include/deutsch/diagnose/Fehlermeldungen.hpp
 * Komponente:  diagnose
 *
 * Alle Meldungstexte aus Spezifikationen.md (Fehler, Warnungen, Hinweise und
 * Laufzeitfehler) als Zeichenketten-Konstanten. Die Texte stehen wörtlich
 * wie in der Spezifikation, samt Präfix.
 *
 * Übliche Form (NFR-03):
 *   [FEHLER]: <Datei>:<Zeile>:<Spalte>: <Text>
 *   [WARNUNG]: <Datei>:<Zeile>:<Spalte>: <Text>
 *   [HINWEIS]: <Datei>:<Zeile>:<Spalte>: <Text>
 * Weicht eine Meldung davon ab, steht die Begründung als Kommentar direkt
 * über ihr; gilt die Begründung für einen ganzen Abschnitt, steht sie einmal
 * am Anfang des Abschnitts.
 *
 * Platzhalter in spitzen Klammern (<Datei>, <Zeile>, <Wert> …) werden beim
 * Ausgeben ersetzt. Ein Platzhalter mit Schrägstrichen
 * (<Funktion/Struktur/Variable>) steht für genau eine der genannten
 * Möglichkeiten.
 *
 * Namen: <Art>_<Beschreibung> in Großbuchstaben; die Art ist FEHLER,
 * WARNUNG, HINWEIS oder LAUFZEITFEHLER. Umlaute sind als AE, OE, UE und
 * ß als SS geschrieben.
 */

// =============================================================================
// Dateien und Vorprüfung (REQ-FILE-02 bis REQ-FILE-08)
// =============================================================================

// Ohne Datei, Zeile und Spalte vor dem Text: Die Endung gehört zum Dateinamen
// und hängt von keiner Zeile ab; der Dateiname steht deshalb im Text
// (REQ-FILE-02, NFR-03).
#define WARNUNG_DATEIENDUNG_NICHT_DEU "[WARNUNG]: Die Datei <Dateiname> besitzt nicht die Endung '.deu'."

// Ohne Zeile und Spalte: Die Meldung betrifft die Datei als Ganzes und hat
// keine Stelle im Quelltext; vor dem Text steht nur der Dateiname (NFR-03).
#define FEHLER_DATEI_NICHT_UTF8 "[FEHLER]: <Datei>: Die Datei ist nicht in UTF-8 codiert."

// Ohne Datei, Zeile und Spalte vor dem Text: Der Dateityp ist eine Eigenschaft
// der Datei und hängt von keiner Zeile ab; der Dateiname steht deshalb im Text
// (REQ-FILE-05, NFR-03).
#define FEHLER_FALSCHER_DATEITYP "[FEHLER]: Die Datei <Dateiname> besitzt den falschen Dateityp."

#define FEHLER_ZEICHEN_NICHT_ERLAUBT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Zeichen '<Zeichen>' ist außerhalb eines Strings nicht erlaubt."

// Ohne Zeile und Spalte: Die Meldung betrifft die Datei als Ganzes und hat
// keine Stelle im Quelltext; vor dem Text steht nur der Dateiname (NFR-03).
#define FEHLER_DATEI_FEHLT "[FEHLER]: <Datei>: Die Datei fehlt."

// Ohne Zeile und Spalte: Die Meldung betrifft die fehlende Datei als Ganzes;
// die Datei, die sie einbindet, steht im Text (REQ-FILE-07, NFR-03).
#define FEHLER_EINGEBUNDENE_DATEI_FEHLT "[FEHLER]: <Datei>: Die Datei sollte in \"<Dateiname der Datei, in der ihre Funktionen bzw. Strukturen verwendet werden>\" verwendet werden, aber die Datei fehlt."

// Ohne Zeile und Spalte: Die Meldung betrifft die Datei als Ganzes und hat
// keine Stelle im Quelltext; vor dem Text steht nur der Dateiname (NFR-03).
#define FEHLER_DATEI_KEINE_LESERECHTE "[FEHLER]: <Datei>: Die Datei kann durch fehlende Leserechte nicht gelesen werden."

// Feste Stelle 1:1 statt Zeile und Spalte: Eine leere Datei hat keine andere
// Stelle (REQ-FILE-08, NFR-03).
#define HINWEIS_BIBLIOTHEK_LEER "[HINWEIS]: <Datei>:1:1: Die Bibliothek '<Bibliothekname>' ist leer."

// =============================================================================
// Bibliotheken (REQ-MOD-02 bis REQ-MOD-10)
// =============================================================================

#define FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' wurde für die Kompilierung nicht übergeben, und kann dadurch nicht gefunden werden."

// Ohne Zeile und Spalte: Die Bibliothek wird nirgends eingebunden, es gibt
// also keine Stelle im Quelltext, auf die der Hinweis zeigen könnte
// (REQ-MOD-03, NFR-03).
#define HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN "[HINWEIS]: <Datei>: Die Bibliothek '<Bibliothekname>' wurde übergeben, aber nirgends eingebunden und wird nicht verwendet."

#define FEHLER_DATEINAME_GLEICH_FUNKTION "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Dateiname <Dateiname> ist gleich wie die Funktion <Funktionsname> der Bibliothek <Bibliothekname>."

#define FEHLER_DATEINAME_GLEICH_STRUKTUR "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Dateiname <Dateiname> ist gleich wie die Struktur <Strukturname> der Bibliothek <Bibliothekname>."

#define FEHLER_NAMENSKONFLIKT_DATEINAME_VARIABLE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Namenskonflikt zwischen Dateiname '<Dateiname>' und qualifiziertem Namen '<Bibliothekname>.<Variablenname>'."

// Ohne Datei, Zeile und Spalte vor dem Text: Der Fehler betrifft keine
// einzelne Datei; die Namen der beiden Dateien stehen im Text. Gilt nur,
// wenn die doppelt übergebene Bibliothek nirgends eingebunden wird
// (REQ-MOD-07, NFR-03).
#define FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME "[FEHLER]: Es wurden dem Kompiler mit <Datei 1> und <Datei 2> zwei Bibliotheken mit dem gleichen Namen übergeben."

// Gilt statt des vorigen Texts, wenn mehr als zwei Dateien mit demselben
// Bibliotheknamen übergeben wurden: Alle Dateien werden genannt, die Punkte
// stehen für die weiteren Dateinamen; <Anzahl> ist die Zahl der Dateien als
// Zahlwort bis zwölf, darüber in Ziffern (REQ-MOD-07).
#define FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME "[FEHLER]: Es wurden dem Kompiler mit <Datei 1>, <Datei 2>, <Datei 3> ... und <Datei n> <Anzahl> Bibliotheken mit dem gleichen Namen übergeben."

// Ohne Zeile und Spalte: Der Fehler entsteht beim Aufruf des Kompilers und
// nicht im Programmcode; als <Datei> steht der absolute Pfad des mehrfach
// übergebenen Hauptprogramms. Ohne Namen in Anführungszeichen, weil das
// Hauptprogramm nicht als Bibliothek gemeldet wird. <Anzahl> ist die Zahl
// der Übergaben als Zahlwort bis zwölf, darüber in Ziffern (REQ-MOD-07,
// NFR-03).
#define FEHLER_HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN "[FEHLER]: <Datei>: Das Hauptprogramm konnte nicht aufgelöst werden, da es dem Kompiler <Anzahl> mal übergeben wurde."

// Gilt, wenn die doppelt übergebene Bibliothek irgendwo eingebunden wird;
// die Stelle ist die der Einbindung. <Anzahl> ist die Zahl der übergebenen
// Dateien mit diesem Bibliotheknamen als Zahlwort bis zwölf, darüber in
// Ziffern, z. B. „zwei“ (REQ-MOD-07).
#define FEHLER_BIBLIOTHEK_MEHRERE_PFADE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' konnte nicht aufgelöst werden, da die Bibliothek mit <Anzahl> unterschiedlichen Pfaden dem Kompiler übergeben wurde."

#define FEHLER_AUFRUF_UEBER_ZYKLUS "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die <Funktion/Struktur/Variable> '<Name der Funktion/Struktur/Variable>' kann nicht über einen Zyklus aufgerufen werden."

// =============================================================================
// Namen und Lexik (REQ-LEX-01 bis REQ-LEX-09)
// =============================================================================

#define FEHLER_VERBOTENES_WORT_ALS_NAME "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, das verbotene <Schlüsselnomen/Wertnomen/Pronomen/Schlüsselwort> '<Name>' als <Variable/Funktion/Struktur> zu verwenden."
#define FEHLER_VERBOTENER_ARTIKEL_ALS_NAME "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den verbotenen Artikel '<Name>' als <Variable/Funktion/Struktur> zu verwenden."
#define FEHLER_VERBOTENES_WORT_ALS_FELD "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, das verbotene <Schlüsselnomen/Pronomen/Schlüsselwort> '<Name>' als Feld von der Struktur '<Strukturname>' zu verwenden."
#define FEHLER_VERBOTENER_ARTIKEL_ALS_FELD "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den verbotenen Artikel '<Name>' als Feld von der Struktur '<Strukturname>' zu verwenden."
#define FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Variablenname muss groß geschrieben werden."
#define FEHLER_UNBEKANNTER_BEZEICHNER "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Unbekannter Bezeichner '<Name>'; weder Feld noch Variable mit diesem Namen gefunden."

#define FEHLER_ZEILENUMBRUCH_IM_SATZ "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ein Satz wird mit einem Zeilenumbruch unterbrochen. Ein Satz muss in einer Zeile stehen."

#define FEHLER_ZU_VIELE_LEERZEICHEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Hier stehen zu viele Leerzeichen. Erlaubt ist nur ein einzelnes Leerzeichen."
#define FEHLER_TABULATOR "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Hier steht ein Tabulator. Erlaubt ist nur ein einzelnes Leerzeichen."
#define FEHLER_UNBEKANNTE_ESCAPE_SEQUENZ "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Unbekannte Escape-Sequenz '\\<Zeichen>' in Zeichenkette."
#define WARNUNG_ZAHL_MIT_MEHREREN_KOMMAS "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: '<Zahl mit mehreren Kommas>' wird als '<Zahl mit nur einem Komma>' gespeichert."
#define FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Fehlender abschließender Punkt '.' am Block- oder Dateiende."
#define FEHLER_GENITIV_NAME_MIT_S_ANGELEGT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, die Variable '<Name>s' anzulegen, obwohl es schon die Variable '<Name>' gibt. '<Name>s' ist der Genitiv von '<Name>'."
#define FEHLER_GENITIV_NAME_OHNE_S_ANGELEGT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, die Variable '<Name>' anzulegen, obwohl es schon die Variable '<Name>s' gibt. '<Name>s' ist der Genitiv von '<Name>'."
#define FEHLER_PLURAL_SUBJEKT_KEINE_ZWEI_VARIABLEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es konnten keine zwei unterschiedlichen Variablen für das Plural-Subjekt '<die zwei/beide>' gefunden werden."

// =============================================================================
// Typen, Zuweisungen und Wertebereich (REQ-SYN-01 bis REQ-SYN-03)
// =============================================================================

#define FEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ergebnis der Ganzzahlrechnung liegt außerhalb des Wertebereichs."
#define FEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ergebnis der Kommazahlrechnung liegt außerhalb des Wertebereichs und würde ±Unendlich werden."
#define FEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Ganzzahlen geht von '-2^{128}' bis '2^{128} - 1'."
#define FEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Gleitkommazahlen geht von '-1,61 × 10^{78913}' bis '+1,61 × 10^{78913}'."
#define WARNUNG_ZAHL_BEI_HEISST_IN_TEXT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei „heißt“ in einen Text umgewandelt."
// Ein Wertnomen passt nicht zum Typ der Variable (REQ-SYN-10). <Wert> ist der
// Wert vor der Umwandlung, <Wertnomen> das Wertnomen in seiner Grundform
// (z. B. „Name“, auch wenn in der Anweisung „Namen“ steht). Beim Suchen in
// Listen, Arrays und Strukturen gelten stattdessen die Warnungen aus
// REQ-SYN-13.
#define WARNUNG_ZAHL_FUER_WERTNOMEN_IN_TEXT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird für das Wertnomen '<Wertnomen>' in einen Text umgewandelt."
#define WARNUNG_TEXT_FUER_WERTNOMEN_IN_ZAHL "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Der Text '<Wert>' wird für das Wertnomen '<Wertnomen>' in eine Zahl umgewandelt."
#define FEHLER_ZUWEISUNG_OHNE_WERT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, '<Variablenname>' einen Wert zuzuweisen, jedoch fehlt der Wert."
#define FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine bestehende Variable mit dem Typ <Typ der Variable> in einen anderen Typ umzuwandeln <Typ, in den die Variable konvertiert werden sollte>."
#define WARNUNG_VARIABLE_HAT_NOCH_KEINEN_WERT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable <Name> hat hier noch keinen Wert."

// Die Spezifikation zitiert diesen Text ohne Stelle, legt aber fest, dass
// Datei, Zeile und Spalte nach NFR-03 davor stehen; hier steht er deshalb in
// der üblichen Form.
#define WARNUNG_STRING_IN_ZAHL_BYTE_SUMME "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe)."

// Die Spezifikation zitiert diesen Text ohne Stelle, legt aber fest, dass
// Datei, Zeile und Spalte nach NFR-03 davor stehen; hier steht er deshalb in
// der üblichen Form.
#define WARNUNG_STRING_IN_ZAHL "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: String wird implizit in eine Zahl konvertiert."

// Gegenstücke der beiden vorigen Warnungen zur Laufzeit, ohne Datei, Zeile und
// Spalte: Steht der Inhalt des Strings beim Kompilieren nicht fest, gibt
// nicht der Kompiler, sondern das erzeugte Programm die passende Warnung aus
// (REQ-SYN-02, REQ-SEM-06, NFR-03).
#define WARNUNG_LAUFZEIT_STRING_IN_ZAHL_BYTE_SUMME "[WARNUNG]: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe)."
#define WARNUNG_LAUFZEIT_STRING_IN_ZAHL "[WARNUNG]: String wird implizit in eine Zahl konvertiert."

// Gilt auch für Elemente von Listen und Arrays aus Ganzzahlen und für
// Ganzzahlfelder von Strukturen; für <Variablenname> steht dann eine
// Beschreibung des Elements, z. B. „Position 2 der Liste Flurina“,
// „Position 2 des Arrays Regal“ oder „Feld Alter von Paul“; steht die
// Position beim Kompilieren nicht fest, nur „Liste Flurina“ bzw. „Array Regal“
// (REQ-SYN-02).
#define WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, '<Gleitkommazahl>' in die Ganzzahlvariable '<Variablenname>' zu speichern. Es wird der Wert '<Ganzzahlwert nach der Rundung>' in die Variable gespeichert."

// Ohne Datei, Zeile und Spalte und ohne Variablennamen: Diese Warnung stammt
// nicht vom Kompiler, sondern vom erzeugten Programm zur Laufzeit (REQ-SYN-02,
// REQ-SEM-06, NFR-03).
#define WARNUNG_LAUFZEIT_GLEITKOMMAZAHL_ALS_GANZZAHL "[WARNUNG]: Es wird versucht, '<Gleitkommazahl>' als Ganzzahl zu speichern. Es wird der Wert '<Ganzzahlwert nach der Rundung>' gespeichert."

// =============================================================================
// Funktionen und Parameter (REQ-SYN-07, REQ-SYN-08)
// =============================================================================

#define WARNUNG_UEBERGABEWERT_UMGEWANDELT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Übergabewert '<Wert>' für Parameter '<Parametername>' wird implizit von <Typ des Übergabewerts> nach <Typ des Parameters> umgewandelt."
#define FEHLER_ZU_VIELE_PARAMETER "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Funktion '<Funktionsname>' wurden zu viele Parameter übergeben. Erwartet werden <Anzahl erwartet>, übergeben wurden <Anzahl übergeben>."
#define FEHLER_ZU_WENIGE_PARAMETER "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Funktion '<Funktionsname>' wurden zu wenige Parameter übergeben. Erwartet werden <Anzahl erwartet>, übergeben wurden <Anzahl übergeben>."
#define FEHLER_FUNKTION_NICHT_VON_PARAMETER_UNTERSCHEIDBAR "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Funktionsname>' in der Bibliothek '<Bibliothekname>' in der Zeile <Zeile der Funktion> kann nicht vom Parameter '<Parametername>' von der Funktion '<Funktionsname>' unterschieden werden."
#define FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine Top-Level-Variable noch einmal zu definieren."
#define WARNUNG_PARAMETER_VOR_VERWENDUNG_GESCHRIEBEN "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Parametername>', die der Funktion '<Funktionsname>' übergeben wird, wird geschrieben, bevor der übergebene Wert verwendet wird."

// =============================================================================
// Strukturen, Arrays und Listen (REQ-SYN-11 bis REQ-SYN-13)
// =============================================================================
// Die Spezifikation fasst die Texte „Der Wert … ist nicht … enthalten.“ und
// „Listenindex/Arrayindex …“ je einmal mit Schrägstrichen zusammen; hier steht
// jede Variante als eigene Meldung.

#define FEHLER_WERT_NICHT_IN_LISTE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' ist nicht in der Liste '<Listenname>' enthalten."
#define FEHLER_WERT_NICHT_IM_ARRAY "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' ist nicht im Array '<Arrayname>' enthalten."
#define FEHLER_WERT_NICHT_IN_STRUKTUR "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' ist nicht in der Struktur '<Strukturname>' enthalten."
#define WARNUNG_ZAHL_BEI_SUCHE_IN_TEXT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei der Suche in einen Text umgewandelt."
#define FEHLER_EINZELWERT_FUER_STRUKTUR "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Einzelwert kann nicht für Struktur '<Struktur>' verwendet werden; Felder werden erwartet."
#define FEHLER_LISTENINDEX_AUSSERHALB "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Listenindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge der Liste>."
#define FEHLER_ARRAYINDEX_AUSSERHALB "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Arrayindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge des Arrays>."
#define WARNUNG_KEINE_LISTE_ALS_LISTE_UEBERGEBEN "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Eine Variable, die keine Liste ist, sollte einer anderen Variable als Liste übergeben werden."
#define FEHLER_KEINE_LISTE_ALS_LISTE_UEBERGEBEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Eine Variable, die keine Liste ist, sollte eine Liste übergeben werden."
#define FEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der Liste '<Listenname>' den in der Liste nicht existenten Wert '<Wert>' herauszunehmen."
#define FEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der leeren Liste '<Listenname>' den Wert '<Wert>' herauszunehmen."
#define FEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der leeren Liste '<Listenname>' einen Wert herauszunehmen."

// =============================================================================
// Rechnen (REQ-SYN-14, REQ-SYN-16)
// =============================================================================

#define FEHLER_TEXT_WENIGER_ALS_NULL_MAL "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, einen Text weniger als null mal auszugeben."
#define WARNUNG_MIT_TEXTEN_MULTIPLIZIERT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird mit Texten multipliziert."
#define WARNUNG_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den Text '<Text>' in der Variable '<Variablenname>' '<Gleitkommazahl>' mal zu wiederholen. Der Text wird '<Wert nach der Rundung>' mal wiederholt."

// Gilt statt des vorigen Texts, wenn der wiederholte Text als Literal in der
// Anweisung steht; es gibt dann keine Variable, in der er steht (REQ-SYN-14).
#define WARNUNG_TEXTLITERAL_GLEITKOMMAZAHL_MAL_WIEDERHOLT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den Text '<Text>' '<Gleitkommazahl>' mal zu wiederholen. Der Text wird '<Wert nach der Rundung>' mal wiederholt."

// Ohne Datei, Zeile und Spalte und ohne Variablennamen: Diese Warnung stammt
// nicht vom Kompiler, sondern vom erzeugten Programm zur Laufzeit (REQ-SYN-14,
// REQ-SEM-06, NFR-03).
#define WARNUNG_LAUFZEIT_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT "[WARNUNG]: Es wird versucht, den Text '<Text>' '<Gleitkommazahl>' mal zu wiederholen. Der Text wird '<Wert nach der Rundung>' mal wiederholt."

#define FEHLER_DIVISION_DURCH_NULL "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Du hast versucht, durch 0 zu teilen."
#define FEHLER_RUECKGABE_OHNE_ERGEBNIS "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, ein Ergebnis zurückzugeben, obwohl in der Funktion kein Ergebnis berechnet wurde."
#define FEHLER_ERGEBNIS_OHNE_RECHNUNG "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, auf das Ergebnis einer Rechnung zuzugreifen, wo noch keine Rechnung ausgeführt wurde."
#define WARNUNG_ZAHL_BEI_DIESE_TEXTE_IN_TEXT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei „diese … Texte“ in einen Text umgewandelt."
// Nur ein Fehler des Kompilers: Der Typ jedes Werts steht beim Kompilieren
// fest, einen Laufzeitfehler dafür gibt es nicht (REQ-SYN-14).
#define FEHLER_MULTIPLIZIERT_DIESE_TEXTE_ZAHL "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Bei „multipliziert diese … Texte“ muss jeder Wert ein Text sein. Der Wert '<Wert>' ist jedoch eine Zahl."

#define FEHLER_GANZE_LISTE_ERHOEHT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte eine ganze Liste erhöht werden. Es kann jedoch nicht die ganze Liste erhöht werden. Gib bitte die Position an, die erhöht werden sollte."
#define FEHLER_GANZE_LISTE_VERMINDERT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte eine ganze Liste vermindert werden. Es kann jedoch nicht die ganze Liste vermindert werden. Gib bitte die Position an, die vermindert werden sollte."
#define FEHLER_GANZES_ARRAY_ERHOEHT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte ein ganzes Array erhöht werden. Es kann jedoch nicht das ganze Array erhöht werden. Gib bitte das Feld an, das erhöht werden sollte."
#define FEHLER_GANZES_ARRAY_VERMINDERT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte ein ganzes Array vermindert werden. Es kann jedoch nicht das ganze Array vermindert werden. Gib bitte das Feld an, das vermindert werden sollte."
#define FEHLER_GANZE_STRUKTUR_ERHOEHT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Strukturvariable '<Name der Variable, die die Struktur ist>' vertritt die Struktur <Strukturname> und sollte als ganzes erhöht werden, was nicht erlaubt ist, da nicht aufgeschlüsselt werden kann, was von der Struktur erhöht werden sollte."
#define FEHLER_GANZE_STRUKTUR_VERMINDERT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Strukturvariable '<Name der Variable, die die Struktur ist>' vertritt die Struktur <Strukturname> und sollte als ganzes vermindert werden, was nicht erlaubt ist, da nicht aufgeschlüsselt werden kann, was von der Struktur vermindert werden sollte."
#define FEHLER_IMMER_AUSSERHALB_SCHLEIFE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Anweisung 'immer' darf nur innerhalb einer Schleife verwendet werden."

// =============================================================================
// Ausgabe und Zufall (REQ-SEM-01, REQ-SEM-03)
// =============================================================================

// Die Spezifikation zitiert diesen Text ohne Stelle, legt aber fest, dass
// Datei, Zeile und Spalte nach NFR-03 davor stehen; hier steht er deshalb in
// der üblichen Form.
#define FEHLER_NICHT_EXISTIERENDE_VARIABLE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird eine nicht existierende Variable aufgerufen."

#define FEHLER_ZUFALL_KEINE_GANZZAHL_IM_BEREICH "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine zufällige Ganzzahl zwischen '<Untergrenze>' und '<Obergrenze>' zu wählen, jedoch liegt keine Ganzzahl in diesem Bereich. Die Obergrenze muss um mindestens 2 größer sein als die Untergrenze."
#define FEHLER_ZUFALL_BEREICH_ZU_SCHMAL "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine zufällige Gleitkommazahl zwischen '<Untergrenze>' und '<Obergrenze>' zu wählen, jedoch ist der Bereich zu schmal. Die Obergrenze muss um mindestens 0,2 größer sein als die Untergrenze."
#define FEHLER_LEERE_LISTE_WERT_AUSWAEHLEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der leeren Liste '<Listenname>' einen Wert auszuwählen."

// =============================================================================
// Programmende und Funktionsende (REQ-SEM-07)
// =============================================================================

// Ohne Zeile und Spalte: Die Anweisung „Das Programm endet hier.“ (oder eines
// ihrer Synonyme) fehlt auf oberster Ebene des Hauptprogramms, es
// gibt also keine Stelle im Quelltext; vor dem Text steht nur der Dateiname
// des Hauptprogramms. Gilt auch für ein leeres Hauptprogramm (REQ-FILE-08,
// NFR-03).
#define FEHLER_KEIN_FESTER_ENDPUNKT "[FEHLER]: <Dateiname des Hauptprogramms>: Das Programm besitzt keinen festen Endpunkt."

// Die beiden Anweisungen sind nicht austauschbar. Die Texte gelten auch für
// die Synonyme und nennen immer die Grundform der Anweisung. Nur Fehler des
// Kompilers, einen Laufzeitfehler dafür gibt es nicht (REQ-SEM-07).
#define FEHLER_PROGRAMMENDE_IN_FUNKTION "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Anweisung 'Das Programm endet hier.' darf nur außerhalb einer Funktion verwendet werden. Innerhalb einer Funktion lautet die Anweisung 'Die Funktion endet hier.'."
#define FEHLER_FUNKTIONSENDE_AUSSERHALB_FUNKTION "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Anweisung 'Die Funktion endet hier.' darf nur innerhalb einer Funktion verwendet werden. Außerhalb einer Funktion lautet die Anweisung 'Das Programm endet hier.'."

// =============================================================================
// Master-Tabellen der Zufallszahlen (REQ-SEM-03)
// =============================================================================
// Alle Meldungen dieses Abschnitts stehen ohne Datei, Zeile und Spalte: Die
// Master-Tabellen liegen außerhalb des Programmcodes, und die Form
// <Datei>:<Zeile>:<Spalte> gilt nur für Stellen im Programmcode (REQ-SEM-03,
// NFR-03). Der Dateiname der Tabelle und die Zeile in der Tabelle stehen
// deshalb im Text.

#define FEHLER_MASTERTABELLE_FEHLT "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' fehlt. Es konnte kein Array für die Zufallszahlen erzeugt werden."
#define FEHLER_MASTERTABELLE_KEINE_LESERECHTE "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' kann durch fehlende Leserechte nicht gelesen werden. Es konnte kein Array für die Zufallszahlen erzeugt werden."
#define FEHLER_MASTERTABELLE_LEER "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' für die Zufallszahlen ist leer."
#define FEHLER_MASTERTABELLEN_BEIDE_LEER "[FEHLER]: Die Dateien für die Zufallszahlen sind leer."
#define FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält <Anzahl> Einträge, erwartet werden 250001 Einträge. Es konnte kein Array für die Zufallszahlen erzeugt werden."
#define FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' zu <wenige/viele> Spalten. Erwartet werden 3, vorhanden sind <Anzahl>."
#define FEHLER_MASTERTABELLE_BUCHSTABE "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' einen Buchstaben anstatt einer Zahl."
#define FEHLER_MASTERTABELLE_SONDERZEICHEN "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' ein Sonderzeichen anstatt einer Zahl."
#define FEHLER_MASTERTABELLE_KOMMAZAHL "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' eine Kommazahl als <Index/Sprung-Index/Wert>, erwartet wird jedoch eine Ganzzahl."
#define FEHLER_MASTERTABELLE_INDEX_AUSSERHALB "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' einen Index außerhalb des zulässigen Bereichs von 0-250000."
#define FEHLER_MASTERTABELLE_GLEITKOMMA_WERT_AUSSERHALB "[FEHLER]: Die Mastertabelle 'Mastertabelle_Gleitkommazahl.txt' enthält in der Zeile '<Zeile>' einen Wert außerhalb des zulässigen Bereichs. Der Wert muss größer als 0 und kleiner als 1 sein."
#define FEHLER_MASTERTABELLE_GANZZAHL_WERT_AUSSERHALB "[FEHLER]: Die Mastertabelle 'Mastertabelle_Ganzzahl.txt' enthält in der Zeile '<Zeile>' einen Wert außerhalb des zulässigen Bereichs. Der Bereich geht von '0' bis '2^{255} - 1'."
#define FEHLER_MASTERTABELLE_DOPPELTER_INDEX "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' den Index '<Index>', der schon in der Zeile '<Zeile des ersten Vorkommens>' steht."
#define FEHLER_MASTERTABELLE_MEHRERE_ZYKLEN "[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält mehr als nur einen Zyklus, erwartet wird jedoch nur ein Zyklus durch alle Einträge."

// =============================================================================
// Laufzeitfehler des erzeugten Programms (REQ-SEM-06)
// =============================================================================
// Alle Meldungen dieses Abschnitts stehen ohne Datei, Zeile und Spalte und
// nennen keine Namen von Variablen oder Listen: Sie stammen nicht vom
// Kompiler, sondern vom erzeugten Programm, in dem diese Namen nicht mehr
// vorhanden sind (REQ-SEM-06, NFR-03). Dateinamen stehen im Text,
// weil die Person, die das Programm bedient, wissen soll, bei welcher Datei
// eine Operation fehlschlägt.

#define LAUFZEITFEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH "[LAUFZEITFEHLER]: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Ganzzahlen geht von '-2^{128}' bis '2^{128} - 1'."
#define LAUFZEITFEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH "[LAUFZEITFEHLER]: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Gleitkommazahlen geht von '-1,61 × 10^{78913}' bis '+1,61 × 10^{78913}'."
#define LAUFZEITFEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH "[LAUFZEITFEHLER]: Ergebnis der Ganzzahlrechnung liegt außerhalb des Wertebereichs."
#define LAUFZEITFEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH "[LAUFZEITFEHLER]: Ergebnis der Kommazahlrechnung liegt außerhalb des Wertebereichs und würde ±Unendlich werden."
#define LAUFZEITFEHLER_DATEI_NICHT_ANGELEGT "[LAUFZEITFEHLER]: Die Datei <Dateiname> konnte nicht angelegt werden."
#define LAUFZEITFEHLER_DATEI_NICHT_VORHANDEN "[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht vorhanden."
#define LAUFZEITFEHLER_DATEI_KEINE_SCHREIBRECHTE "[LAUFZEITFEHLER]: In die Datei <Dateiname> kann durch fehlende Schreibrechte nicht geschrieben werden."
#define LAUFZEITFEHLER_DATEI_KEINE_LESERECHTE "[LAUFZEITFEHLER]: Die Datei <Dateiname> kann durch fehlende Leserechte nicht gelesen werden."
#define LAUFZEITFEHLER_DATEI_NICHT_UTF8 "[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht in UTF-8 codiert."
#define LAUFZEITFEHLER_WERT_NICHT_IN_LISTE "[LAUFZEITFEHLER]: Der Wert '<Wert>' ist nicht in der Liste enthalten."
#define LAUFZEITFEHLER_WERT_NICHT_IM_ARRAY "[LAUFZEITFEHLER]: Der Wert '<Wert>' ist nicht im Array enthalten."
#define LAUFZEITFEHLER_WERT_NICHT_IN_STRUKTUR "[LAUFZEITFEHLER]: Der Wert '<Wert>' ist nicht in der Struktur enthalten."
#define LAUFZEITFEHLER_LISTENINDEX_AUSSERHALB "[LAUFZEITFEHLER]: Listenindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge der Liste>."
#define LAUFZEITFEHLER_ARRAYINDEX_AUSSERHALB "[LAUFZEITFEHLER]: Arrayindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge des Arrays>."
#define LAUFZEITFEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN "[LAUFZEITFEHLER]: Es wird versucht, aus einer Liste den in der Liste nicht existenten Wert '<Wert>' herauszunehmen."
#define LAUFZEITFEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN "[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste den Wert '<Wert>' herauszunehmen."
#define LAUFZEITFEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN "[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste einen Wert herauszunehmen."
#define LAUFZEITFEHLER_TEXT_WENIGER_ALS_NULL_MAL "[LAUFZEITFEHLER]: Es wird versucht, einen Text weniger als null mal auszugeben."
#define LAUFZEITFEHLER_DIVISION_DURCH_NULL "[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen."
#define LAUFZEITFEHLER_RUECKGABE_OHNE_ERGEBNIS "[LAUFZEITFEHLER]: Es wird versucht, ein Ergebnis zurückzugeben, obwohl in der Funktion kein Ergebnis berechnet wurde."
#define LAUFZEITFEHLER_LEERE_LISTE_WERT_AUSWAEHLEN "[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste einen Wert auszuwählen."

// =============================================================================
// Hinweise des erzeugten Programms bei Eingaben (REQ-SYN-18)
// =============================================================================
// Alle Meldungen dieses Abschnitts stehen ohne Datei, Zeile und Spalte: Sie
// stammen nicht vom Kompiler, sondern vom erzeugten Programm, und beziehen
// sich auf die Eingabe zur Laufzeit, nicht auf eine Stelle im Quelltext
// (REQ-SYN-18, NFR-03).

#define HINWEIS_EINGABE_LEER "[HINWEIS]: Die Eingabe ist leer."
#define HINWEIS_EINGABEDATEI_LEER "[HINWEIS]: Die Datei <Dateiname> ist leer."

// Der Platzhalter <Dateiname> steht hier wörtlich in der Ausgabe, weil der
// Name der Datei gerade nicht bekannt ist (REQ-SYN-18).
#define HINWEIS_EINGABEDATEI_NAME_NICHT_ERMITTELBAR "[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden."

// Gilt auch für eine Eingabe nur aus Leerzeichen und Tabulatoren; <Wert> ist
// dann 0 bzw. 0,0. Gilt auch bei einer Zahlenabfrage in eine Textvariable;
// <Wert> ist dann die UTF-8-Byte-Summe der Eingabe bzw. 0, und die Variable
// behält die Eingabe als Text (REQ-SYN-18).
#define HINWEIS_EINGABE_KEINE_ZAHL "[HINWEIS]: Die Eingabe \"<Eingabe>\" ist keine Zahl und wird in die Zahl <Wert> umgewandelt."

// =============================================================================
// Ergänzte Meldungen
// =============================================================================
// Die Spezifikation verlangt diese Meldungen, legt ihren Wortlaut aber nicht
// fest. Die Texte sind Annahmen (Annahmen.md, Abschnitt "Ergänzte Meldungen").

// --- Kommandozeile und Ausgabedatei ---
#define FEHLER_AUSGABE_UEBERSCHREIBT_QUELLDATEI "[FEHLER]: <Datei>: Das Programm kann nicht unter dem Namen einer übergebenen Quelldatei gespeichert werden."
#define FEHLER_AUSGABE_NICHT_GESCHRIEBEN "[FEHLER]: <Datei>: Das Programm konnte nicht gespeichert werden."
#define FEHLER_INTERN "[FEHLER]: Interner Fehler des Kompilers: <Grund>"

// --- Syntax ---
#define FEHLER_SYNTAX "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Satz ist keine gültige Anweisung. <Grund>"
#define FEHLER_ANFUEHRUNGSZEICHEN_NICHT_GESCHLOSSEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Anführungszeichen '<Zeichen>' wird nicht geschlossen."
#define FEHLER_KLAMMER_NICHT_GESCHLOSSEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Klammer '<Zeichen>' wird nicht geschlossen."
#define WARNUNG_SATZANFANG_KLEIN "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Der Satz beginnt mit dem kleingeschriebenen Wort '<Wort>'. Ein Satz beginnt mit einem Großbuchstaben."

// --- Bibliotheken ---
#define HINWEIS_BIBLIOTHEK_MEHRFACH_EINGEBUNDEN "[HINWEIS]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' wird in dieser Datei mehrfach eingebunden. Nur die erste Einbindung ist gültig."
#define FEHLER_BIBLIOTHEK_NICHT_EINGEBUNDEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' wird in dieser Datei nicht eingebunden."

// --- Typen und Semantik ---
#define WARNUNG_LISTE_GEMISCHT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Liste '<Listenname>' enthält Werte mit verschiedenen Typen. Alle Werte werden in den Typ <Typ> umgewandelt."
#define WARNUNG_LISTENWERT_UMGEWANDELT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' wird für die Liste '<Listenname>' in den Typ <Typ> umgewandelt."
#define WARNUNG_FELD_NICHT_INITIALISIERT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Das Feld '<Name>' von '<Variablenname>' erhält keinen Wert und behält den Standardwert."
#define WARNUNG_SCHLEIFENVARIABLE_NIE_VERAENDERT "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Name>' der Schleifenbedingung wird in der Schleife nie verändert."
#define WARNUNG_ENDLOSSCHLEIFE "[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Schleife endet nie."
#define FEHLER_UNBEKANNTE_FUNKTION "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' existiert nicht."
#define FEHLER_UNBEKANNTE_STRUKTUR "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Struktur '<Name>' existiert nicht."
#define FEHLER_FUNKTION_VOR_DEFINITION "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' wird aufgerufen, bevor sie definiert wird."
#define FEHLER_FUNKTION_DOPPELT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' mit <Anzahl> Parametern ist schon definiert."
#define FEHLER_STRUKTUR_DOPPELT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Struktur '<Name>' ist schon definiert."
#define FEHLER_NAME_MEHRFACH_VERWENDET "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Name '<Name>' wird schon als <Variable/Funktion/Struktur> verwendet."
#define FEHLER_PARAMETER_DOPPELT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Parameter '<Name>' ist schon definiert."
#define FEHLER_REKURSION_OHNE_ENDE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' ruft sich selbst auf, ohne dass davor eine Bedingung den Aufruf beendet."
#define FEHLER_FUNKTION_OHNE_ERGEBNIS "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' gibt keinen Wert zurück, der gespeichert werden kann."
#define FEHLER_FALSCHE_FUNKTION_GIBT_ZURUECK "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Aufgerufen wird die Funktion '<Name>', zurückgeben soll das Ergebnis jedoch '<Zurückgebende>'."
#define FEHLER_PARAMETER_UNBEKANNT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Funktionsname>' besitzt keinen Parameter '<Name>'."
#define FEHLER_PARAMETER_MEHRFACH_UEBERGEBEN "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Dem Parameter '<Name>' der Funktion '<Funktionsname>' wird mehr als ein Wert übergeben."
#define FEHLER_REFERENZ_BRAUCHT_VARIABLE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Parameter '<Name>' ist eine Referenz. Übergeben werden muss eine Variable mit dem Typ <Typ>."
#define FEHLER_ANZAHL_WERTE_FALSCH "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Gerechnet werden soll mit <Anzahl erwartet> Werten, vorhanden sind <Anzahl vorhanden>."
#define FEHLER_FELD_UNBEKANNT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Struktur '<Strukturname>' besitzt kein Feld '<Name>'."
#define FEHLER_FELD_DOPPELT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Feld '<Name>' der Struktur '<Strukturname>' wird mehrfach angegeben."
#define FEHLER_TYP_NICHT_ERLAUBT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ein Wert mit dem Typ <Typ> kann hier nicht verwendet werden. Erwartet wird <Erwartet>."
#define FEHLER_KEINE_LISTE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Name>' ist keine Liste."
#define FEHLER_KEIN_ARRAY "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Name>' ist kein Array."
#define FEHLER_KEINE_STRUKTUR "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Name>' ist keine Strukturvariable."
#define FEHLER_ARRAYGROESSE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Größe '<Zahl>' ist für ein Array nicht erlaubt. Erlaubt sind Ganzzahlen ab 1."
#define FEHLER_ARRAYDIMENSION "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Array '<Name>' besitzt <eine Dimension/zwei Dimensionen>. Der Zugriff passt nicht dazu."
#define FEHLER_SCHLEIFENSTEUERUNG_AUSSERHALB "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Diese Anweisung darf nur innerhalb einer Schleife verwendet werden."
#define FEHLER_ANWEISUNG_NUR_IN_FUNKTION "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Diese Anweisung darf nur innerhalb einer Funktion verwendet werden."
#define FEHLER_ANWEISUNG_NUR_AUF_OBERSTER_EBENE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Diese Anweisung darf nur außerhalb von Funktionen, Schleifen und Verzweigungen verwendet werden."
#define FEHLER_KEIN_SUBJEKT "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Wort '<Wort>' bezieht sich auf keine Variable."
#define FEHLER_OHNE_FRAGE "[FEHLER]: <Datei>:<Zeile>:<Spalte>: '<Name>' rechnet etwas aus, wurde davor jedoch nichts gefragt."
#define FEHLER_FRAGE_OHNE_RECHNUNG "[FEHLER]: <Datei>:<Zeile>:<Spalte>: Aus der Frage geht keine Rechnung hervor."

// --- Laufzeit ---
#define LAUFZEITFEHLER_KEIN_SPEICHER "[LAUFZEITFEHLER]: Es ist kein Speicher mehr vorhanden."
#define LAUFZEITFEHLER_STAPEL_VOLL "[LAUFZEITFEHLER]: Es wurden zu viele Funktionen ineinander aufgerufen."

#endif // FEHLERMELDUNGEN_HPP
