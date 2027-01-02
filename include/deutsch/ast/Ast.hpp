#ifndef AST_HPP
#define AST_HPP
/**
 * @file Ast.hpp
 * @brief Abstrakter Syntaxbaum (EBNF, Spezifikation 3.2).
 *
 * Der Parser kennt keine Symboltabelle. Er hält deshalb alles offen, was erst
 * die Semantik entscheiden kann: ob ein Name Variable, Funktion oder Struktur
 * ist, ob "Pauls" ein Genitiv ist und worauf sich ein Pronomen bezieht.
 * Synonyme ergeben denselben Knoten. Die Semantik verändert den Baum nicht.
 */
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "deutsch/quelle/Quellposition.hpp"

namespace deutsch::ast {

using quelle::Quellposition;

// --- Ausdrücke ---------------------------------------------------------------

/** @brief Art eines Ausdrucks. */
enum class AusdrucksArt { ZAHL, TEXT, NAME, FELD, PRONOMEN, NOMEN, DIES, ELEMENT, RECHNUNG, NEGATION, ERGEBNIS, FEHLER };

/** @brief Basis aller Ausdrücke. */
struct Ausdruck {
    AusdrucksArt art;        ///< Art des Knotens.
    Quellposition stelle;    ///< Erstes Zeichen.
    /** @brief Legt den Knoten an. @param a Art. @param s Stelle. */
    Ausdruck(AusdrucksArt a, Quellposition s) : art(a), stelle(s) {}
    virtual ~Ausdruck() = default;
    Ausdruck(const Ausdruck&) = delete;
    Ausdruck& operator=(const Ausdruck&) = delete;
};
using AusdruckPtr = std::unique_ptr<Ausdruck>;

/** @brief Name mit Stelle; qualifizierte Namen enthalten Punkte ("Multiplikation.Flurina"). */
struct Name {
    std::string text;        ///< Name wie geschrieben; leer = nicht vorhanden.
    Quellposition stelle;    ///< Erstes Zeichen.
};

/** @brief Rechenoperation. */
enum class Rechenart { SUMME, DIFFERENZ, PRODUKT, QUOTIENT };

/** @brief Zahl-Literal oder Zahlwort. */
struct ZahlAusdruck : Ausdruck {
    std::string text;            ///< Literal ohne überzählige Kommas, bei Zahlwörtern die Ziffern; "minus -3" ist schon verrechnet ("3").
    std::string original;        ///< Wie geschrieben, für Meldungen.
    bool istKommazahl = false;   ///< Typ double nach REQ-LEX-03.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ZahlAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::ZAHL, s) {}
};

/** @brief Teil eines String-Literals: fester Text oder Platzhalter (REQ-SEM-01). */
struct Textteil {
    std::string text;        ///< Fester Text nach Auswertung der Escape-Sequenzen; nur gültig ohne ausdruck.
    AusdruckPtr ausdruck;    ///< Platzhalter: NAME oder RECHNUNG; sonst nullptr.
};

/** @brief String-Literal, auch mit Platzhaltern. */
struct TextAusdruck : Ausdruck {
    std::vector<Textteil> teile;   ///< Teile in Reihenfolge; leer beim leeren String.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit TextAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::TEXT, s) {}
};

/** @brief Verwendung eines Namens als Wert, auch als Platzhalter "<Emma>" ohne Anführungszeichen. */
struct NameAusdruck : Ausdruck {
    Name name;                       ///< Name, auch qualifiziert.
    bool alsPlatzhalter = false;     ///< Ohne Anführungszeichen als "<Emma>" bzw. "[Emma]" geschrieben (REQ-SYN-01).
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit NameAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::NAME, s) {}
};

/** @brief Feldzugriff "Pauls Alter" oder "Alter von Max" (REQ-SYN-11, REQ-LEX-09). */
struct FeldAusdruck : Ausdruck {
    Name besitzer;            ///< Bei istGenitiv wie geschrieben mit "s" ("Pauls"), sonst der Variablenname.
    Name feld;                ///< Feldname oder Wertnomen.
    bool istGenitiv = false;  ///< Form "Pauls Alter".
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit FeldAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::FELD, s) {}
};

/** @brief Pronomen allein als Wert oder Subjekt ("er"). */
struct PronomenAusdruck : Ausdruck {
    std::string wort;   ///< Pronomen klein geschrieben.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit PronomenAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::PRONOMEN, s) {}
};

