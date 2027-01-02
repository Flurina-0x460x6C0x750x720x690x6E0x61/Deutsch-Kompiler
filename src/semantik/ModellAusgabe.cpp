/**
 * @file ModellAusgabe.cpp
 * @brief Textdarstellung des Modells für Tests.
 */
#include <string_view>

#include "deutsch/semantik/Modell.hpp"

namespace deutsch::semantik {
namespace {

/** @brief Schreibt ein Modell Zeile für Zeile. */
class Schreiber {
public:
    /** @brief Legt den Schreiber an. @param modell Modell; muss länger leben als der Schreiber. */
    explicit Schreiber(const Modell& modell) : modell_(modell) {}

    /** @brief Schreibt das ganze Modell. @return Text. */
    std::string schreibe() {
        for (const auto& struktur : modell_.strukturen) {
            std::string text = "Struktur " + struktur->name + ":";
            for (const Strukturfeld& feld : struktur->felder) {
                text += " " + feld.name + ":" + typname(einzelwert(feld.art));
            }
            zeile(text);
        }
        for (const VariableId id : modell_.globale) {
            zeile("Global " + beschreibung(id));
        }
        for (const Funktion& funktion : modell_.funktionen) {
            schreibeFunktion("Funktion", funktion);
        }
        schreibeFunktion("Hauptprogramm", modell_.hauptprogramm);
        if (modell_.brauchtWerteArrays) {
            zeile("Werte-Arrays");
        }
        return std::move(text_);
    }

private:
    /** @brief Schreibt eine eingerückte Zeile. @param text Inhalt ohne Zeilenumbruch. */
    void zeile(std::string_view text) {
        text_.append(tiefe_ * 2, ' ');
        text_ += text;
        text_ += '\n';
    }

    /** @brief Liefert den Typ einschließlich der Maße von Arrays. @param typ Typ. @return Text. */
    static std::string typtext(const Typ& typ) {
        if (typ.art != TypArt::ARRAY) {
            return typname(typ);
        }
        std::string text = "array<" + typname(einzelwert(typ.element)) + ">[";
        if (typ.zeilen > 0) {
            text += std::to_string(typ.zeilen) + "*";
        }
        return text + std::to_string(typ.felder) + "]";
    }

    /** @brief Liefert Name und Nummer einer Variable. @param id Variable. @return Text wie "Anna#3". */
    std::string name(VariableId id) const {
        const std::string nummer = "#" + std::to_string(id);
        return id < modell_.variablen.size() ? modell_.variablen[id].name + nummer : "?" + nummer;
    }

    /** @brief Beschreibt eine Variable mit ihrem Typ. @param id Variable. @return Text wie "Anna#3:int". */
    std::string beschreibung(VariableId id) const {
        if (id >= modell_.variablen.size()) {
            return name(id);
        }
        const Variable& variable = modell_.variablen[id];
        return name(id) + ":" + typtext(variable.typ) + (variable.istReferenz ? "&" : "");
    }

    /** @brief Schreibt eine Funktion samt Körper. @param art Einleitendes Wort. @param funktion Funktion. */
    void schreibeFunktion(std::string_view art, const Funktion& funktion) {
        std::string kopf(art);
        if (!funktion.name.empty()) {
            kopf += " " + funktion.name;
        }
        kopf += "(";
        for (std::size_t i = 0; i < funktion.parameter.size(); ++i) {
            kopf += (i > 0 ? ", " : "") + beschreibung(funktion.parameter[i]);
        }
        kopf += ") -> " + typtext(funktion.rueckgabe);
        zeile(kopf);
        ++tiefe_;
        for (const VariableId id : funktion.lokale) {
            zeile("Lokal " + beschreibung(id));
        }
        --tiefe_;
        schreibeBlock(funktion.koerper);
    }

    /** @brief Schreibt einen Block eine Stufe tiefer. @param block Anweisungen. */
    void schreibeBlock(const MBlock& block) {
        ++tiefe_;
        for (const auto& anweisung : block) {
            schreibeAnweisung(*anweisung);
        }
        --tiefe_;
    }

    /** @brief Schreibt einen benannten Unterblock, wenn er nicht leer ist. @param titel Name. @param block Anweisungen. */
    void schreibeTeil(std::string_view titel, const MBlock& block) {
        if (!block.empty()) {
            zeile(titel);
            schreibeBlock(block);
        }
    }

