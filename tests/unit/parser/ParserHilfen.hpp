#ifndef PARSERHILFEN_HPP
#define PARSERHILFEN_HPP
/**
 * @file ParserHilfen.hpp
 * @brief Gemeinsame Hilfen der Parser-Tests.
 *
 * Die Tests vergleichen Knoten über eine Kurzform, die beschreibe() hier aus
 * den Feldern der Knoten bildet. Sie ist unabhängig von ast::alsText, deren
 * Format nicht dokumentiert ist. Felder mit Standardwert fehlen in der
 * Kurzform; ein unerwartet gesetztes Feld fällt dadurch auf.
 *
 * Ausdrücke: 5 (Ganzzahl), 5,0d (Kommazahl), "a{Emma}" (Text mit Platzhalter),
 * Emma (Name), <Emma> (Name als Platzhalter), GEN(Pauls,Alter), VON(Max,Alter),
 * NOMEN(Wert), NOMEN(Wert,pron), LISTE(Anna,2), ARRAY(Regal,2),
 * ARRAY(Regal,2,z3) mit Zeile 3, STRUKTUR(Paul,Alter), (A + B), NEG(A),
 * ERGEBNIS, ERGEBNIS(+), "-" für nullptr.
 */
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>

#include "TestRahmen.hpp"
#include "deutsch/ast/Ast.hpp"
#include "deutsch/diagnose/DiagnoseSammler.hpp"
#include "deutsch/parser/Parser.hpp"
#include "deutsch/quelle/Quelldatei.hpp"