/** @brief Nomen, das sich auf das Subjekt bezieht ("ihren Wert", "sein Alter", "ihr Tank"; REQ-LEX-02, REQ-SYN-10). */
struct NomenAusdruck : Ausdruck {
    std::string nomen;          ///< Wie geschrieben ("Namen").
    bool mitPronomen = false;   ///< Davor stand ein Pronomen.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit NomenAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::NOMEN, s) {}
};

/** @brief "dies" in einer nachgestellten Bedingung (REQ-SEM-04). */
struct DiesAusdruck : Ausdruck {
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit DiesAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::DIES, s) {}
};

/** @brief Worauf sich ein Elementzugriff bezieht. */
enum class ElementArt { LISTE, ARRAY, STRUKTUR };

/** @brief Einzelnes Element einer Liste, eines Arrays oder Feld einer Struktur (element_ref, field_ref, value_read). */
struct ElementAusdruck : Ausdruck {
    ElementArt worin;       ///< Art des Behälters laut Phrase.
    Name behaelter;         ///< Variable; bei "Das Regal gibt das erste Feld aus" das Subjekt; leer bei einem Pronomen oder
                            ///< Plural-Subjekt, dann gilt das Element jedes Subjekts der Ausgabe (REQ-LEX-09).
    AusdruckPtr position;   ///< LISTE/ARRAY: ZAHL oder NAME, ab 1.
    AusdruckPtr zeile;      ///< ARRAY: Zeile ab 1 oder nullptr.
    Name feld;              ///< STRUKTUR: Feldname.
    /** @brief Legt den Knoten an. @param s Stelle. @param a Behälterart. */
    ElementAusdruck(Quellposition s, ElementArt a) : Ausdruck(AusdrucksArt::ELEMENT, s), worin(a) {}
};

/** @brief Rechnung in Klammern oder im Platzhalter; Punkt vor Strich steckt in der Baumform (REQ-SYN-14). */
struct RechnungAusdruck : Ausdruck {
    Rechenart op;         ///< Operation.
    AusdruckPtr links;    ///< Linker Operand.
    AusdruckPtr rechts;   ///< Rechter Operand.
    /** @brief Legt den Knoten an. @param s Stelle. @param o Operation. */
    RechnungAusdruck(Quellposition s, Rechenart o) : Ausdruck(AusdrucksArt::RECHNUNG, s), op(o) {}
};

/** @brief "das Negative von X". */
struct NegationAusdruck : Ausdruck {
    AusdruckPtr operand;   ///< Negierter Wert.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit NegationAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::NEGATION, s) {}
};

/** @brief "das Ergebnis", "das Produkt", "diese Summe" … (REQ-SYN-14). */
struct ErgebnisAusdruck : Ausdruck {
    std::optional<Rechenart> op;   ///< Verlangte Operation; leer bei "das Ergebnis".
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ErgebnisAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::ERGEBNIS, s) {}
};

/** @brief Nicht auswertbarer Ausdruck; der Fehler ist schon gemeldet. */
struct FehlerAusdruck : Ausdruck {
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit FehlerAusdruck(Quellposition s) : Ausdruck(AusdrucksArt::FEHLER, s) {}
};

// --- Bedingungen -------------------------------------------------------------

/** @brief Vergleichsoperation (REQ-SYN-15). */
enum class Vergleichsart { GROESSER, KLEINER, GROESSER_GLEICH, KLEINER_GLEICH, GLEICH, UNGLEICH };
/** @brief Art eines Bedingungsknotens. */
enum class BedingungsArt { VERGLEICH, UND, ODER };

/** @brief Bedingung (EBNF condition). */
struct Bedingung {
    BedingungsArt art = BedingungsArt::VERGLEICH;          ///< Art.
    Quellposition stelle;                                  ///< Erstes Zeichen.
    Vergleichsart vergleich = Vergleichsart::GLEICH;       ///< VERGLEICH: Operation.
    bool nachLaenge = false;                               ///< VERGLEICH: "länger" oder "kürzer".
    bool mitAls = false;                                   ///< VERGLEICH: "als" steht da (automatische Schrittweite, REQ-SEM-02).
    AusdruckPtr links;                                     ///< VERGLEICH: linker Operand.
    AusdruckPtr rechts;                                    ///< VERGLEICH: rechter Operand oder nullptr, wenn er fehlt (Beispiel 36).
    std::unique_ptr<Bedingung> a;                          ///< UND/ODER: linke Seite.
    std::unique_ptr<Bedingung> b;                          ///< UND/ODER: rechte Seite.
};
using BedingungPtr = std::unique_ptr<Bedingung>;

