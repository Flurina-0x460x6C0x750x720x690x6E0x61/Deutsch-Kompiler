#ifndef SEMANTIKHILFE_HPP
#define SEMANTIKHILFE_HPP
/**
 * @file SemantikHilfe.hpp
 * @brief Gemeinsame Hilfen der Semantiktests: Analyse aus Quelltext und Prüfung der Zusagen aus Modell.hpp.
 */
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "deutsch/diagnose/DiagnoseSammler.hpp"
#include "deutsch/module/Modulaufloesung.hpp"
#include "deutsch/parser/Parser.hpp"
#include "deutsch/quelle/Quelldatei.hpp"
#include "deutsch/semantik/SemantischeAnalyse.hpp"

namespace semantiktest {

using namespace deutsch;
using semantik::MAnweisung;
using semantik::MAnweisungArt;
using semantik::MAusdruck;
using semantik::MAusdruckArt;
using semantik::MBlock;
using semantik::TypArt;
using semantik::Wertart;

/** @brief Übergebene Datei: Pfad und Inhalt. */
using Datei = std::pair<std::string, std::string>;

/** @brief Hängt den festen Endpunkt an (REQ-SEM-07). @param text Anweisungen. @return Vollständiges Hauptprogramm. */
inline std::string mitEnde(const std::string& text) { return text + "\nDas Programm endet hier.\n"; }

/** @brief Besucht einen Ausdruck und alle Kinder. @param a Ausdruck oder nullptr. @param f Besucher. */
inline void besuche(const MAusdruck* a, const std::function<void(const MAusdruck&)>& f) {
    if (a == nullptr) return;
    f(*a);
    for (const auto& k : a->kinder) besuche(k.get(), f);
}

/** @brief Besucht alle Anweisungen eines Blocks samt Unterblöcken. @param b Block. @param f Besucher. */
inline void besuche(const MBlock& b, const std::function<void(const MAnweisung&)>& f) {
    for (const auto& a : b) {
        f(*a);
        besuche(a->koerper, f);
        besuche(a->schritt, f);
        besuche(a->sonst, f);
    }
}

/** @brief Prüft die Zusagen aus Modell.hpp an einem fehlerfreien Modell. */
class Modellpruefer {
public:
    /** @brief Merkt sich das Modell. @param modell Modell. */
    explicit Modellpruefer(const semantik::Modell& modell) : m_(modell) {}

    /** @brief Prüft das ganze Modell. @return Verletzte Zusagen, je eine Zeile; leer, wenn alles stimmt. */
    std::string pruefe() {
        std::vector<int> besitzer(m_.variablen.size(), 0);
        for (const auto& v : m_.variablen) {
            verlange(v.typ.art == TypArt::EINZELWERT || v.typ.art == TypArt::LISTE || v.typ.art == TypArt::ARRAY ||
                         v.typ.art == TypArt::STRUKTUR,
                     "Variable " + v.name + " hat keinen endgültigen Typ");
        }
        for (auto id : m_.globale) {
            if (!gueltig(id)) continue;
            verlange(m_.variablen[id].istGlobal, "globale Variable ohne istGlobal: " + m_.variablen[id].name);
            ++besitzer[id];
        }
        for (const auto& f : m_.funktionen) zaehle(f, besitzer);
        zaehle(m_.hauptprogramm, besitzer);
        for (std::size_t i = 0; i < besitzer.size(); ++i) {
            verlange(besitzer[i] == 1, "Variable " + m_.variablen[i].name + " gehört nicht zu genau einem Bereich");
        }
        for (const auto& f : m_.funktionen) pruefeFunktion(f);
        verlange(m_.hauptprogramm.parameter.empty(), "Hauptprogramm mit Parametern");
        verlange(m_.hauptprogramm.rueckgabe.art == TypArt::KEIN, "Hauptprogramm ist nicht void");
        pruefeFunktion(m_.hauptprogramm);
        return bericht_;
    }

private:
    const semantik::Modell& m_;
    const semantik::Funktion* f_ = nullptr;
    std::string bericht_;