namespace parsertest {

using namespace deutsch;
using namespace deutsch::ast;

/** @brief Ergebnis eines Parserlaufs samt Quelle und Meldungen. */
struct Lauf {
    quelle::Quellverwaltung quellen;            ///< Besitzt den Text.
    diagnose::DiagnoseSammler sammler{quellen}; ///< Meldungen.
    Programm programm;                          ///< Syntaxbaum.
};

/** @brief Parst einen Text als Datei "Test.deu". @param text Programmtext. @return Syntaxbaum und Meldungen. */
inline std::unique_ptr<Lauf> parse(const std::string& text) {
    auto lauf = std::make_unique<Lauf>();
    const auto id = lauf->quellen.fuegeHinzu("Test.deu", text);
    lauf->programm = parser::parseDatei(lauf->quellen.datei(id), lauf->sammler);
    return lauf;
}

/** @brief Verbindet alle Meldungstexte. @param lauf Parserlauf. @return Je Meldung eine Zeile. */
inline std::string meldungen(const Lauf& lauf) {
    std::string aus;
    for (const auto& d : lauf.sammler.alle()) aus += "\n        " + d.text;
    return aus;
}

/** @brief Liefert das Zeichen einer Rechenart. @param op Operation. @return "+", "-", "*" oder "/". */
inline std::string zeichen(Rechenart op) {
    switch (op) {
    case Rechenart::SUMME: return "+";
    case Rechenart::DIFFERENZ: return "-";
    case Rechenart::PRODUKT: return "*";
    case Rechenart::QUOTIENT: return "/";
    }
    return "?";
}

/** @brief Beschreibt einen Ausdruck in Kurzform. @param a Ausdruck oder nullptr. @return Kurzform. */
inline std::string beschreibe(const Ausdruck* a) {
    if (a == nullptr) return "-";
    switch (a->art) {
    case AusdrucksArt::ZAHL: {
        const auto& z = als<ZahlAusdruck>(*a);
        return z.text + (z.istKommazahl ? "d" : "");
    }
    case AusdrucksArt::TEXT: {
        std::string aus = "\"";
        for (const auto& teil : als<TextAusdruck>(*a).teile)
            aus += teil.ausdruck ? "{" + beschreibe(teil.ausdruck.get()) + "}" : teil.text;
        return aus + "\"";
    }
    case AusdrucksArt::NAME: {
        const auto& n = als<NameAusdruck>(*a);
        return n.alsPlatzhalter ? "<" + n.name.text + ">" : n.name.text;
    }
    case AusdrucksArt::FELD: {
        const auto& f = als<FeldAusdruck>(*a);
        return std::string(f.istGenitiv ? "GEN(" : "VON(") + f.besitzer.text + "," + f.feld.text + ")";
    }
    case AusdrucksArt::PRONOMEN: return "PRON(" + als<PronomenAusdruck>(*a).wort + ")";
    case AusdrucksArt::NOMEN: {
        const auto& n = als<NomenAusdruck>(*a);
        return "NOMEN(" + n.nomen + (n.mitPronomen ? ",pron)" : ")");
    }
    case AusdrucksArt::DIES: return "DIES";
    case AusdrucksArt::ELEMENT: {
        const auto& e = als<ElementAusdruck>(*a);
        if (e.worin == ElementArt::STRUKTUR) return "STRUKTUR(" + e.behaelter.text + "," + e.feld.text + ")";
        return std::string(e.worin == ElementArt::LISTE ? "LISTE(" : "ARRAY(") + e.behaelter.text + "," +
               beschreibe(e.position.get()) + (e.zeile ? ",z" + beschreibe(e.zeile.get()) : "") + ")";
    }
    case AusdrucksArt::RECHNUNG: {
        const auto& r = als<RechnungAusdruck>(*a);
        return "(" + beschreibe(r.links.get()) + " " + zeichen(r.op) + " " + beschreibe(r.rechts.get()) + ")";
    }
    case AusdrucksArt::NEGATION: return "NEG(" + beschreibe(als<NegationAusdruck>(*a).operand.get()) + ")";
    case AusdrucksArt::ERGEBNIS: {
        const auto& e = als<ErgebnisAusdruck>(*a);
        return e.op ? "ERGEBNIS(" + zeichen(*e.op) + ")" : "ERGEBNIS";
    }
    case AusdrucksArt::FEHLER: return "FEHLER";
    }
    return "?";
}

/** @brief Beschreibt eine Bedingung, z. B. "(Anna >(als) 5)". @param b Bedingung oder nullptr. @return Kurzform. */
inline std::string beschreibe(const Bedingung* b) {
    if (b == nullptr) return "-";
    if (b->art != BedingungsArt::VERGLEICH)
        return "(" + beschreibe(b->a.get()) + (b->art == BedingungsArt::UND ? " UND " : " ODER ") +
               beschreibe(b->b.get()) + ")";
    std::string op;
    switch (b->vergleich) {
    case Vergleichsart::GROESSER: op = ">"; break;
    case Vergleichsart::KLEINER: op = "<"; break;
    case Vergleichsart::GROESSER_GLEICH: op = ">="; break;
    case Vergleichsart::KLEINER_GLEICH: op = "<="; break;
    case Vergleichsart::GLEICH: op = "=="; break;
    case Vergleichsart::UNGLEICH: op = "!="; break;
    }
    return "(" + beschreibe(b->links.get()) + " " + op + (b->mitAls ? "(als)" : "") +
           (b->nachLaenge ? "(laenge)" : "") + " " + beschreibe(b->rechts.get()) + ")";
}

/** @brief Beschreibt ein Subjekt, z. B. "Anna", "Anna&Paula", "DIE_ZWEI". @param s Subjekt. @return Kurzform. */
inline std::string beschreibe(const Subjekt& s) {
    switch (s.art) {
    case SubjektArt::PRONOMEN: return "PRONOMEN";
    case SubjektArt::DIE_ZWEI: return "DIE_ZWEI";
    case SubjektArt::BEIDE: return "BEIDE";
    case SubjektArt::ELEMENT: return beschreibe(s.element.get());
    case SubjektArt::NAME:
    case SubjektArt::MEHRERE: break;
    }
    std::string aus = s.art == SubjektArt::NAME && s.namen.size() != 1 ? "FALSCHE_ANZAHL:" : "";
    for (std::size_t i = 0; i < s.namen.size(); ++i) aus += (i ? "&" : "") + s.namen[i].text;
    return aus;
}

/** @brief Beschreibt eine Liste von Ausdrücken. @param liste Ausdrücke. @return Kurzform in eckigen Klammern. */
inline std::string beschreibe(const std::vector<AusdruckPtr>& liste) {
    std::string aus = "[";
    for (std::size_t i = 0; i < liste.size(); ++i) aus += (i ? "; " : "") + beschreibe(liste[i].get());
    return aus + "]";
}

/** @brief Beschreibt ein Feld nur, wenn es gesetzt ist. @param name Feldname. @param wert Wert. @return " name=wert" oder leer. */
inline std::string feld(const char* name, const std::string& wert) {
    return wert.empty() ? "" : std::string(" ") + name + "=" + wert;
}

/** @brief Beschreibt einen Schalter nur, wenn er gesetzt ist. @param name Name. @param wert Wert. @return " name" oder leer. */
inline std::string schalter(const char* name, bool wert) { return wert ? std::string(" ") + name : ""; }

/** @brief Liefert den Namen einer Verbgruppe. @param verb Verbgruppe. @return Name. */
inline std::string beschreibe(Verbgruppe verb) {
    switch (verb) {
    case Verbgruppe::IST: return "IST";
    case Verbgruppe::HEISST: return "HEISST";
    case Verbgruppe::HAT_DEN_WERT: return "WERT";
    case Verbgruppe::HAT_MENGE: return "MENGE";
    }
    return "?";
}

std::string beschreibe(const Anweisungen& anweisungen);

/** @brief Beschreibt einen Parameter, z. B. "ZAHL:Emma". @param p Parameter. @return Kurzform. */
inline std::string beschreibe(const Parameter& p) {
    std::string art;
    switch (p.art) {
    case Parameterart::ZAHL: art = "ZAHL"; break;
    case Parameterart::GLEITKOMMAZAHL: art = "GLEITKOMMAZAHL"; break;
    case Parameterart::TEXT: art = "TEXT"; break;
    case Parameterart::VARIABLE: art = "VARIABLE"; break;
    case Parameterart::STRUKTUR: art = "STRUKTUR(" + p.struktur.text + ")"; break;
    }
    return art + ":" + p.name.text + (p.istReferenz ? "&" : "");
}

/** @brief Beschreibt eine Anweisung mit allen gesetzten Feldern. @param a Anweisung. @return Kurzform. */
inline std::string beschreibe(const Anweisung& a) {
    switch (a.art) {
    case AnweisungsArt::EINSTIEGSPUNKT: return "EINSTIEGSPUNKT";
    case AnweisungsArt::PROGRAMMENDE: return "PROGRAMMENDE";
    case AnweisungsArt::FUNKTIONSENDE: return "FUNKTIONSENDE";
    case AnweisungsArt::FEHLER: return "FEHLER";
    case AnweisungsArt::MODUL_IMPORT: return "MODUL " + als<ModulImport>(a).modul.text;
    case AnweisungsArt::DEKLARATION: {
        const auto& x = als<Deklaration>(a);
        const char* typ = x.typ == Deklarationstyp::TEXT ? "TEXT" : x.typ == Deklarationstyp::ZAHL ? "ZAHL" : "GLEITKOMMAZAHL";
        return "DEKLARATION " + beschreibe(x.ziel) + " " + typ;
    }
    case AnweisungsArt::ZUWEISUNG: {
        const auto& x = als<Zuweisung>(a);
        std::string aus = "ZUWEISUNG " + beschreibe(x.ziel) + " " + beschreibe(x.verb) + " " + beschreibe(x.wert.get());
        for (const auto& f : x.folgen) aus += " [" + zeichen(f.op) + " " + beschreibe(f.operand.get()) + "]";
        return aus + feld("einheit", x.einheit) + feld("nomen", x.nomen) + schalter("feldaenderung", x.istFeldaenderung);
    }
    case AnweisungsArt::LISTENBILDUNG: {
        const auto& x = als<Listenbildung>(a);
        return "LISTENBILDUNG " + x.ziel.text + " " + beschreibe(x.elemente);
    }
    case AnweisungsArt::STRUKTUR_DEFINITION: {
        const auto& x = als<StrukturDefinition>(a);
        std::string aus = "STRUKTURDEFINITION " + x.name.text + " [";
        for (std::size_t i = 0; i < x.felder.size(); ++i) aus += (i ? "; " : "") + x.felder[i].text;
        return aus + "]";
    }
    case AnweisungsArt::STRUKTUR_INSTANZ: {
        const auto& x = als<StrukturInstanz>(a);
        std::string aus = "STRUKTURINSTANZ " + x.variable.text + " " + x.struktur.text;
        for (const auto& f : x.felder)
            aus += " [" + f.feld.text + " " + beschreibe(f.verb) + " " + beschreibe(f.wert.get()) + feld("einheit", f.einheit) + "]";
        return aus;
    }
    case AnweisungsArt::ARRAY_DEFINITION: {
        const auto& x = als<ArrayDefinition>(a);
        std::string art;
        switch (x.elementart) {
        case ArrayElementart::UNBESTIMMT: art = "UNBESTIMMT"; break;
        case ArrayElementart::TEXT: art = "TEXT"; break;
        case ArrayElementart::KOMMAZAHL: art = "KOMMAZAHL"; break;
        case ArrayElementart::GANZZAHL: art = "GANZZAHL"; break;
        }
        return "ARRAYDEFINITION " + x.name.text + " " + beschreibe(x.zeilen.get()) + "x" + beschreibe(x.felder.get()) + " " + art;
    }
    case AnweisungsArt::WERT_LESEN: {
        const auto& x = als<WertLesen>(a);
        return "WERTLESEN " + beschreibe(x.ziel) + " " + beschreibe(x.quelle.get());
    }
    case AnweisungsArt::BERECHNUNG: {
        const auto& x = als<Berechnung>(a);
        return "BERECHNUNG " + beschreibe(x.ziel) + " " + zeichen(x.op) + " " + beschreibe(x.operanden) + schalter("eigener", x.eigenerWert);
    }
    case AnweisungsArt::WERTE_RECHNUNG: {
        const auto& x = als<WerteRechnung>(a);
        return "WERTERECHNUNG " + beschreibe(x.ziel) + " " + zeichen(x.op) + (x.alsTexte ? " TEXTE " : " ZAHLEN ") +
               (x.anzahl ? *x.anzahl : "alle") + (x.davor.empty() ? "" : " davor=" + beschreibe(x.davor)) +
               (x.danach.empty() ? "" : " danach=" + beschreibe(x.danach));
    }
    case AnweisungsArt::DURCH_ERGEBNIS: {
        const auto& x = als<DurchErgebnis>(a);
        return "DURCHERGEBNIS " + beschreibe(x.ziel) + " " + beschreibe(x.dividend.get()) + " " + (x.op ? zeichen(*x.op) : "-");
    }
    case AnweisungsArt::ERGEBNIS_SAGEN: return "ERGEBNISSAGEN " + beschreibe(als<ErgebnisSagen>(a).ziel);
    case AnweisungsArt::ZUFALLSZAHL: {
        const auto& x = als<Zufallszahl>(a);
        return "ZUFALLSZAHL " + beschreibe(x.ziel) + " " + beschreibe(x.von.get()) + ".." + beschreibe(x.bis.get());
    }
    case AnweisungsArt::AUSGABE: {
        const auto& x = als<Ausgabe>(a);
        const char* modus = x.modus == Ausgabemodus::NORMAL ? "NORMAL" : x.modus == Ausgabemodus::GROSS ? "GROSS" : "KLEIN";
        return "AUSGABE " + beschreibe(x.subjekt) + " " + modus + " " + beschreibe(x.inhalt.get()) +
               (x.bedingung ? " wenn " + beschreibe(x.bedingung.get()) : "");
    }
    case AnweisungsArt::EINGABE: {
        const auto& x = als<Eingabe>(a);
        return "EINGABE " + beschreibe(x.ziel) + (x.zahlenabfrage ? " ZAHL " : " WERT ") + x.nomen +
               (x.aufforderung ? " " + beschreibe(x.aufforderung.get()) : "");
    }
    case AnweisungsArt::FRAGE: {
        const auto& x = als<Frage>(a);
        return "FRAGE " + beschreibe(x.frager) + " " + beschreibe(x.gefragter) + " " + beschreibe(x.text.get());
    }
    case AnweisungsArt::ANTWORT: {
        const auto& x = als<Antwort>(a);
        return "ANTWORT " + beschreibe(x.antwortender) + " " + beschreibe(x.text.get()) +
               (x.rechnetAus ? " rechner=" + beschreibe(x.rechner) : "") + schalter("merkt", x.merktErgebnis);
    }
    case AnweisungsArt::WENN: {
        std::string aus = "WENN";
        for (const auto& z : als<Wenn>(a).zweige) aus += " " + beschreibe(z.bedingung.get()) + "{" + beschreibe(z.koerper) + "}";
        return aus;
    }
    case AnweisungsArt::SCHLEIFE: {
        const auto& x = als<Schleife>(a);
        return std::string("SCHLEIFE ") + (x.kopfgeprueft ? "KOPF " : "FUSS ") +
               (x.bis ? "bis " + x.laufvariable.text + " " + beschreibe(x.grenze.get()) + (x.bedingung ? " BEDINGUNG_GESETZT" : "")
                      : beschreibe(x.bedingung.get())) +
               "{" + beschreibe(x.koerper) + "}";
    }
    case AnweisungsArt::SCHLEIFENSTEUERUNG: return als<Schleifensteuerung>(a).abbruch ? "ABBRUCH" : "WEITER";
    case AnweisungsArt::FUNKTIONSDEFINITION: {
        const auto& x = als<Funktionsdefinition>(a);
        return "FUNKTION " + x.name.text + "{" + beschreibe(x.koerper) + "}";
    }
    case AnweisungsArt::PARAMETER_DEKLARATION: {
        std::string aus = "PARAMETER";
        for (const auto& p : als<ParameterDeklaration>(a).parameter) aus += " " + beschreibe(p);
        return aus;
    }
    case AnweisungsArt::RUECKGABE: return "RUECKGABE " + beschreibe(als<Rueckgabe>(a).wert.get());
    case AnweisungsArt::AUFRUF: {
        const auto& x = als<Aufruf>(a);
        std::string aus = "AUFRUF " + x.funktion.text + " [";
        for (std::size_t i = 0; i < x.argumente.size(); ++i)
            aus += (i ? "; " : "") + beschreibe(x.argumente[i].wert.get()) + feld("fuer", x.argumente[i].fuer.text);
        return aus + "]" + (x.ziel ? " ziel=" + beschreibe(*x.ziel) : "") + feld("nomen", x.nomen) +
               schalter("uebergabe", x.istUebergabe) + feld("von", x.uebergebender.text) + feld("welches", x.zurueckgebende.text);
    }
    case AnweisungsArt::LISTE_ANLEGEN: return "LISTEANLEGEN " + beschreibe(als<ListeAnlegen>(a).ziel);
    case AnweisungsArt::LISTE_UEBERGEBEN: {
        const auto& x = als<ListeUebergeben>(a);
        return "LISTEUEBERGEBEN " + x.geber.text + " " + x.empfaenger.text + " " + beschreibe(x.elemente);
    }
    case AnweisungsArt::LISTE_WEITERGEBEN: {
        const auto& x = als<ListeWeitergeben>(a);
        return "LISTEWEITERGEBEN " + x.geber.text + " " + x.empfaenger.text + schalter("leeren", x.quelleLeeren);
    }
    case AnweisungsArt::LISTE_ZEIGEN: return "LISTEZEIGEN " + als<ListeZeigen>(a).quelle.text + " " + als<ListeZeigen>(a).ziel.text;
    case AnweisungsArt::LISTE_LETZTES_LOESCHEN: {
        const auto& x = als<ListeLetztesLoeschen>(a);
        return "LETZTESLOESCHEN " + beschreibe(x.liste) + " " + x.nomen;
    }
    case AnweisungsArt::LISTE_HINZUFUEGEN: {
        const auto& x = als<ListeHinzufuegen>(a);
        return "HINZUFUEGEN " + beschreibe(x.liste) + " " + beschreibe(x.wert.get());
    }
    case AnweisungsArt::LISTE_HERAUSNEHMEN: {
        const auto& x = als<ListeHerausnehmen>(a);
        return "HERAUSNEHMEN " + beschreibe(x.subjekt) + feld("liste", x.liste.text) + feld("nomen", x.nomen) +
               (x.wert ? " wert=" + beschreibe(x.wert.get()) : "") + (x.position ? " position=" + beschreibe(x.position.get()) : "");
    }
    case AnweisungsArt::WERT_SUCHEN: {
        const auto& x = als<WertSuchen>(a);
        return "WERTSUCHEN " + beschreibe(x.ziel) + " " + x.quelle.text + schalter("artikel", x.mitArtikel) + " " + x.nomen + " " +
               beschreibe(x.wert.get());
    }
    case AnweisungsArt::AUSWAHL: return "AUSWAHL " + beschreibe(als<Auswahl>(a).ziel) + " " + als<Auswahl>(a).liste.text;
    case AnweisungsArt::BEFOERDERUNG: {
        const auto& x = als<Befoerderung>(a);
        return "BEFOERDERUNG " + beschreibe(x.akteur) + " " + beschreibe(x.ziel) + " " + beschreibe(x.betrag.get()) +
               feld("einheit", x.einheit) + (x.verlust ? " verlust=" + beschreibe(x.verlust.get()) : "") +
               feld("einheit", x.verlustEinheit) + feld("nomen", x.verlustNomen) + schalter("immer", x.immer);
    }
    case AnweisungsArt::AENDERUNG: {
        const auto& x = als<Aenderung>(a);
        return "AENDERUNG " + beschreibe(x.ziel) + (x.erhoehen ? " + " : " - ") + beschreibe(x.betrag.get()) +
               feld("einheit", x.einheit) + feld("nomen", x.nomen);
    }
    case AnweisungsArt::DATEI_SCHREIBEN: {
        const auto& x = als<DateiSchreiben>(a);
        return "DATEISCHREIBEN " + x.datei.text + (x.anhaengen ? " ANHAENGEN " : " UEBERSCHREIBEN ") + beschreibe(x.inhalt.get());
    }
    case AnweisungsArt::DATEI_LESEN: return "DATEILESEN " + beschreibe(als<DateiLesen>(a).ziel) + " " + als<DateiLesen>(a).datei.text;
    }
    return "?";
}

/** @brief Beschreibt mehrere Anweisungen. @param anweisungen Anweisungen. @return Kurzformen, getrennt mit " | ". */
inline std::string beschreibe(const Anweisungen& anweisungen) {
    std::string aus;
    for (std::size_t i = 0; i < anweisungen.size(); ++i) aus += (i ? " | " : "") + beschreibe(*anweisungen[i]);
    return aus;
}

/** @brief Meldet einen Unterschied samt Programmtext. @param text Programmtext. @param erwartet Erwartet. @param ist Erhalten. @param zeile Zeile des Tests. @param datei Testdatei. */
inline void vergleiche(const std::string& text, const std::string& erwartet, const std::string& ist, const char* datei, int zeile) {
    if (erwartet != ist)
        test::fehlschlag(datei, zeile, "Satz:     " + text + "\n      erwartet: " + erwartet + "\n      ist:      " + ist);
}

/**
 * @brief Prüft, dass ein Text ohne jede Meldung die erwarteten Anweisungen ergibt.
 * @param text Programmtext.
 * @param erwartet Kurzform nach beschreibe().
 * @param datei Testdatei.
 * @param zeile Zeile des Tests.
 */
inline void pruefeSatz(const std::string& text, const std::string& erwartet, const char* datei, int zeile) {
    const auto lauf = parse(text);
    vergleiche(text, erwartet, beschreibe(lauf->programm.anweisungen) + meldungen(*lauf), datei, zeile);
}

/**
 * @brief Prüft Sätze im Körper der Funktion Flurina.
 * @param text Sätze des Körpers; einfache Anführungszeichen sind darin nicht erlaubt.
 * @param erwartet Kurzform des Körpers.
 * @param datei Testdatei.
 * @param zeile Zeile des Tests.
 */
inline void pruefeInFunktion(const std::string& text, const std::string& erwartet, const char* datei, int zeile) {
    pruefeSatz("Flurina merkt sich folgende Schritte: '" + text + "'.", "FUNKTION Flurina{" + erwartet + "}", datei, zeile);
}

/**
 * @brief Prüft, dass ein Satz ungültig ist und der folgende Satz trotzdem geparst wird.
 * @param satz Ungültiger Satz mit Punkt.
 * @param vorlage Erwartete Vorlage oder leer, wenn die Dokumentation keine nennt.
 * @param inFunktion Satz in einen Funktionskörper setzen.
 * @param datei Testdatei.
 * @param zeile Zeile des Tests.
 */
inline void pruefeUngueltig(const std::string& satz, std::string_view vorlage, bool inFunktion, const char* datei, int zeile) {
    const std::string innen = satz + " Bus ist 7.";
    const auto lauf = parse(inFunktion ? "Flurina merkt sich folgende Schritte: '" + innen + "'." : innen);
    const std::string ist = beschreibe(lauf->programm.anweisungen);
    const std::string folge = "FEHLER | ZUWEISUNG Bus IST 7";
    vergleiche(satz, inFunktion ? "FUNKTION Flurina{" + folge + "}" : folge, ist, datei, zeile);
    if (!lauf->sammler.hatFehler()) test::fehlschlag(datei, zeile, "Satz:     " + satz + "\n      keine Fehlermeldung");
    if (!vorlage.empty() && lauf->sammler.anzahl(vorlage) == 0)
        test::fehlschlag(datei, zeile, "Satz:     " + satz + "\n      erwartete Vorlage: " + std::string(vorlage) +
                                           "\n      Meldungen:" + meldungen(*lauf));
}

/** @brief Liefert die Stelle eines Teiltexts in Datei 0. @param text Programmtext. @param teil Gesuchter Teil (erstes Vorkommen). @return Zeile und Spalte in Codepoints. */
inline quelle::Quellposition stelleVon(const std::string& text, const std::string& teil) {
    quelle::Quellposition p;
    const std::size_t ende = text.find(teil);
    for (std::size_t i = 0; i < ende && i < text.size(); ++i) {
        if (text[i] == '\n') {
            ++p.zeile;
            p.spalte = 1;
        } else if ((static_cast<unsigned char>(text[i]) & 0xC0U) != 0x80U) {
            ++p.spalte;
        }
    }
    return p;
}

/** @brief Vergleicht zwei Stellen. @param erwartet Erwartete Stelle. @param ist Stelle des Knotens. @param datei Testdatei. @param zeile Zeile des Tests. */
inline void vergleicheStelle(quelle::Quellposition erwartet, quelle::Quellposition ist, const char* datei, int zeile) {
    vergleiche("(Stelle)", std::to_string(erwartet.zeile) + ":" + std::to_string(erwartet.spalte),
               std::to_string(ist.zeile) + ":" + std::to_string(ist.spalte), datei, zeile);
}

} // namespace parsertest

/** @brief Prüft Sätze auf oberster Ebene ohne Meldungen. */
#define SATZ(text, erwartet) parsertest::pruefeSatz((text), (erwartet), __FILE__, __LINE__)
/** @brief Prüft Sätze in einem Funktionskörper ohne Meldungen. */
#define KOERPER(text, erwartet) parsertest::pruefeInFunktion((text), (erwartet), __FILE__, __LINE__)
/** @brief Prüft einen ungültigen Satz auf oberster Ebene. */
#define UNGUELTIG(text, vorlage) parsertest::pruefeUngueltig((text), (vorlage), false, __FILE__, __LINE__)
/** @brief Prüft einen ungültigen Satz in einem Funktionskörper. */
#define UNGUELTIG_IM_KOERPER(text, vorlage) parsertest::pruefeUngueltig((text), (vorlage), true, __FILE__, __LINE__)
/** @brief Prüft die Stelle eines Knotens. */
#define STELLE(erwartet, ist) parsertest::vergleicheStelle((erwartet), (ist), __FILE__, __LINE__)

#endif // PARSERHILFEN_HPP