// --- Subjekte ----------------------------------------------------------------

/** @brief Form des Subjekts (REQ-LEX-02, REQ-LEX-09). */
enum class SubjektArt { NAME, PRONOMEN, DIE_ZWEI, BEIDE, MEHRERE, ELEMENT };

/** @brief Subjekt oder Ziel einer Anweisung. */
struct Subjekt {
    SubjektArt art = SubjektArt::NAME;   ///< Form.
    Quellposition stelle;                ///< Erstes Zeichen.
    std::vector<Name> namen;             ///< NAME: genau einer; MEHRERE: mindestens zwei.
    AusdruckPtr element;                 ///< ELEMENT: ELEMENT oder FELD (element_ref).
};

// --- Anweisungen -------------------------------------------------------------

/** @brief Art einer Anweisung. */
enum class AnweisungsArt {
    MODUL_IMPORT, EINSTIEGSPUNKT, PROGRAMMENDE, FUNKTIONSENDE,
    DEKLARATION, ZUWEISUNG, LISTENBILDUNG, STRUKTUR_DEFINITION, STRUKTUR_INSTANZ, ARRAY_DEFINITION, WERT_LESEN,
    BERECHNUNG, WERTE_RECHNUNG, DURCH_ERGEBNIS, ERGEBNIS_SAGEN, ZUFALLSZAHL,
    AUSGABE, EINGABE, FRAGE, ANTWORT,
    WENN, SCHLEIFE, SCHLEIFENSTEUERUNG,
    FUNKTIONSDEFINITION, PARAMETER_DEKLARATION, RUECKGABE, AUFRUF,
    LISTE_ANLEGEN, LISTE_UEBERGEBEN, LISTE_WEITERGEBEN, LISTE_ZEIGEN, LISTE_LETZTES_LOESCHEN, LISTE_HINZUFUEGEN,
    LISTE_HERAUSNEHMEN, WERT_SUCHEN, AUSWAHL,
    BEFOERDERUNG, AENDERUNG, DATEI_SCHREIBEN, DATEI_LESEN, FEHLER
};

/** @brief Basis aller Anweisungen. */
struct Anweisung {
    AnweisungsArt art;       ///< Art des Knotens.
    Quellposition stelle;    ///< Anfang der Anweisung.
    std::uint32_t satz = 0;  ///< Nummer des Satzes im Block; mit "und" verbundene Anweisungen teilen sie sich.
    /** @brief Legt den Knoten an. @param a Art. @param s Stelle. */
    Anweisung(AnweisungsArt a, Quellposition s) : art(a), stelle(s) {}
    virtual ~Anweisung() = default;
    Anweisung(const Anweisung&) = delete;
    Anweisung& operator=(const Anweisung&) = delete;
};
using AnweisungPtr = std::unique_ptr<Anweisung>;
using Anweisungen = std::vector<AnweisungPtr>;

/** @brief Knoten ohne eigene Daten: EINSTIEGSPUNKT, PROGRAMMENDE, FUNKTIONSENDE, FEHLER. */
struct EinfacheAnweisung : Anweisung { using Anweisung::Anweisung; };

/** @brief "Das Modul X wird eingebunden." */
struct ModulImport : Anweisung {
    Name modul;   ///< Bibliothekname.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ModulImport(Quellposition s) : Anweisung(AnweisungsArt::MODUL_IMPORT, s) {}
};

/** @brief Typ einer Deklaration ohne Wert. */
enum class Deklarationstyp { TEXT, ZAHL, GLEITKOMMAZAHL };
/** @brief "Anna ist ein Text." */
struct Deklaration : Anweisung {
    Subjekt ziel;           ///< Deklarierte Variable(n).
    Deklarationstyp typ{};  ///< Verlangter Typ.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Deklaration(Quellposition s) : Anweisung(AnweisungsArt::DEKLARATION, s) {}
};

