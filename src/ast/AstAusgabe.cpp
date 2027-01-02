/**
 * @file AstAusgabe.cpp
 * @brief Textdarstellung des AST für Tests.
 *
 * Aufbau einer Zeile: Art der Anweisung, dann "Schlüssel=Wert" in fester Reihenfolge.
 * Leere Angaben und nicht gesetzte Schalter fehlen, damit die Zeilen kurz bleiben.
 */
#include "deutsch/ast/AstAusgabe.hpp"

#include <string_view>

namespace deutsch::ast {
namespace {

/** @brief Liefert das Zeichen einer Operation. @param op Operation. @return "+", "-", "*" oder "/". */
std::string zeichen(Rechenart op) {
    switch (op) {
    case Rechenart::SUMME: return "+";
    case Rechenart::DIFFERENZ: return "-";
    case Rechenart::PRODUKT: return "*";
    case Rechenart::QUOTIENT: break;
    }
    return "/";
}

/** @brief Setzt einen Text in Anführungszeichen und schützt Sonderzeichen. @param text Text. @return Darstellung in einer Zeile. */
std::string geschuetzt(std::string_view text) {
    std::string aus;
    for (const char z : text) {
        if (z == '\n') {
            aus += "\\n";
        } else {
            // Klammern werden geschützt, damit sich feste Klammern von Platzhaltern unterscheiden.
            aus += std::string_view("\"\\<>").find(z) == std::string_view::npos ? std::string(1, z) : std::string{'\\', z};
        }
    }
    return aus;
}

/** @brief Stellt einen Ausdruck dar, der fehlen darf. @param a Ausdruck oder nullptr. @return Text; "-" bei nullptr. */
std::string oderStrich(const Ausdruck* a) { return a == nullptr ? "-" : alsText(*a); }

/** @brief Stellt eine Folge von Ausdrücken dar. @param liste Ausdrücke. @return "[a, b]". */
std::string alsListe(const std::vector<AusdruckPtr>& liste) {
    std::string aus = "[";
    for (const AusdruckPtr& a : liste) {
        aus += (aus.size() > 1 ? ", " : "") + oderStrich(a.get());
    }
    return aus + "]";
}

/** @brief Stellt ein Subjekt dar. @param s Subjekt. @return Text, z. B. "Anna" oder "{Anna, Paula}". */
std::string alsText(const Subjekt& s) {
    switch (s.art) {
    case SubjektArt::NAME: return s.namen.empty() ? "-" : s.namen.front().text;
    case SubjektArt::PRONOMEN: return "<Pronomen>";
    case SubjektArt::DIE_ZWEI: return "<die zwei>";
    case SubjektArt::BEIDE: return "<beide>";
    case SubjektArt::ELEMENT: return oderStrich(s.element.get());
    case SubjektArt::MEHRERE: break;
    }
    std::string aus = "{";
    for (const Name& n : s.namen) {
        aus += (aus.size() > 1 ? ", " : "") + n.text;
    }
    return aus + "}";
}

/** @brief Liefert den Namen einer Verbgruppe. @param v Verbgruppe. @return Name. */
std::string_view alsText(Verbgruppe v) {
    switch (v) {
    case Verbgruppe::IST: return "IST";
    case Verbgruppe::HEISST: return "HEISST";
    case Verbgruppe::HAT_DEN_WERT: return "HAT_DEN_WERT";
    case Verbgruppe::HAT_MENGE: break;
    }
    return "HAT_MENGE";
}

/** @brief Schreibt Anweisungen mit Einrückung. */
class Schreiber {
public:
    /** @brief Schreibt alle Anweisungen eines Blocks. @param block Anweisungen. @param tiefe Einrückungstiefe. */
    void schreibe(const Anweisungen& block, std::size_t tiefe) {
        for (const AnweisungPtr& a : block) {
            schreibe(*a, tiefe);
        }
    }