    /** @brief Vermerkt eine verletzte Zusage. @param ok Bedingung. @param text Beschreibung. @return ok. */
    bool verlange(bool ok, const std::string& text) {
        if (!ok) bericht_ += "Modell: " + text + "\n";
        return ok;
    }
    /** @brief Prüft eine Variablennummer. @param id Nummer. @return true, wenn sie existiert. */
    bool gueltig(semantik::VariableId id) { return verlange(id < m_.variablen.size(), "ungültige VariableId"); }
    /** @brief Zählt die Variablen einer Funktion. @param f Funktion. @param besitzer Zähler je Variable. */
    void zaehle(const semantik::Funktion& f, std::vector<int>& besitzer) {
        for (const auto* liste : {&f.parameter, &f.lokale}) {
            for (auto id : *liste) {
                if (!gueltig(id)) continue;
                verlange(!m_.variablen[id].istGlobal, "lokale Variable mit istGlobal: " + m_.variablen[id].name);
                ++besitzer[id];
            }
        }
    }
    /** @brief Prüft auf einen Einzelwert einer Art. @param a Ausdruck. @param art Wertart. @return true bei Übereinstimmung. */
    static bool ist(const MAusdruck& a, Wertart art) { return a.typ == semantik::einzelwert(art); }
    /** @brief Prüft, ob eine Variable in der laufenden Funktion erreichbar ist. @param id Nummer. @return true, wenn ja. */
    bool sichtbar(semantik::VariableId id) const {
        const auto in = [id](const std::vector<semantik::VariableId>& v) { return std::find(v.begin(), v.end(), id) != v.end(); };
        return m_.variablen[id].istGlobal || in(f_->parameter) || in(f_->lokale);
    }
    /** @brief Prüft Körper und Rückgabetyp einer Funktion. @param f Funktion. */
    void pruefeFunktion(const semantik::Funktion& f) {
        f_ = &f;
        verlange(f.rueckgabe.art != TypArt::UNBEKANNT && f.rueckgabe.art != TypArt::FEHLER && f.rueckgabe.art != TypArt::WAHRHEIT,
                 "Rückgabetyp von " + f.name);
        block(f.koerper, false);
    }
    /** @brief Prüft einen Block. @param b Block. @param schleife true innerhalb einer Schleife. */
    void block(const MBlock& b, bool schleife) {
        for (const auto& a : b) {
            if (verlange(a != nullptr, "leere Anweisung")) anweisung(*a, schleife);
        }
    }
    /** @brief Prüft eine Anweisung. @param a Anweisung. @param schleife true innerhalb einer Schleife. */
    void anweisung(const MAnweisung& a, bool schleife) {
        ausdruck(a.ziel.get());
        ausdruck(a.wert.get());
        ausdruck(a.anzeige.get());
        const auto zielIstListe = [&] {
            return verlange(a.ziel && a.ziel->art == MAusdruckArt::VARIABLE && a.ziel->typ.art == TypArt::LISTE, "Ziel ist keine Liste");
        };
        switch (a.art) {
        case MAnweisungArt::ANLEGEN:
            if (gueltig(a.variable)) verlange(sichtbar(a.variable), "ANLEGEN einer fremden Variable");
            break;
        case MAnweisungArt::ZUWEISEN:
            if (verlange(a.ziel && a.wert, "ZUWEISEN unvollständig")) {
                lwert(*a.ziel);
                verlange(a.ziel->typ == a.wert->typ, "ZUWEISEN mit verschiedenen Typen: " + semantik::typname(a.ziel->typ) + " und " +
                                                         semantik::typname(a.wert->typ));
            }
            break;
        case MAnweisungArt::REFERENZ:
            if (gueltig(a.variable)) verlange(m_.variablen[a.variable].typ.art == TypArt::LISTE, "REFERENZ auf eine Variable ohne Listentyp");
            verlange(a.wert && a.wert->art == MAusdruckArt::VARIABLE && a.wert->typ.art == TypArt::LISTE, "REFERENZ ohne Listenvariable");
            break;
        case MAnweisungArt::AUSGEBEN:
            verlange(a.wert && a.wert->typ.art == TypArt::EINZELWERT, "AUSGEBEN ohne Einzelwert");
            break;
        case MAnweisungArt::EINGEBEN:
            if (verlange(a.ziel != nullptr, "EINGEBEN ohne Ziel")) lwert(*a.ziel);
            break;
        case MAnweisungArt::LISTE_ANHAENGEN:
            if (zielIstListe()) verlange(a.wert && (a.wert->typ.art == TypArt::LISTE || ist(*a.wert, a.ziel->typ.element)),
                                          "LISTE_ANHAENGEN mit falschem Typ");
            break;
        case MAnweisungArt::LISTE_ENTFERNE_WERT:
            zielIstListe();
            verlange(a.wert && a.anzeige && ist(*a.anzeige, Wertart::TEXT), "LISTE_ENTFERNE_WERT unvollständig");
            break;
        case MAnweisungArt::LISTE_ENTFERNE_POSITION:
            zielIstListe();
            verlange(a.wert && ist(*a.wert, Wertart::GANZZAHL), "LISTE_ENTFERNE_POSITION ohne int");
            break;
        case MAnweisungArt::LISTE_ENTFERNE_LETZTES:
        case MAnweisungArt::LISTE_LEEREN: zielIstListe(); break;
        case MAnweisungArt::DATEI_SCHREIBEN:
            verlange(a.wert && ist(*a.wert, Wertart::TEXT) && a.anzeige && ist(*a.anzeige, Wertart::TEXT), "DATEI_SCHREIBEN ohne str");
            break;
        case MAnweisungArt::AUSWERTEN: verlange(a.wert != nullptr, "AUSWERTEN ohne Wert"); break;
        case MAnweisungArt::WENN:
        case MAnweisungArt::SCHLEIFE:
            verlange(a.wert && a.wert->typ.art == TypArt::WAHRHEIT, "Bedingung ist keine WAHRHEIT");
            break;
        case MAnweisungArt::WEITER:
        case MAnweisungArt::ABBRUCH: verlange(schleife, "Schleifensteuerung außerhalb einer Schleife"); break;
        case MAnweisungArt::RUECKGABE:
            if (f_->rueckgabe.art == TypArt::KEIN) verlange(a.wert == nullptr, "RUECKGABE mit Wert bei void");
            else verlange(a.wert && a.wert->typ == f_->rueckgabe, "RUECKGABE mit falschem Typ in " + f_->name);
            break;
        case MAnweisungArt::PROGRAMMENDE:
        case MAnweisungArt::LAUFZEITFEHLER: break;
        }
        const bool innen = schleife || a.art == MAnweisungArt::SCHLEIFE;
        block(a.koerper, innen);
        block(a.sonst, innen);
        block(a.schritt, innen);
    }
    /** @brief Prüft auf ein zulässiges Ziel. @param a Ausdruck. */
    void lwert(const MAusdruck& a) {
        verlange(a.art == MAusdruckArt::VARIABLE || a.art == MAusdruckArt::FELD || a.art == MAusdruckArt::LISTENELEMENT ||
                     a.art == MAusdruckArt::ARRAYELEMENT,
                 "Ziel ist weder Variable noch Element");
    }
    /** @brief Prüft einen Ausdruck samt Kindern. @param z Ausdruck oder nullptr. */
    void ausdruck(const MAusdruck* z) {
        if (z == nullptr) return;
        const MAusdruck& a = *z;
        for (const auto& k : a.kinder) {
            if (!verlange(k != nullptr, "leerer Operand")) return;
            ausdruck(k.get());
        }
        verlange(a.typ.art != TypArt::UNBEKANNT && a.typ.art != TypArt::FEHLER, "Ausdruck ohne endgültigen Typ");
        const std::size_t n = a.kinder.size();
        const auto kind = [&](std::size_t i) -> const MAusdruck& { return *a.kinder[i]; };
        const auto zugriff = [&](TypArt art) {
            return kind(0).art == MAusdruckArt::VARIABLE && kind(0).typ.art == art;
        };
        switch (a.art) {
        case MAusdruckArt::KONSTANTE: verlange(a.typ.art == TypArt::EINZELWERT && n == 0, "KONSTANTE"); break;
        case MAusdruckArt::VARIABLE:
            if (gueltig(a.variable)) {
                verlange(a.typ == m_.variablen[a.variable].typ, "VARIABLE mit falschem Typ: " + m_.variablen[a.variable].name);
                verlange(sichtbar(a.variable), "VARIABLE einer fremden Funktion: " + m_.variablen[a.variable].name);
            }
            break;
        case MAusdruckArt::FELD:
            if (verlange(n == 1 && zugriff(TypArt::STRUKTUR), "FELD ohne Strukturvariable") && kind(0).typ.struktur != nullptr) {
                const auto& felder = kind(0).typ.struktur->felder;
                if (verlange(a.index < felder.size(), "FELD außerhalb")) verlange(ist(a, felder[a.index].art), "FELD mit falschem Typ");
            }
            break;
        case MAusdruckArt::LISTENELEMENT:
            if (verlange(n == 2 && zugriff(TypArt::LISTE), "LISTENELEMENT ohne Liste"))
                verlange(ist(kind(1), Wertart::GANZZAHL) && ist(a, kind(0).typ.element), "LISTENELEMENT mit falschem Typ");
            break;
        case MAusdruckArt::ARRAYELEMENT:
            if (verlange(n >= 2 && zugriff(TypArt::ARRAY), "ARRAYELEMENT ohne Array")) {
                verlange(n == (kind(0).typ.zeilen > 0 ? 3U : 2U), "ARRAYELEMENT mit falscher Dimension");
                verlange(ist(kind(1), Wertart::GANZZAHL) && ist(a, kind(0).typ.element), "ARRAYELEMENT mit falschem Typ");
                if (n == 3) verlange(ist(kind(2), Wertart::GANZZAHL), "ARRAYELEMENT: Zeile ist kein int");
            }
            break;
        case MAusdruckArt::UMWANDLUNG:
            if (verlange(n == 1 && a.typ.art == TypArt::EINZELWERT, "UMWANDLUNG")) {
                const TypArt von = kind(0).typ.art;
                verlange(von == TypArt::EINZELWERT || ((von == TypArt::LISTE || von == TypArt::ARRAY) && ist(a, Wertart::TEXT)),
                         "UMWANDLUNG aus einem unzulässigen Typ");
            }
            break;
        case MAusdruckArt::RECHNUNG:
            verlange(n == 2 && a.typ.art == TypArt::EINZELWERT && kind(0).typ.art == TypArt::EINZELWERT &&
                         kind(1).typ.art == TypArt::EINZELWERT,
                     "RECHNUNG");
            break;
        case MAusdruckArt::VERKETTUNG:
            verlange(n >= 1 && ist(a, Wertart::TEXT) &&
                         std::all_of(a.kinder.begin(), a.kinder.end(), [](const auto& k) { return ist(*k, Wertart::TEXT); }),
                     "VERKETTUNG mit anderen Typen als str");
            break;
        case MAusdruckArt::NEGATION: verlange(n == 1 && semantik::istZahl(kind(0).typ), "NEGATION ohne Zahl"); break;
        case MAusdruckArt::VERGLEICH:
            verlange(n == 2 && a.typ.art == TypArt::WAHRHEIT && kind(0).typ.art == TypArt::EINZELWERT &&
                         kind(1).typ.art == TypArt::EINZELWERT,
                     "VERGLEICH");
            break;
        case MAusdruckArt::TEXTGLEICH:
        case MAusdruckArt::LAENGENVERGLEICH:
            verlange(n == 2 && a.typ.art == TypArt::WAHRHEIT && ist(kind(0), Wertart::TEXT) && ist(kind(1), Wertart::TEXT),
                     "Textvergleich ohne str");
            break;
        case MAusdruckArt::UND:
        case MAusdruckArt::ODER:
            verlange(n == 2 && a.typ.art == TypArt::WAHRHEIT && kind(0).typ.art == TypArt::WAHRHEIT && kind(1).typ.art == TypArt::WAHRHEIT,
                     "UND/ODER");
            break;
        case MAusdruckArt::NICHT: verlange(n == 1 && a.typ.art == TypArt::WAHRHEIT && kind(0).typ.art == TypArt::WAHRHEIT, "NICHT"); break;
        case MAusdruckArt::WAHR: verlange(a.typ.art == TypArt::WAHRHEIT, "WAHR"); break;
        case MAusdruckArt::AUFRUF:
            if (verlange(a.funktion < m_.funktionen.size(), "ungültige FunktionId")) {
                const auto& f = m_.funktionen[a.funktion];
                verlange(a.typ == f.rueckgabe, "AUFRUF mit falschem Rückgabetyp: " + f.name);
                if (!verlange(n == f.parameter.size(), "AUFRUF mit falscher Anzahl: " + f.name)) break;
                for (std::size_t i = 0; i < n; ++i) {
                    if (!gueltig(f.parameter[i])) continue;
                    const auto& p = m_.variablen[f.parameter[i]];
                    verlange(kind(i).typ == p.typ, "Argument mit falschem Typ für " + p.name);
                    if (p.istReferenz) verlange(kind(i).art == MAusdruckArt::VARIABLE, "Referenzargument ist keine VARIABLE");
                }
            }
            break;
        case MAusdruckArt::LISTE:
            if (verlange(a.typ.art == TypArt::LISTE, "LISTE ohne Listentyp"))
                verlange(std::all_of(a.kinder.begin(), a.kinder.end(), [&](const auto& k) { return ist(*k, a.typ.element); }),
                         "LISTE mit Werten anderer Art");
            break;
        case MAusdruckArt::LISTENSUCHE:
            verlange(n == 3 && kind(0).typ.art == TypArt::LISTE && ist(kind(2), Wertart::TEXT), "LISTENSUCHE");
            break;
        case MAusdruckArt::ARRAYSUCHE:
            verlange(n == 3 && kind(0).typ.art == TypArt::ARRAY && ist(kind(2), Wertart::TEXT), "ARRAYSUCHE");
            break;
        case MAusdruckArt::LISTENAUSWAHL:
            verlange(n == 1 && kind(0).typ.art == TypArt::LISTE && ist(a, kind(0).typ.element), "LISTENAUSWAHL");
            break;
        case MAusdruckArt::ZUFALL_GANZZAHL:
            verlange(n == 2 && ist(kind(0), Wertart::GANZZAHL) && ist(kind(1), Wertart::GANZZAHL), "ZUFALL_GANZZAHL");
            break;
        case MAusdruckArt::ZUFALL_KOMMAZAHL:
            verlange(n == 2 && ist(kind(0), Wertart::TEXT) && ist(kind(1), Wertart::TEXT), "ZUFALL_KOMMAZAHL");
            break;
        case MAusdruckArt::DATEIINHALT: verlange(n == 1 && ist(kind(0), Wertart::TEXT), "DATEIINHALT"); break;
        }
    }
};

/** @brief Parst Quelltexte, löst die Module auf und analysiert sie. */
class Analyse {
public:
    /** @brief Analysiert mehrere Dateien. @param dateien Dateien; die erste ist das Hauptprogramm. */
    explicit Analyse(const std::vector<Datei>& dateien) : sammler(quellen) {
        for (const auto& [pfad, inhalt] : dateien) {
            const auto id = quellen.fuegeHinzu(pfad, inhalt);
            module::UebergebeneDatei d;
            d.pfad = pfad;
            d.programm = parser::parseDatei(quellen.datei(id), sammler);
            uebergeben_.push_back(std::move(d));
        }
        graph = module::loeseAuf(uebergeben_, quellen, sammler);
        modell = semantik::analysiere(graph, quellen, sammler);
    }
    /** @brief Analysiert ein einzelnes Programm; der feste Endpunkt wird angehängt. @param text Anweisungen. */
    explicit Analyse(const std::string& text) : Analyse(std::vector<Datei>{{"Test.deu", mitEnde(text)}}) {}
    Analyse(const Analyse&) = delete;
    Analyse& operator=(const Analyse&) = delete;