/** @brief Gruppe des Zuweisungsverbs (Synonyme.md, Abschnitt 1). */
enum class Verbgruppe {
    IST,             ///< Zuweisung einer Zahl ("ist", "beträgt" …), auch "ist … alt".
    HEISST,          ///< Zuweisung eines Texts, auch "hat … in … umbenannt".
    HAT_DEN_WERT,    ///< Typ aus dem Wert, auch "wird nun der Wert … übergeben", "wird … hineingeschrieben", "hat … in … geändert".
    HAT_MENGE        ///< "hat 100 km Reichweite".
};
/** @brief Zuweisung an Variable, Feld oder Element. */
struct Zuweisung : Anweisung {
    Subjekt ziel;                      ///< Ziel; bei Elementen SubjektArt::ELEMENT.
    Verbgruppe verb{};                 ///< Verbgruppe (bestimmt die Umwandlung, REQ-SYN-01).
    AusdruckPtr wert;                  ///< Wert; eine Rechnung in Klammern steht als RECHNUNG hier.
    std::string einheit;               ///< Einheit oder leer.
    std::string nomen;                 ///< HAT_MENGE: Wertnomen; "hat seinen Namen in … geändert": Feldname; sonst leer.
    bool istFeldaenderung = false;     ///< "hat … in … geändert": nomen ist das Feld der Strukturvariable im Ziel.
    /** @brief Weitere Operanden ohne Klammern: bei HEISST anzuhängende Texte (op SUMME), sonst Rechnungen mit dem Ziel
     *         nach der Zuweisung ("ist Emma + 2"), schon nach Punkt vor Strich geordnet: je Eintrag ein Summand bzw. Faktor. */
    struct Folge { Rechenart op; AusdruckPtr operand; };
    std::vector<Folge> folgen;         ///< In Ausführungsreihenfolge.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Zuweisung(Quellposition s) : Anweisung(AnweisungsArt::ZUWEISUNG, s) {}
};

/** @brief "A, B und C sind Obst." */
struct Listenbildung : Anweisung {
    std::vector<AusdruckPtr> elemente;   ///< Werte vor "sind".
    Name ziel;                           ///< Neue Liste.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Listenbildung(Quellposition s) : Anweisung(AnweisungsArt::LISTENBILDUNG, s) {}
};

/** @brief "Eine Person besteht aus …" */
struct StrukturDefinition : Anweisung {
    Name name;                  ///< Strukturname.
    std::vector<Name> felder;   ///< Felder in Reihenfolge.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit StrukturDefinition(Quellposition s) : Anweisung(AnweisungsArt::STRUKTUR_DEFINITION, s) {}
};

/** @brief Initialisierung eines Felds. */
struct FeldInit {
    Name feld;              ///< Feldname.
    AusdruckPtr wert;       ///< Wert.
    std::string einheit;    ///< Einheit oder leer.
    Verbgruppe verb{};      ///< IST bei "sein Alter ist", sonst HAT_DEN_WERT.
};
/** @brief "Paul ist eine Person, …" */
struct StrukturInstanz : Anweisung {
    Name variable;                 ///< Neue Strukturvariable.
    std::optional<Subjekt> subjekt; ///< Gesetzt statt variable, wenn das Subjekt ein Pronomen oder Plural-Subjekt ist.
    Name struktur;                 ///< Strukturname, auch qualifiziert.
    std::vector<FeldInit> felder;  ///< Initialisierte Felder; leer bei "Paul ist eine Person.".
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit StrukturInstanz(Quellposition s) : Anweisung(AnweisungsArt::STRUKTUR_INSTANZ, s) {}
};

/** @brief Elementart eines Arrays laut Zusatz (REQ-SYN-12). */
enum class ArrayElementart { UNBESTIMMT, TEXT, KOMMAZAHL, GANZZAHL };
/** @brief "Ein Spielbrett besteht aus 3 * 3 Feldern …" */
struct ArrayDefinition : Anweisung {
    Name name;                       ///< Arrayname.
    std::unique_ptr<ZahlAusdruck> zeilen;   ///< Zeilen oder nullptr bei eindimensionalen Arrays.
    std::unique_ptr<ZahlAusdruck> felder;   ///< Felder (je Zeile).
    ArrayElementart elementart{};    ///< Elementart.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ArrayDefinition(Quellposition s) : Anweisung(AnweisungsArt::ARRAY_DEFINITION, s) {}
};