    /** @brief Liefert den Text. @return Alle Zeilen. */
    std::string text() && { return std::move(text_); }

private:
    /** @brief Beginnt eine Zeile. @param tiefe Einrückungstiefe. @param wort Erstes Wort. */
    void zeile(std::size_t tiefe, std::string_view wort) {
        if (!text_.empty()) {
            text_ += '\n';
        }
        text_.append(2 * tiefe, ' ').append(wort);
    }

    /** @brief Hängt eine Angabe an. @param schluessel Schlüssel. @param wert Wert; leer = weglassen. */
    void angabe(std::string_view schluessel, std::string_view wert) {
        if (!wert.empty()) {
            text_.append(" ").append(schluessel).append("=").append(wert);
        }
    }

    /** @brief Hängt einen Schalter an. @param schluessel Name. @param an Zustand; false = weglassen. */
    void schalter(std::string_view schluessel, bool an) {
        if (an) {
            text_.append(" ").append(schluessel);
        }
    }

    /** @brief Hängt einen Ausdruck an. @param schluessel Schlüssel. @param a Ausdruck; nullptr = weglassen. */
    void angabe(std::string_view schluessel, const Ausdruck* a) {
        if (a != nullptr) {
            angabe(schluessel, ast::alsText(*a));
        }
    }

    /** @brief Hängt eine Operation an. @param op Operation oder leer. */
    void angabe(const std::optional<Rechenart>& op) { angabe("op", op ? zeichen(*op) : std::string()); }

    /** @brief Schreibt eine Anweisung samt Kindern. @param a Anweisung. @param tiefe Einrückungstiefe. */
    void schreibe(const Anweisung& a, std::size_t tiefe);
    /** @brief Schreibt Angaben zu Zuweisungen, Strukturen und Arrays. @param a Anweisung. @param tiefe Einrückungstiefe. @return false, wenn die Art nicht dazugehört. */
    bool schreibeZuweisung(const Anweisung& a, std::size_t tiefe);
    /** @brief Schreibt Angaben zu Berechnungen, Ausgaben und Dialog. @param a Anweisung. @param tiefe Einrückungstiefe. @return false, wenn die Art nicht dazugehört. */
    bool schreibeRechnungUndDialog(const Anweisung& a, std::size_t tiefe);
    /** @brief Schreibt Angaben zu Kontrollstrukturen und Funktionen. @param a Anweisung. @param tiefe Einrückungstiefe. @return false, wenn die Art nicht dazugehört. */
    bool schreibeAblauf(const Anweisung& a, std::size_t tiefe);
    /** @brief Schreibt Angaben zu Listen, Bewegung und Dateien. @param a Anweisung. @param tiefe Einrückungstiefe. */
    void schreibeListen(const Anweisung& a, std::size_t tiefe);