    /** @brief Liefert alle Meldungstexte. @return Texte, je eine Zeile; leer ohne Meldung. */
    std::string meldungen() const {
        std::string t;
        for (const auto& d : sammler.alle()) t += d.text + "\n";
        return t;
    }
    /** @brief Sammelt Fehler und, wenn es keine gibt, verletzte Zusagen des Modells. @return Leer bei einem gültigen Programm. */
    std::string maengel() const {
        std::string t;
        for (const auto& d : sammler.alle()) {
            if (d.schwere == diagnose::Schwere::FEHLER) t += d.text + "\n";
        }
        if (!t.empty()) return t;
        return modell ? Modellpruefer(*modell).pruefe() : "Modell ist nullptr";
    }
    /** @brief Liefert die Zeilen aller Meldungen einer Vorlage. @param vorlage Makro. @return Zeilen, durch Kommas getrennt. */
    std::string zeilen(std::string_view vorlage) const {
        std::string t;
        for (const auto& d : sammler.alle()) {
            if (d.vorlage != vorlage) continue;
            if (!t.empty()) t += ",";
            t += d.stelle ? std::to_string(d.stelle->zeile) : "ohne";
        }
        return t;
    }
    /** @brief Liefert die Texte aller Meldungen einer Vorlage. @param vorlage Makro. @return Texte, je eine Zeile. */
    std::string texte(std::string_view vorlage) const {
        std::string t;
        for (const auto& d : sammler.alle()) {
            if (d.vorlage == vorlage) t += d.text + "\n";
        }
        return t;
    }
    /** @brief Liefert die Zeilen aller Fehler, sortiert und ohne Wiederholung. @return Zeilen, durch Kommas getrennt. */
    std::string fehlerzeilen() const {
        std::vector<std::string> z;
        for (const auto& d : sammler.alle()) {
            if (d.schwere != diagnose::Schwere::FEHLER) continue;
            const std::string n = d.stelle ? std::to_string(d.stelle->zeile) : "ohne";
            if (std::find(z.begin(), z.end(), n) == z.end()) z.push_back(n);
        }
        std::sort(z.begin(), z.end());
        std::string t;
        for (const auto& n : z) t += (t.empty() ? "" : ",") + n;
        return t;
    }
    /** @brief Sucht eine Variable. @param name Name. @return Variable oder nullptr, wenn es sie nicht genau einmal gibt. */
    const semantik::Variable* variable(const std::string& name) const {
        const semantik::Variable* gefunden = nullptr;
        for (const auto& v : modell->variablen) {
            if (v.name != name) continue;
            if (gefunden != nullptr) return nullptr;
            gefunden = &v;
        }
        return gefunden;
    }
    /** @brief Zählt Variablen mit einem Namen. @param name Name. @return Anzahl. */
    std::size_t anzahlVariablen(const std::string& name) const {
        return static_cast<std::size_t>(std::count_if(modell->variablen.begin(), modell->variablen.end(),
                                                      [&](const auto& v) { return v.name == name; }));
    }
    /** @brief Stellt den Typ einer Variable dar. @param name Name. @return Typname, Arrays wie "array<str>[3][3]"; "fehlt" ohne eindeutige Variable. */
    std::string typ(const std::string& name) const {
        const auto* v = variable(name);
        if (v == nullptr) return "fehlt";
        if (v->typ.art != TypArt::ARRAY) return semantik::typname(v->typ);
        std::string t = "array<" + semantik::typname(semantik::einzelwert(v->typ.element)) + ">";
        if (v->typ.zeilen > 0) t += "[" + std::to_string(v->typ.zeilen) + "]";
        return t + "[" + std::to_string(v->typ.felder) + "]";
    }
    /** @brief Sucht eine Funktion. @param name Name. @param parameter Anzahl der Parameter. @return Funktion oder nullptr. */
    const semantik::Funktion* funktion(const std::string& name, std::size_t parameter) const {
        for (const auto& f : modell->funktionen) {
            if (f.name == name && f.parameter.size() == parameter) return &f;
        }
        return nullptr;
    }
    /** @brief Stellt Parameter und Rückgabetyp dar. @param name Name. @param parameter Anzahl. @return Text wie "(A:int) -> void". */
    std::string signatur(const std::string& name, std::size_t parameter) const {
        const auto* f = funktion(name, parameter);
        if (f == nullptr) return "fehlt";
        std::string t = "(";
        for (auto id : f->parameter) {
            const auto& v = modell->variablen[id];
            t += (t.size() > 1 ? ", " : "") + v.name + ":" + semantik::typname(v.typ) + (v.istReferenz ? "&" : "");
        }
        return t + ") -> " + semantik::typname(f->rueckgabe);
    }
    /** @brief Zählt Anweisungen des Hauptprogramms. @param art Art. @return Anzahl. */
    std::size_t anweisungen(MAnweisungArt art) const {
        std::size_t n = 0;
        besuche(modell->hauptprogramm.koerper, [&](const MAnweisung& a) { n += a.art == art ? 1U : 0U; });
        return n;
    }
    /** @brief Zählt Ausdrücke des Hauptprogramms. @param art Art. @return Anzahl. */
    std::size_t ausdruecke(MAusdruckArt art) const {
        std::size_t n = 0;
        const auto zaehle = [&](const MAusdruck& x) { n += x.art == art ? 1U : 0U; };
        besuche(modell->hauptprogramm.koerper, [&](const MAnweisung& a) {
            besuche(a.ziel.get(), zaehle);
            besuche(a.wert.get(), zaehle);
            besuche(a.anzeige.get(), zaehle);
        });
        return n;
    }

private:
    std::vector<module::UebergebeneDatei> uebergeben_;

public:
    quelle::Quellverwaltung quellen;              ///< Quelldateien.
    diagnose::DiagnoseSammler sammler;            ///< Alle Meldungen.
    module::Modulgraph graph;                     ///< Module.
    std::unique_ptr<semantik::Modell> modell;     ///< Ergebnis.
};

} // namespace semantiktest

/** @brief Verlangt ein Programm ohne Fehler, dessen Modell alle Zusagen aus Modell.hpp einhält. */
#define GUELTIG(a) PRUEFE_GLEICH(std::string(), (a).maengel())
/** @brief Verlangt ein Programm ohne jede Meldung. */
#define OHNE_MELDUNG(a) PRUEFE_GLEICH(std::string(), (a).meldungen())
/** @brief Vergleicht einen Text mit einem erwarteten Literal. */
#define TEXT_GLEICH(erwartet, ...) PRUEFE_GLEICH(std::string(erwartet), (__VA_ARGS__))

#endif // SEMANTIKHILFE_HPP