/** @brief "X ist der Wert, der … steht." und "X liest aus L die Stelle 2." */
struct WertLesen : Anweisung {
    Subjekt ziel;                               ///< Variable, die den Wert erhält.
    std::unique_ptr<ElementAusdruck> quelle;    ///< Gelesenes Element.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit WertLesen(Quellposition s) : Anweisung(AnweisungsArt::WERT_LESEN, s) {}
};

/** @brief Rechnung, deren Ergebnis das Subjekt erhält, auch "zählt … dazu" und "zieht … ab". */
struct Berechnung : Anweisung {
    Subjekt ziel;                          ///< Subjekt.
    Rechenart op{};                        ///< Operation.
    bool eigenerWert = false;              ///< Linker Operand ist der Wert des Subjekts ("dazu", "ab"); dann genau ein Operand.
    std::vector<AusdruckPtr> operanden;    ///< Werte in geschriebener Reihenfolge.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Berechnung(Quellposition s) : Anweisung(AnweisungsArt::BERECHNUNG, s) {}
};

/** @brief Rechnung mit "diese … Zahlen" bzw. "diese … Texte" (nur in Funktionen, REQ-SYN-14). */
struct WerteRechnung : Anweisung {
    Subjekt ziel;                       ///< Subjekt.
    Rechenart op{};                     ///< SUMME oder PRODUKT.
    bool alsTexte = false;              ///< "Texte" statt "Zahlen".
    std::optional<std::string> anzahl;  ///< Angegebene Anzahl als Ziffern.
    std::vector<AusdruckPtr> davor;     ///< Nur SUMME mit "Zahlen": weitere Werte vor "diese … Zahlen" ("zählt A und diese zwei Zahlen zusammen").
    std::vector<AusdruckPtr> danach;    ///< Ebenso weitere Werte dahinter.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit WerteRechnung(Quellposition s) : Anweisung(AnweisungsArt::WERTE_RECHNUNG, s) {}
};

/** @brief ", und dividiert A durch diese Summe" (Beispiel 42). */
struct DurchErgebnis : Anweisung {
    Subjekt ziel;                 ///< Subjekt der vorangehenden Rechnung.
    AusdruckPtr dividend;         ///< A.
    std::optional<Rechenart> op;  ///< Genannte Operation.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit DurchErgebnis(Quellposition s) : Anweisung(AnweisungsArt::DURCH_ERGEBNIS, s) {}
};

/** @brief ", und sagt das Ergebnis": gibt den Wert des Subjekts der vorangehenden Rechnung aus. */
struct ErgebnisSagen : Anweisung {
    Subjekt ziel;   ///< Subjekt der vorangehenden Rechnung.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ErgebnisSagen(Quellposition s) : Anweisung(AnweisungsArt::ERGEBNIS_SAGEN, s) {}
};

/** @brief "X sagt eine zufällige Zahl zwischen A und B." */
struct Zufallszahl : Anweisung {
    Subjekt ziel;                         ///< Erhält die Zahl; sie wird auch ausgegeben.
    std::unique_ptr<ZahlAusdruck> von;    ///< Erste Grenze.
    std::unique_ptr<ZahlAusdruck> bis;    ///< Zweite Grenze.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Zufallszahl(Quellposition s) : Anweisung(AnweisungsArt::ZUFALLSZAHL, s) {}
};

/** @brief Schreibweise einer Ausgabe (REQ-SYN-04). */
enum class Ausgabemodus { NORMAL, GROSS, KLEIN };
/** @brief Ausgabe; eine nachgestellte Bedingung gehört zur Ausgabe (REQ-SEM-04). */
struct Ausgabe : Anweisung {
    Subjekt subjekt;            ///< Subjekt.
    Ausgabemodus modus{};       ///< Schreibweise.
    AusdruckPtr inhalt;         ///< TEXT, NOMEN, ELEMENT oder ein anderer Wert.
    BedingungPtr bedingung;     ///< ", wenn dies …" oder nullptr.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Ausgabe(Quellposition s) : Anweisung(AnweisungsArt::AUSGABE, s) {}
};

/** @brief "X fragt nach einer Zahl: …" */
struct Eingabe : Anweisung {
    Subjekt ziel;                                 ///< Variable für die Eingabe.
    bool zahlenabfrage = false;                   ///< "Eingabe einer Zahl" statt "Eingabe eines Werts" (Synonyme.md, Abschnitt 1).
    std::string nomen;                            ///< Wertnomen wie geschrieben.
    std::unique_ptr<TextAusdruck> aufforderung;   ///< Eingabeaufforderung oder nullptr.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Eingabe(Quellposition s) : Anweisung(AnweisungsArt::EINGABE, s) {}
};