    std::string text_;
};

/** @brief Schreibt Angaben zu Zuweisungen, Strukturen und Arrays. @param a Anweisung. @param tiefe Einrückungstiefe. @return false, wenn die Art nicht dazugehört. */
bool Schreiber::schreibeZuweisung(const Anweisung& a, std::size_t tiefe) {
    switch (a.art) {
    case AnweisungsArt::MODUL_IMPORT:
        zeile(tiefe, "MODUL_IMPORT");
        angabe("modul", als<ModulImport>(a).modul.text);
        return true;
    case AnweisungsArt::DEKLARATION: {
        const auto& d = als<Deklaration>(a);
        zeile(tiefe, "DEKLARATION");
        angabe("ziel", alsText(d.ziel));
        angabe("typ", d.typ == Deklarationstyp::TEXT ? "TEXT" : d.typ == Deklarationstyp::ZAHL ? "ZAHL" : "GLEITKOMMAZAHL");
        return true;
    }
    case AnweisungsArt::ZUWEISUNG: {
        const auto& z = als<Zuweisung>(a);
        zeile(tiefe, "ZUWEISUNG");
        angabe("ziel", alsText(z.ziel));
        angabe("verb", alsText(z.verb));
        angabe("wert", z.wert.get());
        angabe("einheit", z.einheit);
        angabe("nomen", z.nomen);
        schalter("feldaenderung", z.istFeldaenderung);
        for (const Zuweisung::Folge& f : z.folgen) {
            angabe("folge", zeichen(f.op) + oderStrich(f.operand.get()));
        }
        return true;
    }
    case AnweisungsArt::LISTENBILDUNG: {
        const auto& l = als<Listenbildung>(a);
        zeile(tiefe, "LISTENBILDUNG");
        angabe("ziel", l.ziel.text);
        angabe("elemente", alsListe(l.elemente));
        return true;
    }
    case AnweisungsArt::STRUKTUR_DEFINITION: {
        const auto& s = als<StrukturDefinition>(a);
        zeile(tiefe, "STRUKTUR_DEFINITION");
        angabe("name", s.name.text);
        for (const Name& f : s.felder) {
            angabe("feld", f.text);
        }
        return true;
    }
    case AnweisungsArt::STRUKTUR_INSTANZ: {
        const auto& s = als<StrukturInstanz>(a);
        zeile(tiefe, "STRUKTUR_INSTANZ");
        angabe("variable", s.subjekt ? alsText(*s.subjekt) : s.variable.text);
        angabe("struktur", s.struktur.text);
        for (const FeldInit& f : s.felder) {
            zeile(tiefe + 1, "FELD");
            angabe("feld", f.feld.text);
            angabe("verb", alsText(f.verb));
            angabe("wert", f.wert.get());
            angabe("einheit", f.einheit);
        }
        return true;
    }
    case AnweisungsArt::ARRAY_DEFINITION: {
        const auto& d = als<ArrayDefinition>(a);
        zeile(tiefe, "ARRAY_DEFINITION");
        angabe("name", d.name.text);
        angabe("zeilen", d.zeilen.get());
        angabe("felder", d.felder.get());
        static constexpr std::string_view ARTEN[] = {"", "TEXT", "KOMMAZAHL", "GANZZAHL"};
        angabe("elementart", ARTEN[static_cast<std::size_t>(d.elementart)]);
        return true;
    }
    case AnweisungsArt::WERT_LESEN: {
        const auto& w = als<WertLesen>(a);
        zeile(tiefe, "WERT_LESEN");
        angabe("ziel", alsText(w.ziel));
        angabe("quelle", w.quelle.get());
        return true;
    }
    default:
        return false;
    }
}

/** @brief Schreibt Angaben zu Berechnungen, Ausgaben und Dialog. @param a Anweisung. @param tiefe Einrückungstiefe. @return false, wenn die Art nicht dazugehört. */
bool Schreiber::schreibeRechnungUndDialog(const Anweisung& a, std::size_t tiefe) {
    switch (a.art) {
    case AnweisungsArt::BERECHNUNG: {
        const auto& r = als<Berechnung>(a);
        zeile(tiefe, "BERECHNUNG");
        angabe("ziel", alsText(r.ziel));
        angabe(r.op);
        schalter("eigenerWert", r.eigenerWert);
        angabe("operanden", alsListe(r.operanden));
        return true;
    }
    case AnweisungsArt::WERTE_RECHNUNG: {
        const auto& r = als<WerteRechnung>(a);
        zeile(tiefe, "WERTE_RECHNUNG");
        angabe("ziel", alsText(r.ziel));
        angabe(r.op);
        schalter("alsTexte", r.alsTexte);
        angabe("anzahl", r.anzahl.value_or(""));
        angabe("davor", r.davor.empty() ? std::string() : alsListe(r.davor));
        angabe("danach", r.danach.empty() ? std::string() : alsListe(r.danach));
        return true;
    }
    case AnweisungsArt::DURCH_ERGEBNIS: {
        const auto& d = als<DurchErgebnis>(a);
        zeile(tiefe, "DURCH_ERGEBNIS");
        angabe("ziel", alsText(d.ziel));
        angabe("dividend", d.dividend.get());
        angabe(d.op);
        return true;
    }
    case AnweisungsArt::ERGEBNIS_SAGEN:
        zeile(tiefe, "ERGEBNIS_SAGEN");
        angabe("ziel", alsText(als<ErgebnisSagen>(a).ziel));
        return true;
    case AnweisungsArt::ZUFALLSZAHL: {
        const auto& z = als<Zufallszahl>(a);
        zeile(tiefe, "ZUFALLSZAHL");
        angabe("ziel", alsText(z.ziel));
        angabe("von", z.von.get());
        angabe("bis", z.bis.get());
        return true;
    }
    case AnweisungsArt::AUSGABE: {
        const auto& s = als<Ausgabe>(a);
        zeile(tiefe, "AUSGABE");
        angabe("subjekt", alsText(s.subjekt));
        angabe("modus", s.modus == Ausgabemodus::NORMAL ? "NORMAL" : s.modus == Ausgabemodus::GROSS ? "GROSS" : "KLEIN");
        angabe("inhalt", s.inhalt.get());
        angabe("bedingung", s.bedingung ? ast::alsText(*s.bedingung) : std::string());
        return true;
    }
    case AnweisungsArt::EINGABE: {
        const auto& e = als<Eingabe>(a);
        zeile(tiefe, "EINGABE");
        angabe("ziel", alsText(e.ziel));
        schalter("zahlenabfrage", e.zahlenabfrage);
        angabe("nomen", e.nomen);
        angabe("aufforderung", e.aufforderung.get());
        return true;
    }
    case AnweisungsArt::FRAGE: {
        const auto& f = als<Frage>(a);
        zeile(tiefe, "FRAGE");
        angabe("frager", alsText(f.frager));
        angabe("gefragter", alsText(f.gefragter));
        angabe("text", f.text.get());
        return true;
    }
    case AnweisungsArt::ANTWORT: {
        const auto& w = als<Antwort>(a);
        zeile(tiefe, "ANTWORT");
        angabe("antwortender", alsText(w.antwortender));
        angabe("rechner", w.rechnetAus ? alsText(w.rechner) : std::string());
        schalter("merktErgebnis", w.merktErgebnis);
        angabe("text", w.text.get());
        return true;
    }
    default:
        return false;
    }
}

/** @brief Schreibt Angaben zu Kontrollstrukturen und Funktionen. @param a Anweisung. @param tiefe Einrückungstiefe. @return false, wenn die Art nicht dazugehört. */
bool Schreiber::schreibeAblauf(const Anweisung& a, std::size_t tiefe) {
    switch (a.art) {
    case AnweisungsArt::WENN:
        zeile(tiefe, "WENN");
        for (const Zweig& z : als<Wenn>(a).zweige) {
            zeile(tiefe + 1, "ZWEIG");
            angabe("bedingung", z.bedingung ? ast::alsText(*z.bedingung) : "sonst");
            schreibe(z.koerper, tiefe + 2);
        }
        return true;
    case AnweisungsArt::SCHLEIFE: {
        const auto& s = als<Schleife>(a);
        zeile(tiefe, "SCHLEIFE");
        angabe("art", s.kopfgeprueft ? "while" : "do-while");
        if (s.bis) {
            angabe("bis", s.laufvariable.text);
            angabe("grenze", s.grenze.get());
        } else {
            angabe("bedingung", s.bedingung ? ast::alsText(*s.bedingung) : std::string());
        }
        schreibe(s.koerper, tiefe + 1);
        return true;
    }
    case AnweisungsArt::SCHLEIFENSTEUERUNG:
        zeile(tiefe, "SCHLEIFENSTEUERUNG");
        angabe("art", als<Schleifensteuerung>(a).abbruch ? "break" : "continue");
        return true;
    case AnweisungsArt::FUNKTIONSDEFINITION: {
        const auto& f = als<Funktionsdefinition>(a);
        zeile(tiefe, "FUNKTIONSDEFINITION");
        angabe("name", f.name.text);
        schreibe(f.koerper, tiefe + 1);
        return true;
    }
    case AnweisungsArt::PARAMETER_DEKLARATION:
        zeile(tiefe, "PARAMETER_DEKLARATION");
        for (const Parameter& p : als<ParameterDeklaration>(a).parameter) {
            static constexpr std::string_view ARTEN[] = {"ZAHL", "GLEITKOMMAZAHL", "TEXT", "VARIABLE", "STRUKTUR"};
            zeile(tiefe + 1, "PARAMETER");
            angabe("name", p.name.text);
            angabe("art", ARTEN[static_cast<std::size_t>(p.art)]);
            angabe("struktur", p.struktur.text);
            schalter("referenz", p.istReferenz);
        }
        return true;
    case AnweisungsArt::RUECKGABE:
        zeile(tiefe, "RUECKGABE");
        angabe("wert", als<Rueckgabe>(a).wert.get());
        return true;
    case AnweisungsArt::AUFRUF: {
        const auto& f = als<Aufruf>(a);
        zeile(tiefe, "AUFRUF");
        angabe("funktion", f.funktion.text);
        for (const Argument& g : f.argumente) {
            angabe("argument", oderStrich(g.wert.get()) + (g.fuer.text.empty() ? "" : " für " + g.fuer.text));
        }
        angabe("ziel", f.ziel ? alsText(*f.ziel) : std::string());
        angabe("nomen", f.nomen);
        schalter("uebergabe", f.istUebergabe);
        angabe("uebergebender", f.uebergebende ? alsText(*f.uebergebende) : f.uebergebender.text);
        angabe("zurueckgebende", f.zurueckgebende.text);
        return true;
    }
    default:
        return false;
    }
}

/** @brief Schreibt Angaben zu Listen, Bewegung und Dateien. @param a Anweisung. @param tiefe Einrückungstiefe. */
void Schreiber::schreibeListen(const Anweisung& a, std::size_t tiefe) {
    switch (a.art) {
    case AnweisungsArt::LISTE_ANLEGEN:
        zeile(tiefe, "LISTE_ANLEGEN");
        angabe("ziel", alsText(als<ListeAnlegen>(a).ziel));
        break;
    case AnweisungsArt::LISTE_UEBERGEBEN: {
        const auto& l = als<ListeUebergeben>(a);
        zeile(tiefe, "LISTE_UEBERGEBEN");
        angabe("geber", l.subjekt ? alsText(*l.subjekt) : l.geber.text);
        angabe("empfaenger", l.empfaenger.text);
        angabe("elemente", alsListe(l.elemente));
        break;
    }
    case AnweisungsArt::LISTE_WEITERGEBEN: {
        const auto& l = als<ListeWeitergeben>(a);
        zeile(tiefe, "LISTE_WEITERGEBEN");
        angabe("geber", l.subjekt ? alsText(*l.subjekt) : l.geber.text);
        angabe("empfaenger", l.empfaenger.text);
        schalter("quelleLeeren", l.quelleLeeren);
        break;
    }
    case AnweisungsArt::LISTE_ZEIGEN:
        zeile(tiefe, "LISTE_ZEIGEN");
        angabe("quelle", als<ListeZeigen>(a).subjekt ? alsText(*als<ListeZeigen>(a).subjekt) : als<ListeZeigen>(a).quelle.text);
        angabe("ziel", als<ListeZeigen>(a).ziel.text);
        break;
    case AnweisungsArt::LISTE_LETZTES_LOESCHEN:
        zeile(tiefe, "LISTE_LETZTES_LOESCHEN");
        angabe("liste", alsText(als<ListeLetztesLoeschen>(a).liste));
        angabe("nomen", als<ListeLetztesLoeschen>(a).nomen);
        break;
    case AnweisungsArt::LISTE_HINZUFUEGEN:
        zeile(tiefe, "LISTE_HINZUFUEGEN");
        angabe("liste", alsText(als<ListeHinzufuegen>(a).liste));
        angabe("wert", als<ListeHinzufuegen>(a).wert.get());
        break;
    case AnweisungsArt::LISTE_HERAUSNEHMEN: {
        const auto& l = als<ListeHerausnehmen>(a);
        zeile(tiefe, "LISTE_HERAUSNEHMEN");
        angabe("subjekt", alsText(l.subjekt));
        angabe("liste", l.liste.text);
        angabe("nomen", l.nomen);
        angabe("wert", l.wert.get());
        angabe("position", l.position.get());
        break;
    }
    case AnweisungsArt::WERT_SUCHEN: {
        const auto& w = als<WertSuchen>(a);
        zeile(tiefe, "WERT_SUCHEN");
        angabe("ziel", alsText(w.ziel));
        angabe("quelle", w.quelle.text);
        schalter("mitArtikel", w.mitArtikel);
        angabe("nomen", w.nomen);
        angabe("wert", w.wert.get());
        break;
    }
    case AnweisungsArt::AUSWAHL:
        zeile(tiefe, "AUSWAHL");
        angabe("ziel", alsText(als<Auswahl>(a).ziel));
        angabe("liste", als<Auswahl>(a).liste.text);
        break;
    case AnweisungsArt::BEFOERDERUNG: {
        const auto& b = als<Befoerderung>(a);
        zeile(tiefe, "BEFOERDERUNG");
        angabe("akteur", alsText(b.akteur));
        angabe("ziel", alsText(b.ziel));
        angabe("betrag", b.betrag.get());
        angabe("einheit", b.einheit);
        angabe("verlust", b.verlust.get());
        angabe("verlustEinheit", b.verlustEinheit);
        angabe("verlustNomen", b.verlustNomen);
        schalter("immer", b.immer);
        break;
    }
    case AnweisungsArt::AENDERUNG: {
        const auto& n = als<Aenderung>(a);
        zeile(tiefe, "AENDERUNG");
        angabe("ziel", alsText(n.ziel));
        angabe("richtung", n.erhoehen ? "erhöhen" : "vermindern");
        angabe("betrag", n.betrag.get());
        angabe("einheit", n.einheit);
        angabe("nomen", n.nomen);
        break;
    }
    case AnweisungsArt::DATEI_SCHREIBEN: {
        const auto& d = als<DateiSchreiben>(a);
        zeile(tiefe, "DATEI_SCHREIBEN");
        angabe("datei", d.datei.text);
        angabe("art", d.anhaengen ? "anhängen" : "überschreiben");
        angabe("inhalt", d.inhalt.get());
        break;
    }
    case AnweisungsArt::DATEI_LESEN:
        zeile(tiefe, "DATEI_LESEN");
        angabe("ziel", alsText(als<DateiLesen>(a).ziel));
        angabe("datei", als<DateiLesen>(a).datei.text);
        break;
    case AnweisungsArt::EINSTIEGSPUNKT:
        zeile(tiefe, "EINSTIEGSPUNKT");
        break;
    case AnweisungsArt::PROGRAMMENDE:
        zeile(tiefe, "PROGRAMMENDE");
        break;
    case AnweisungsArt::FUNKTIONSENDE:
        zeile(tiefe, "FUNKTIONSENDE");
        break;
    default:
        zeile(tiefe, "FEHLER");
        break;
    }
}

/** @brief Schreibt eine Anweisung samt Kindern. @param a Anweisung. @param tiefe Einrückungstiefe. */
void Schreiber::schreibe(const Anweisung& a, std::size_t tiefe) {
    if (!schreibeZuweisung(a, tiefe) && !schreibeRechnungUndDialog(a, tiefe) && !schreibeAblauf(a, tiefe)) {
        schreibeListen(a, tiefe);
    }
}

} // namespace

/** @brief Stellt einen Ausdruck in einer Zeile dar, z. B. "(Emma + 2)". @param a Ausdruck. @return Text. */
std::string alsText(const Ausdruck& a) {
    switch (a.art) {
    case AusdrucksArt::ZAHL:
        return als<ZahlAusdruck>(a).text + (als<ZahlAusdruck>(a).istKommazahl ? "d" : "");
    case AusdrucksArt::TEXT: {
        std::string aus = "\"";
        for (const Textteil& t : als<TextAusdruck>(a).teile) {
            aus += t.ausdruck ? "<" + alsText(*t.ausdruck) + ">" : geschuetzt(t.text);
        }
        return aus + "\"";
    }
    case AusdrucksArt::NAME: {
        const auto& n = als<NameAusdruck>(a);
        return n.alsPlatzhalter ? "<" + n.name.text + ">" : n.name.text;
    }
    case AusdrucksArt::FELD: {
        const auto& f = als<FeldAusdruck>(a);
        return f.istGenitiv ? "Genitiv(" + f.besitzer.text + ", " + f.feld.text + ")" : f.besitzer.text + "." + f.feld.text;
    }
    case AusdrucksArt::PRONOMEN: return "Pronomen(" + als<PronomenAusdruck>(a).wort + ")";
    case AusdrucksArt::NOMEN: return (als<NomenAusdruck>(a).mitPronomen ? "ihr:" : "Nomen:") + als<NomenAusdruck>(a).nomen;
    case AusdrucksArt::DIES: return "dies";
    case AusdrucksArt::ELEMENT: {
        const auto& e = als<ElementAusdruck>(a);
        const std::string art = e.worin == ElementArt::LISTE ? "Liste:" : e.worin == ElementArt::ARRAY ? "Array:" : "Struktur:";
        if (e.worin == ElementArt::STRUKTUR) {
            return art + e.behaelter.text + "." + e.feld.text;
        }
        return art + e.behaelter.text + "[" + (e.zeile ? alsText(*e.zeile) + ", " : "") + oderStrich(e.position.get()) + "]";
    }
    case AusdrucksArt::RECHNUNG: {
        const auto& r = als<RechnungAusdruck>(a);
        return "(" + oderStrich(r.links.get()) + " " + zeichen(r.op) + " " + oderStrich(r.rechts.get()) + ")";
    }
    case AusdrucksArt::NEGATION: return "-(" + oderStrich(als<NegationAusdruck>(a).operand.get()) + ")";
    case AusdrucksArt::ERGEBNIS: {
        const auto& op = als<ErgebnisAusdruck>(a).op;
        return op ? "Ergebnis(" + zeichen(*op) + ")" : "Ergebnis";
    }
    case AusdrucksArt::FEHLER: break;
    }
    return "FEHLER";
}

/** @brief Stellt eine Bedingung in einer Zeile dar. @param b Bedingung. @return Text. */
std::string alsText(const Bedingung& b) {
    if (b.art != BedingungsArt::VERGLEICH) {
        return "(" + (b.a ? alsText(*b.a) : "-") + (b.art == BedingungsArt::UND ? " und " : " oder ") + (b.b ? alsText(*b.b) : "-") + ")";
    }
    static constexpr std::string_view ZEICHEN[] = {">", "<", ">=", "<=", "==", "!="};
    std::string aus = "(" + oderStrich(b.links.get()) + " ";
    aus += ZEICHEN[static_cast<std::size_t>(b.vergleich)];
    return aus + (b.nachLaenge ? " [Länge]" : "") + (b.mitAls ? " [als]" : "") + " " + oderStrich(b.rechts.get()) + ")";
}

/**
 * @brief Stellt ein Programm als eingerückten Text dar.
 *
 * Je Anweisung eine Zeile, Kinder mit zwei Leerzeichen eingerückt; stabil für
 * Vergleiche in Tests. Enthält alle Daten der Knoten, aber keine Stellen.
 * @param programm Programm.
 * @return Text mit Zeilenumbruch am Ende jeder Zeile; leer ohne Anweisungen.
 */
std::string alsText(const Programm& programm) {
    Schreiber s;
    s.schreibe(programm.anweisungen, 0);
    std::string text = std::move(s).text();
    return text.empty() ? text : text + "\n";
}

} // namespace deutsch::ast