    /** @brief Schreibt eine Anweisung. @param a Anweisung. */
    void schreibeAnweisung(const MAnweisung& a) {
        switch (a.art) {
        case MAnweisungArt::ANLEGEN: zeile("Anlegen " + name(a.variable)); break;
        case MAnweisungArt::ZUWEISEN: zeile(ausdruck(a.ziel) + " = " + ausdruck(a.wert)); break;
        case MAnweisungArt::REFERENZ: zeile("Referenz " + name(a.variable) + " -> " + ausdruck(a.wert)); break;
        case MAnweisungArt::AUSGEBEN: {
            constexpr std::string_view MODUS[] = {"", "Gross ", "Klein "};
            zeile("Ausgeben " + std::string(MODUS[static_cast<std::size_t>(a.modus)]) + ausdruck(a.wert));
            break;
        }
        case MAnweisungArt::EINGEBEN:
            zeile("Eingeben " + std::string(a.zahlenabfrage ? "Zahl " : "") + ausdruck(a.ziel));
            break;
        case MAnweisungArt::LISTE_ANHAENGEN: 
            zeile("Anhaengen " + ausdruck(a.ziel) + ", " + ausdruck(a.wert) +
                  (a.warnen != 0 ? ", Warnen " + std::to_string(a.warnen) : std::string()));
            break;
        case MAnweisungArt::LISTE_ENTFERNE_WERT:
            zeile("EntferneWert " + ausdruck(a.ziel) + ", " + ausdruck(a.wert) + ", Anzeige " + ausdruck(a.anzeige));
            break;
        case MAnweisungArt::LISTE_ENTFERNE_POSITION:
            zeile("EntfernePosition " + ausdruck(a.ziel) + ", " + ausdruck(a.wert));
            break;
        case MAnweisungArt::LISTE_ENTFERNE_LETZTES: zeile("EntferneLetztes " + ausdruck(a.ziel)); break;
        case MAnweisungArt::LISTE_LEEREN: zeile("Leeren " + ausdruck(a.ziel)); break;
        case MAnweisungArt::DATEI_SCHREIBEN:
            zeile("DateiSchreiben " + std::string(a.anhaengen ? "anhaengen " : "ueberschreiben ") +
                  ausdruck(a.anzeige) + ", " + ausdruck(a.wert));
            break;
        case MAnweisungArt::AUSWERTEN: zeile("Auswerten " + ausdruck(a.wert)); break;
        case MAnweisungArt::WENN:
            zeile("Wenn " + ausdruck(a.wert));
            schreibeBlock(a.koerper);
            schreibeTeil("Sonst", a.sonst);
            break;
        case MAnweisungArt::SCHLEIFE:
            zeile((a.kopfgeprueft ? "Solange " : "Wiederhole solange ") + ausdruck(a.wert));
            schreibeBlock(a.koerper);
            schreibeTeil("Schritt", a.schritt);
            break;
        case MAnweisungArt::WEITER: zeile("Weiter"); break;
        case MAnweisungArt::ABBRUCH: zeile("Abbruch"); break;
        case MAnweisungArt::RUECKGABE: zeile(a.wert ? "Rueckgabe " + ausdruck(a.wert) : "Rueckgabe"); break;
        case MAnweisungArt::PROGRAMMENDE: zeile("Programmende"); break;
        case MAnweisungArt::LAUFZEITFEHLER:
            zeile((a.fehler == DeuFehler::RUECKGABE_OHNE_ERGEBNIS ? "Laufzeitfehler RueckgabeOhneErgebnis"
                                                                  : "Laufzeitfehler WertNichtInStruktur") +
                  (a.anzeige ? ", Anzeige " + ausdruck(a.anzeige) : std::string()));
            break;
        }
    }

    /** @brief Schreibt einen Text in Anführungszeichen. @param text Text. @return Text mit geschützten Sonderzeichen in einer Zeile. */
    static std::string zitat(std::string_view text) {
        std::string ergebnis = "\"";
        for (const char zeichen : text) {
            switch (zeichen) {
            case '"': ergebnis += "\\\""; break;
            case '\\': ergebnis += "\\\\"; break;
            case '\n': ergebnis += "\\n"; break;
            case '\t': ergebnis += "\\t"; break;
            case '\r': ergebnis += "\\r"; break;
            default: ergebnis += zeichen; break;
            }
        }
        return ergebnis + "\"";
    }

    /** @brief Schreibt eine Konstante. @param a Ausdruck der Art KONSTANTE. @return Zahl oder Text in Anführungszeichen. */
    static std::string konstante(const MAusdruck& a) {
        if (a.typ.element == Wertart::TEXT) {
            return zitat(a.text);
        }
        const bool ganz = a.typ.element == Wertart::GANZZAHL;
        std::string puffer(ganz ? deu::GANZZAHL_TEXT_MAX : deu::KOMMAZAHL_TEXT_MAX, '\0');
        puffer.resize(ganz ? deu::schreibe(puffer.data(), a.ganz) : deu::schreibe(puffer.data(), a.komma));
        return puffer;
    }

    /** @brief Schreibt "Name(Kind, Kind …)". @param titel Name. @param a Ausdruck. @return Text. */
    std::string aufruf(std::string_view titel, const MAusdruck& a) const {
        std::string text(titel);
        text += "(";
        for (std::size_t i = 0; i < a.kinder.size(); ++i) {
            text += (i > 0 ? ", " : "") + ausdruck(a.kinder[i]);
        }
        return text + ")";
    }

    /** @brief Schreibt "(Kind Zeichen Kind)". @param zeichen Operator. @param a Ausdruck mit zwei Kindern. @return Text. */
    std::string zweistellig(std::string_view zeichen, const MAusdruck& a) const {
        if (a.kinder.size() != 2) {
            return aufruf(zeichen, a);
        }
        return "(" + ausdruck(a.kinder[0]) + " " + std::string(zeichen) + " " + ausdruck(a.kinder[1]) + ")";
    }