/** @brief "A fragt B: …" */
struct Frage : Anweisung {
    Subjekt frager;                         ///< A.
    Subjekt gefragter;                      ///< B.
    std::unique_ptr<TextAusdruck> text;     ///< Fragetext.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Frage(Quellposition s) : Anweisung(AnweisungsArt::FRAGE, s) {}
};

/** @brief "B antwortet: …", auch mit "rechnet es aus". */
struct Antwort : Anweisung {
    Subjekt antwortender;                   ///< B.
    std::unique_ptr<TextAusdruck> text;     ///< Antworttext.
    bool rechnetAus = false;                ///< "B rechnet es aus" steht davor.
    bool merktErgebnis = false;             ///< "und merkt sich das Ergebnis" steht dabei.
    Subjekt rechner;                        ///< Subjekt von "rechnet es aus"; nur gültig bei rechnetAus.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Antwort(Quellposition s) : Anweisung(AnweisungsArt::ANTWORT, s) {}
};

/** @brief Zweig einer Verzweigung. */
struct Zweig {
    BedingungPtr bedingung;   ///< nullptr nur beim letzten "sonst".
    Anweisungen koerper;      ///< Anweisungen; leer bei leerem Block.
};
/** @brief "Wenn …, …, sonst …" (REQ-SEM-05). */
struct Wenn : Anweisung {
    std::vector<Zweig> zweige;   ///< In Prüfreihenfolge.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Wenn(Quellposition s) : Anweisung(AnweisungsArt::WENN, s) {}
};

/** @brief Schleife (REQ-SEM-02). */
struct Schleife : Anweisung {
    bool kopfgeprueft = true;    ///< "Solange" steht vor dem Körper (while), sonst do-while.
    bool bis = false;            ///< "bis X N ist": laufvariable und grenze gelten, bedingung ist nullptr.
    Name laufvariable;           ///< Bei bis: X.
    AusdruckPtr grenze;          ///< Bei bis: N.
    BedingungPtr bedingung;      ///< Ohne bis: Bedingung.
    Anweisungen koerper;         ///< Anweisungen.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Schleife(Quellposition s) : Anweisung(AnweisungsArt::SCHLEIFE, s) {}
};
/** @brief continue bzw. break. */
struct Schleifensteuerung : Anweisung {
    bool abbruch = false;   ///< true: Schleife beenden; false: Durchgang überspringen.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Schleifensteuerung(Quellposition s) : Anweisung(AnweisungsArt::SCHLEIFENSTEUERUNG, s) {}
};

/** @brief "X merkt sich folgende Schritte: '…'." */
struct Funktionsdefinition : Anweisung {
    Name name;             ///< Funktionsname.
    Anweisungen koerper;   ///< Anweisungen einschließlich PARAMETER_DEKLARATION, bis höchstens zu einem FUNKTIONSENDE auf Körperebene.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Funktionsdefinition(Quellposition s) : Anweisung(AnweisungsArt::FUNKTIONSDEFINITION, s) {}
};

/** @brief Parameterart laut Phrase (REQ-SYN-07). */
enum class Parameterart { ZAHL, GLEITKOMMAZAHL, TEXT, VARIABLE, STRUKTUR };
/** @brief Ein deklarierter Parameter. */
struct Parameter {
    Name name;                      ///< Name; leer, wenn er automatisch vergeben wird. Die Stelle ist immer gesetzt.
    Parameterart art{};             ///< Art.
    Name struktur;                  ///< STRUKTUR: Strukturname.
    bool istReferenz = false;       ///< "ist eine Referenz".
};
/** @brief "X nimmt zwei Zahlen, …" */
struct ParameterDeklaration : Anweisung {
    std::vector<Parameter> parameter;   ///< Alle Parameter in Reihenfolge, Anzahl wie angegeben.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ParameterDeklaration(Quellposition s) : Anweisung(AnweisungsArt::PARAMETER_DEKLARATION, s) {}
};

/** @brief "X gibt … zurück." */
struct Rueckgabe : Anweisung {
    AusdruckPtr wert;   ///< ERGEBNIS, NAME, Literal oder anderer Wert.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Rueckgabe(Quellposition s) : Anweisung(AnweisungsArt::RUECKGABE, s) {}
};

/** @brief Argument eines Aufrufs. */
struct Argument {
    AusdruckPtr wert;   ///< Wert.
    Name fuer;          ///< "für Zug.Bus": "Zug.Bus"; sonst leer.
};
/** @brief Funktionsaufruf in allen Formen (EBNF function_call). */
struct Aufruf : Anweisung {
    Name funktion;                      ///< Funktion; bei istUebergabe auch eine Variable möglich.
    std::vector<Argument> argumente;    ///< Argumente.
    std::optional<Subjekt> ziel;        ///< Erhält das Ergebnis; leer = verworfen.
    std::string nomen;                  ///< Wertnomen aus "merkt sich die Zahl" oder leer.
    bool istUebergabe = false;          ///< "Emma übergibt Flurina <Argument>": Ziel kann auch eine Variable sein.
    Name uebergebender;                 ///< Bei Formen mit übergebendem Subjekt.
    std::optional<Subjekt> uebergebende;  ///< Gesetzt statt uebergebender, wenn es ein Pronomen oder Plural-Subjekt ist.
    Name zurueckgebende;                ///< Name nach "welches" oder leer.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Aufruf(Quellposition s) : Anweisung(AnweisungsArt::AUFRUF, s) {}
};

/** @brief "X ist eine Liste." */
struct ListeAnlegen : Anweisung {
    Subjekt ziel;   ///< Neue leere Liste(n).
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ListeAnlegen(Quellposition s) : Anweisung(AnweisungsArt::LISTE_ANLEGEN, s) {}
};
/** @brief "A übergibt B eine Liste, auf dieser stehen die Zahlen …" */
struct ListeUebergeben : Anweisung {
    Name geber;                          ///< A.
    std::optional<Subjekt> subjekt;       ///< Gesetzt statt geber, wenn das Subjekt ein Pronomen oder Plural-Subjekt ist.
    Name empfaenger;                     ///< B.
    std::vector<AusdruckPtr> elemente;   ///< Werte.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ListeUebergeben(Quellposition s) : Anweisung(AnweisungsArt::LISTE_UEBERGEBEN, s) {}
};
/** @brief "A schenkt B ihre Liste." */
struct ListeWeitergeben : Anweisung {
    Name geber;                  ///< A.
    std::optional<Subjekt> subjekt;   ///< Gesetzt statt geber, wenn das Subjekt ein Pronomen oder Plural-Subjekt ist.
    Name empfaenger;             ///< B.
    bool quelleLeeren = false;   ///< schenkt, vermacht, vererbt (REQ-SYN-03).
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ListeWeitergeben(Quellposition s) : Anweisung(AnweisungsArt::LISTE_WEITERGEBEN, s) {}
};
/** @brief "A zeigt B diese Liste." */
struct ListeZeigen : Anweisung {
    Name quelle;   ///< A.
    std::optional<Subjekt> subjekt;   ///< Gesetzt statt quelle, wenn das Subjekt ein Pronomen ist.
    Name ziel;     ///< B, wird Referenz auf A.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ListeZeigen(Quellposition s) : Anweisung(AnweisungsArt::LISTE_ZEIGEN, s) {}
};
/** @brief "A löscht den letzten Wert der Liste." */
struct ListeLetztesLoeschen : Anweisung {
    Subjekt liste;       ///< Liste.
    std::string nomen;   ///< Wertnomen.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ListeLetztesLoeschen(Quellposition s) : Anweisung(AnweisungsArt::LISTE_LETZTES_LOESCHEN, s) {}
};
/** @brief "A fügt der Liste 8 hinzu." */
struct ListeHinzufuegen : Anweisung {
    Subjekt liste;      ///< Liste.
    AusdruckPtr wert;   ///< Wert.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ListeHinzufuegen(Quellposition s) : Anweisung(AnweisungsArt::LISTE_HINZUFUEGEN, s) {}
};
/** @brief "A nimmt aus sich die Zahl 55 heraus." bzw. "… an Position 2 heraus." */
struct ListeHerausnehmen : Anweisung {
    Subjekt subjekt;            ///< Subjekt.
    Name liste;                 ///< Ausdrücklich genannte Liste; leer bei einem Pronomen (dann das Subjekt).
    std::string nomen;          ///< Wertnomen; leer bei Angabe einer Position.
    AusdruckPtr wert;           ///< Wert oder nullptr.
    AusdruckPtr position;       ///< Position oder nullptr.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit ListeHerausnehmen(Quellposition s) : Anweisung(AnweisungsArt::LISTE_HERAUSNEHMEN, s) {}
};
/** @brief "A liest aus F die Zahl 55." */
struct WertSuchen : Anweisung {
    Subjekt ziel;               ///< Erhält den Wert.
    Name quelle;                ///< Liste, Array oder Struktur.
    bool mitArtikel = false;    ///< "dem"/"der" bzw. "im" davor: Array.
    std::string nomen;          ///< Wertnomen.
    AusdruckPtr wert;           ///< Gesuchter Wert.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit WertSuchen(Quellposition s) : Anweisung(AnweisungsArt::WERT_SUCHEN, s) {}
};
/** @brief "Der Verkäufer wählt ein Obst aus." */
struct Auswahl : Anweisung {
    Subjekt ziel;   ///< Erhält das Element.
    Name liste;     ///< Liste.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Auswahl(Quellposition s) : Anweisung(AnweisungsArt::AUSWAHL, s) {}
};