    /** @brief Liefert das Zeichen eines Vergleichs. @param vergleich Operation. @return Zeichen. */
    static std::string_view zeichen(Vergleich vergleich) {
        switch (vergleich) {
        case Vergleich::GROESSER: return ">";
        case Vergleich::KLEINER: return "<";
        case Vergleich::GROESSER_GLEICH: return ">=";
        case Vergleich::KLEINER_GLEICH: return "<=";
        case Vergleich::GLEICH: return "==";
        case Vergleich::UNGLEICH: break;
        }
        return "!=";
    }

    /** @brief Liefert das Zeichen einer Rechenart. @param op Operation. @return Zeichen. */
    static std::string_view zeichen(deu::Rechenart op) {
        switch (op) {
        case deu::Rechenart::SUMME: return "+";
        case deu::Rechenart::DIFFERENZ: return "-";
        case deu::Rechenart::PRODUKT: return "*";
        case deu::Rechenart::QUOTIENT: break;
        }
        return "/";
    }

    /** @brief Liefert den Anhang für Laufzeitwarnungen. @param a Ausdruck. @return " warnen=…" oder leer. */
    static std::string warnungen(const MAusdruck& a) {
        return a.warnen != 0 ? " warnen=" + std::to_string(a.warnen) : std::string();
    }

    /** @brief Schreibt einen Ausdruck. @param zeiger Ausdruck oder nullptr. @return Text in einer Zeile. */
    std::string ausdruck(const MAusdruckPtr& zeiger) const {
        if (!zeiger) {
            return "<fehlt>";
        }
        const MAusdruck& a = *zeiger;
        switch (a.art) {
        case MAusdruckArt::KONSTANTE: return konstante(a);
        case MAusdruckArt::VARIABLE: return name(a.variable);
        case MAusdruckArt::FELD: return feld(a);
        case MAusdruckArt::LISTENELEMENT: return aufruf("Element", a);
        case MAusdruckArt::ARRAYELEMENT: return aufruf("Arrayfeld", a);
        case MAusdruckArt::UMWANDLUNG: return aufruf("als_" + typtext(a.typ), a) + warnungen(a);
        case MAusdruckArt::RECHNUNG: return zweistellig(zeichen(a.op), a) + ":" + typtext(a.typ) + warnungen(a);
        case MAusdruckArt::VERKETTUNG: return aufruf("Verkette", a);
        case MAusdruckArt::NEGATION: return aufruf("Negativ", a);
        case MAusdruckArt::VERGLEICH: return zweistellig(zeichen(a.vergleich), a) + warnungen(a);
        case MAusdruckArt::TEXTGLEICH: return aufruf("Textgleich", a);
        case MAusdruckArt::LAENGENVERGLEICH:
            return aufruf("Laenge" + std::string(zeichen(a.vergleich)), a);
        case MAusdruckArt::UND: return zweistellig("und", a);
        case MAusdruckArt::ODER: return zweistellig("oder", a);
        case MAusdruckArt::NICHT: return aufruf("nicht", a);
        case MAusdruckArt::WAHR: return "wahr";
        case MAusdruckArt::AUFRUF:
            return aufruf("Aufruf " + (a.funktion < modell_.funktionen.size() ? modell_.funktionen[a.funktion].name
                                                                              : std::string("?")) +
                              "#" + std::to_string(a.funktion),
                          a);
        case MAusdruckArt::LISTE: return aufruf(typtext(a.typ), a);
        case MAusdruckArt::LISTENSUCHE: return aufruf("SucheInListe", a);
        case MAusdruckArt::ARRAYSUCHE: return aufruf("SucheInArray", a);
        case MAusdruckArt::LISTENAUSWAHL: return aufruf("Waehle", a);
        case MAusdruckArt::ZUFALL_GANZZAHL: return aufruf("ZufallGanzzahl", a);
        case MAusdruckArt::ZUFALL_KOMMAZAHL: return aufruf("ZufallKommazahl", a);
        case MAusdruckArt::DATEIINHALT: return aufruf("Dateiinhalt", a);
        }
        return "<?>";
    }

    /** @brief Schreibt einen Feldzugriff. @param a Ausdruck der Art FELD. @return Text wie "Paul#1.Alter". */
    std::string feld(const MAusdruck& a) const {
        std::string text = a.kinder.empty() ? "<fehlt>" : ausdruck(a.kinder[0]);
        const Strukturtyp* struktur =
            a.kinder.empty() || !a.kinder[0] ? nullptr : a.kinder[0]->typ.struktur;
        return text + "." +
               (struktur != nullptr && a.index < struktur->felder.size() ? struktur->felder[a.index].name
                                                                         : std::to_string(a.index));
    }

    const Modell& modell_;
    std::string text_;
    std::size_t tiefe_ = 0;
};

} // namespace

/** @brief Stellt das Modell als stabilen, eingerückten Text dar (für Tests). @param modell Modell. @return Text. */
std::string alsText(const Modell& modell) {
    return Schreiber(modell).schreibe();
}

} // namespace deutsch::semantik