/** @brief "A befördert B um 2 km und verliert dabei immer 2 km Reichweite." */
struct Befoerderung : Anweisung {
    Subjekt akteur;                          ///< A.
    Subjekt ziel;                            ///< B, wird erhöht.
    AusdruckPtr betrag;                      ///< Betrag.
    std::string einheit;                     ///< Einheit oder leer.
    AusdruckPtr verlust;                     ///< Betrag des Verlusts oder nullptr.
    std::string verlustEinheit;              ///< Einheit oder leer.
    std::string verlustNomen;                ///< Wertnomen oder leer.
    bool immer = false;                      ///< "immer" steht dabei.
    Quellposition immerStelle;               ///< Stelle von "immer".
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Befoerderung(Quellposition s) : Anweisung(AnweisungsArt::BEFOERDERUNG, s) {}
};
/** @brief "X wird um 5 erhöht." bzw. "X verliert den Wert 2." */
struct Aenderung : Anweisung {
    Subjekt ziel;             ///< Ziel.
    bool erhoehen = false;    ///< true: erhöhen, false: vermindern.
    AusdruckPtr betrag;       ///< Betrag.
    std::string einheit;      ///< Einheit oder leer.
    std::string nomen;        ///< Wertnomen oder leer.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit Aenderung(Quellposition s) : Anweisung(AnweisungsArt::AENDERUNG, s) {}
};

/** @brief Schreiben in eine Datei (REQ-SYN-06). */
struct DateiSchreiben : Anweisung {
    Name datei;               ///< Pfad wie geschrieben, "\ " als Leerzeichen.
    bool anhaengen = true;    ///< Anhängen statt überschreiben.
    AusdruckPtr inhalt;       ///< TEXT oder NAME.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit DateiSchreiben(Quellposition s) : Anweisung(AnweisungsArt::DATEI_SCHREIBEN, s) {}
};
/** @brief "X liest Emma.txt und merkt sich was drinnen steht." */
struct DateiLesen : Anweisung {
    Subjekt ziel;   ///< Erhält den Inhalt.
    Name datei;     ///< Pfad.
    /** @brief Legt den Knoten an. @param s Stelle. */
    explicit DateiLesen(Quellposition s) : Anweisung(AnweisungsArt::DATEI_LESEN, s) {}
};

/** @brief Ergebnis des Parsens einer Datei. */
struct Programm {
    quelle::DateiId datei = 0;     ///< Datei.
    Anweisungen anweisungen;       ///< Bis einschließlich des festen Endpunkts (REQ-SEM-07).
    bool hatEndpunkt = false;      ///< "Das Programm endet hier." steht auf oberster Ebene.
};

/**
 * @brief Wandelt einen Ausdruck in seinen konkreten Typ um.
 * @tparam T Knotentyp passend zu art.
 * @param a Knoten.
 * @return Referenz auf den konkreten Knoten.
 */
template <class T> const T& als(const Ausdruck& a) { return static_cast<const T&>(a); }
/**
 * @brief Wandelt eine Anweisung in ihren konkreten Typ um.
 * @tparam T Knotentyp passend zu art.
 * @param a Knoten.
 * @return Referenz auf den konkreten Knoten.
 */
template <class T> const T& als(const Anweisung& a) { return static_cast<const T&>(a); }

} // namespace deutsch::ast
#endif // AST_HPP
