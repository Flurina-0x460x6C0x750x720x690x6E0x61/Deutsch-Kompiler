/**
 * @file ZwischencodeGenerator.cpp
 * @brief Übersetzung Modell → Zwischencode.
 */
#include "ZwischencodeGenerator.hpp"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <utility>

namespace deutsch::codegen {
namespace {

using semantik::MAnweisung;
using semantik::MAnweisungArt;
using semantik::MAusdruck;
using semantik::MAusdruckArt;
using semantik::MAusdruckPtr;
using semantik::MBlock;
using semantik::Typ;
using semantik::TypArt;
using semantik::Vergleich;
using semantik::Wertart;

/** @brief Meldet einen Verstoß gegen den Vertrag des Modells. @param grund Beschreibung. */
[[noreturn]] void vertragsbruch(const std::string& grund) { throw std::runtime_error("Modell: " + grund); }

/** @brief Erzeugt einen Operanden. @param ort Bezug. @param index Nummer. @return Operand. */
Operand am(Ort ort, std::uint32_t index) {
    Operand o;
    o.ort = ort;
    o.index = index;
    return o;
}

/** @brief Erzeugt eine Maschinenzahl. @param zahl Wert; auch Aufzählungswerte der Laufzeit-ABI. @return Operand. */
template <class T> Operand zahl(T zahl) {
    Operand o;
    o.ort = Ort::ZAHL;
    o.zahl = static_cast<std::int64_t>(zahl);
    return o;
}

/** @brief Prüft, ob ein Typ ein eigenes Objekt besitzt, das tief kopiert wird. @param typ Typ. @return true bei Liste, Array und Struktur. */
bool istZusammengesetzt(const Typ& typ) {
    return typ.art == TypArt::LISTE || typ.art == TypArt::ARRAY || typ.art == TypArt::STRUKTUR;
}

/** @brief Prüft, ob ein Ausdruck einen Funktionsaufruf enthält und damit Variablen verändern kann. @param a Ausdruck. @return true bei einem Aufruf. */
bool ruftAuf(const MAusdruck& a) {
    return a.art == MAusdruckArt::AUFRUF ||
           std::any_of(a.kinder.begin(), a.kinder.end(), [](const MAusdruckPtr& k) { return ruftAuf(*k); });
}

/** @brief Übersetzt eine Vergleichsoperation. @param v Operation. @return Bedingung für das Ergebnis -1, 0 oder 1. */
Bedingung bedingungZu(Vergleich v) {
    switch (v) {
    case Vergleich::GROESSER: return Bedingung::GROESSER;
    case Vergleich::KLEINER: return Bedingung::KLEINER;
    case Vergleich::GROESSER_GLEICH: return Bedingung::GROESSER_GLEICH;
    case Vergleich::KLEINER_GLEICH: return Bedingung::KLEINER_GLEICH;
    case Vergleich::GLEICH: return Bedingung::GLEICH;
    case Vergleich::UNGLEICH: return Bedingung::UNGLEICH;
    }
    vertragsbruch("unbekannter Vergleich");
}

/** @brief Gemeinsame Daten aller Funktionen: Konstanten, globale Slots und die Liste der benötigten Funktionen. */
class Programmbau {
public:
    /** @brief Bereitet den Aufbau vor. @param modell Modell; muss länger leben. */
    explicit Programmbau(const semantik::Modell& modell) : modell_(modell) {
        for (const semantik::VariableId id : modell.globale) globale_.emplace(id, modul.globale++);
        quellen_.push_back(&modell.hauptprogramm);
    }

    /** @brief Liefert das Modell. @return Modell. */
    const semantik::Modell& modell() const { return modell_; }

    /** @brief Liefert die Nummer einer Funktion im Zwischencode und merkt sie zur Übersetzung vor. @param id Funktion des Modells. @return Nummer. */
    std::uint32_t funktion(semantik::FunktionId id) {
        if (id >= modell_.funktionen.size()) vertragsbruch("unbekannte Funktion");
        const auto [stelle, neu] = nummern_.emplace(id, static_cast<std::uint32_t>(quellen_.size()));
        if (neu) quellen_.push_back(&modell_.funktionen[id]);
        return stelle->second;
    }

    /** @brief Liefert die nächste zu übersetzende Funktion. @param nummer Nummer im Zwischencode. @return Funktion oder nullptr, wenn alle übersetzt sind. */
    const semantik::Funktion* quelle(std::size_t nummer) const {
        return nummer < quellen_.size() ? quellen_[nummer] : nullptr;
    }

    /** @brief Liefert den Slot einer globalen Variable. @param id Variable. @return Operand oder Nullzeiger, wenn sie nicht global ist. */
    Operand global(semantik::VariableId id) const {
        const auto stelle = globale_.find(id);
        return stelle == globale_.end() ? Operand{} : am(Ort::GLOBAL, stelle->second);
    }

    /** @brief Liefert die Konstante zu einem Text. @param text Inhalt. @return Operand. */
    Operand text(const std::string& text) {
        const auto [stelle, neu] = texte_.emplace(text, static_cast<std::uint32_t>(modul.konstanten.size()));
        if (neu) modul.konstanten.push_back({true, {}, text});
        return am(Ort::KONSTANTE, stelle->second);
    }

    /** @brief Liefert die Konstante zu einer Zahl. @param worte Slotinhalt. @return Operand. */
    Operand worte(const std::array<std::uint64_t, 4>& worte) {
        const auto [stelle, neu] = zahlen_.emplace(worte, static_cast<std::uint32_t>(modul.konstanten.size()));
        if (neu) modul.konstanten.push_back({false, worte, {}});
        return am(Ort::KONSTANTE, stelle->second);
    }

    ZcModul modul;   ///< Entstehendes Modul.

private:
    const semantik::Modell& modell_;
    std::map<semantik::VariableId, std::uint32_t> globale_;
    std::map<semantik::FunktionId, std::uint32_t> nummern_;
    std::vector<const semantik::Funktion*> quellen_;
    std::map<std::string, std::uint32_t> texte_;
    std::map<std::array<std::uint64_t, 4>, std::uint32_t> zahlen_;
};

/**
 * @brief Übersetzt eine Funktion.
 *
 * Zwischenergebnisse liegen in lokalen Slots hinter den Variablen; sie werden
 * nach jedem Ausdruck wiederverwendet. Jeder Objektzeiger steht damit immer in
 * einem Slot auf dem Stapel, wo ihn der Garbage Collector findet.
 */
class Funktionsbau {
public:
    /** @brief Bereitet die Übersetzung vor. @param programm Gemeinsame Daten. @param quelle Funktion des Modells. */
    Funktionsbau(Programmbau& programm, const semantik::Funktion& quelle) : programm_(programm), quelle_(quelle) {}

    /** @brief Übersetzt die Funktion. @param istHauptprogramm Legt zusätzlich alle globalen Variablen an. @return Zwischencode. */
    ZcFunktion uebersetze(bool istHauptprogramm) {
        ohneErgebnis_ = istHauptprogramm || quelle_.rueckgabe.art == TypArt::KEIN;
        if (!istHauptprogramm) {
            // Erster Parameter jeder Funktion ist die Adresse des Slots für das Ergebnis.
            rueckgabeslot_ = neuerSlot();
            funktion_.parameter.push_back({rueckgabeslot_, true});
        }
        for (const semantik::VariableId id : quelle_.parameter) {
            const std::uint32_t slot = neuerSlot();
            const bool referenz = variable(id).istReferenz;
            funktion_.parameter.push_back({slot, referenz});
            lokale_[id] = am(referenz ? Ort::INDIREKT : Ort::LOKAL, slot);
        }
        for (const semantik::VariableId id : quelle_.lokale) lokale_[id] = am(Ort::LOKAL, neuerSlot());
        if (istHauptprogramm) {
            for (const semantik::VariableId id : programm_.modell().globale) setzeStandard(programm_.global(id), variable(id).typ);
        }
        for (const semantik::VariableId id : quelle_.lokale) setzeStandard(lokale_[id], variable(id).typ);
        block(quelle_.koerper);
        gibStandardZurueck();
        return std::move(funktion_);
    }

private:
    /** @brief Sprungziele der innersten Schleife. */
    struct Schleifenziele {
        std::uint32_t weiter;    ///< Ziel von WEITER.
        std::uint32_t abbruch;   ///< Ziel von ABBRUCH.
    };

    // --- Hilfen --------------------------------------------------------------

    /** @brief Liefert eine Variable des Modells. @param id Nummer. @return Variable. */
    const semantik::Variable& variable(semantik::VariableId id) const {
        if (id >= programm_.modell().variablen.size()) vertragsbruch("unbekannte Variable");
        return programm_.modell().variablen[id];
    }

    /** @brief Belegt einen lokalen Slot. @return Nummer. */
    std::uint32_t neuerSlot() {
        funktion_.slots = std::max(funktion_.slots, belegt_ + 1);
        return belegt_++;
    }

    /** @brief Belegt einen Slot für ein Zwischenergebnis. @return Operand. */
    Operand zwischenwert() { return am(Ort::LOKAL, neuerSlot()); }

    /** @brief Vergibt eine Marke. @return Nummer. */
    std::uint32_t neueMarke() { return funktion_.marken++; }

    /** @brief Hängt einen Befehl an. @param art Art. @param operanden Operanden. */
    void befehl(Befehlsart art, std::vector<Operand> operanden = {}) {
        funktion_.befehle.push_back({art, std::move(operanden), {}, 0, Bedingung::GLEICH});
    }

    /** @brief Hängt einen Befehl mit Marke an. @param art MARKE, SPRUNG oder SPRUNG_WENN. @param marke Marke. @param bedingung Bedingung bei SPRUNG_WENN. */
    void sprung(Befehlsart art, std::uint32_t marke, Bedingung bedingung = Bedingung::GLEICH) {
        funktion_.befehle.push_back({art, {}, {}, marke, bedingung});
    }

    /** @brief Ruft eine Funktion der Laufzeit auf. @param name Symbol. @param operanden Argumente. */
    void rufe(const char* name, std::vector<Operand> operanden) {
        funktion_.befehle.push_back({Befehlsart::LAUFZEITAUFRUF, std::move(operanden), name, 0, Bedingung::GLEICH});
    }

    /** @brief Liefert ein Kind eines Ausdrucks. @param a Ausdruck. @param i Nummer ab 0. @return Kind. */
    static const MAusdruck& kind(const MAusdruck& a, std::size_t i) {
        if (i >= a.kinder.size() || !a.kinder[i]) vertragsbruch("Ausdruck ohne Operand");
        return *a.kinder[i];
    }

    /** @brief Liefert einen Pflichtausdruck einer Anweisung. @param a Ausdruck. @return Ausdruck. */
    static const MAusdruck& pflicht(const MAusdruckPtr& a) {
        if (!a) vertragsbruch("Anweisung ohne Ausdruck");
        return *a;
    }

    /** @brief Legt in einem Slot ein neues leeres Objekt bzw. den Standardwert ab. @param ziel Slot. @param typ Typ. */
    void setzeStandard(const Operand& ziel, const Typ& typ) {
        switch (typ.art) {
        case TypArt::EINZELWERT:
            if (typ.element == Wertart::TEXT) {
                befehl(Befehlsart::KOPIERE, {ziel, programm_.text("")});
            } else {
                befehl(Befehlsart::NULLE, {ziel});   // 0 und 0,0 bestehen nur aus Nullbits.
            }
            return;
        case TypArt::LISTE: rufe("deu_liste_neu", {ziel, zahl(typ.element)}); return;
        case TypArt::ARRAY:
            rufe("deu_array_neu", {ziel, zahl(std::max<std::int64_t>(typ.zeilen, 1)), zahl(typ.felder), zahl(typ.element)});
            return;
        case TypArt::STRUKTUR: {
            if (typ.struktur == nullptr) vertragsbruch("Struktur ohne Typ");
            rufe("deu_struktur_neu", {ziel, zahl(typ.struktur->felder.size())});
            for (std::size_t i = 0; i < typ.struktur->felder.size(); ++i) {
                if (typ.struktur->felder[i].art != Wertart::TEXT) continue;
                befehl(Befehlsart::KOPIERE, {feldVon(ziel, static_cast<std::uint32_t>(i)), programm_.text("")});
            }
            return;
        }
        default: vertragsbruch("Variable ohne Typ");
        }
    }

    /** @brief Liefert den Slot eines Strukturfelds. @param basis Slot der Struktur. @param feld Nummer ab 0. @return Operand. */
    static Operand feldVon(Operand basis, std::uint32_t feld) {
        if (basis.istFeld || basis.ort == Ort::KONSTANTE) vertragsbruch("Feld eines Werts ohne Felder");
        basis.istFeld = true;
        basis.feld = feld;
        return basis;
    }

    /** @brief Kopiert den Inhalt eines zusammengesetzten Werts in ein bestehendes Objekt. @param ziel Zielslot. @param quelle Quellslot. @param typ Typ. */
    void uebernimm(const Operand& ziel, const Operand& quelle, const Typ& typ) {
        const char* name = typ.art == TypArt::LISTE   ? "deu_liste_uebernimm"
                           : typ.art == TypArt::ARRAY ? "deu_array_uebernimm"
                                                      : "deu_struktur_uebernimm";
        rufe(name, {ziel, quelle});
    }

    /**
     * @brief Wertet einen Wert aus, der den Besitzer wechselt (Argument, Rückgabe).
     * @param a Ausdruck.
     * @return Slot; zusammengesetzte Werte sind eigene tiefe Kopien (REQ-SYN-03).
     */
    Operand eigenerWert(const MAusdruck& a) {
        const bool kopieren =
            istZusammengesetzt(a.typ) && a.art != MAusdruckArt::AUFRUF && a.art != MAusdruckArt::LISTE;
        if (!kopieren) return wert(a);
        const Operand kopie = zwischenwert();
        const std::uint32_t merke = belegt_;
        const Operand quelle = wert(a);
        setzeStandard(kopie, a.typ);
        uebernimm(kopie, quelle, a.typ);
        belegt_ = merke;
        return kopie;
    }

    // --- Ausdrücke -----------------------------------------------------------

    /** @brief Liefert den Slot einer Variable. @param id Variable. @return Operand. */
    Operand variablenslot(semantik::VariableId id) const {
        const auto lokal = lokale_.find(id);
        if (lokal != lokale_.end()) return lokal->second;
        const Operand global = programm_.global(id);
        if (global.ort == Ort::NULLZEIGER) vertragsbruch("Variable außerhalb ihrer Funktion");
        return global;
    }

    /**
     * @brief Sichert einen Wert, bevor später ausgewertete Aufrufe seine Variable ändern können.
     * @param o Slot. @param a Ausgewerteter Ausdruck. @param aufrufFolgt true, wenn danach noch ein Aufruf ausgewertet wird.
     * @return Unveränderter Slot oder eine Kopie; zusammengesetzte Werte werden nie gesichert.
     */
    Operand gesichert(const Operand& o, const MAusdruck& a, bool aufrufFolgt) {
        const bool veraenderlich = a.art == MAusdruckArt::VARIABLE || a.art == MAusdruckArt::FELD;
        if (!aufrufFolgt || !veraenderlich || istZusammengesetzt(a.typ)) return o;
        const Operand kopie = zwischenwert();
        befehl(Befehlsart::KOPIERE, {kopie, o});
        return kopie;
    }

    /** @brief Wertet alle Kinder von links nach rechts aus. @param a Ausdruck. @param mindestens Nötige Anzahl der Kinder. @return Slots der Kinder. */
    std::vector<Operand> kinder(const MAusdruck& a, std::size_t mindestens) {
        if (a.kinder.size() < mindestens) vertragsbruch("Ausdruck mit zu wenigen Operanden");
        std::size_t letzterAufruf = 0;   // Nummer des letzten Kinds mit Aufruf
        for (std::size_t i = 0; i < a.kinder.size(); ++i) {
            if (ruftAuf(kind(a, i))) letzterAufruf = i;
        }
        std::vector<Operand> slots;
        for (std::size_t i = 0; i < a.kinder.size(); ++i) {
            slots.push_back(gesichert(wert(*a.kinder[i]), *a.kinder[i], i < letzterAufruf));
        }
        return slots;
    }

    /** @brief Liefert den Slot einer Konstante. @param a Ausdruck der Art KONSTANTE. @return Operand. */
    Operand konstante(const MAusdruck& a) {
        if (a.typ.element == Wertart::TEXT) return programm_.text(a.text);
        const std::uint64_t* w = a.typ.element == Wertart::GANZZAHL ? a.ganz.w : a.komma.w;
        return programm_.worte({w[0], w[1], w[2], w[3]});
    }

    /**
     * @brief Wertet einen Ausdruck aus.
     * @param a Ausdruck mit einem Wert; Bedingungen übersetzt pruefe().
     * @return Slot des Werts; bei Variablen und Feldern der Slot selbst.
     */
    Operand wert(const MAusdruck& a) {
        switch (a.art) {
        case MAusdruckArt::KONSTANTE: return konstante(a);
        case MAusdruckArt::VARIABLE: return variablenslot(a.variable);
        case MAusdruckArt::FELD: return feldVon(wert(kind(a, 0)), a.index);
        default: break;
        }
        const Operand ziel = zwischenwert();
        const std::uint32_t merke = belegt_;
        berechne(ziel, a);
        belegt_ = merke;
        return ziel;
    }

    /** @brief Berechnet einen Ausdruck in einen neuen Zwischenwert. @param ziel Slot. @param a Ausdruck, der keinen eigenen Slot besitzt. */
    void berechne(const Operand& ziel, const MAusdruck& a) {
        switch (a.art) {
        case MAusdruckArt::LISTENELEMENT: {
            const auto k = kinder(a, 2);
            rufe("deu_liste_lies", {ziel, k[0], k[1]});
            return;
        }
        case MAusdruckArt::ARRAYELEMENT: {
            const auto k = kinder(a, 2);
            rufe("deu_array_lies", {ziel, k[0], k.size() > 2 ? k[2] : Operand{}, k[1]});
            return;
        }
        case MAusdruckArt::UMWANDLUNG: umwandlung(ziel, a); return;
        case MAusdruckArt::RECHNUNG: {
            const auto k = kinder(a, 2);
            rufe("deu_rechne", {ziel, zahl(a.typ.element), zahl(a.op), k[0], zahl(a.kinder[0]->typ.element), k[1],
                                zahl(a.kinder[1]->typ.element), zahl(a.warnen)});
            return;
        }
        case MAusdruckArt::VERKETTUNG: verkettung(ziel, a); return;
        case MAusdruckArt::NEGATION:
            rufe("deu_negiere", {ziel, kinder(a, 1)[0], zahl(a.typ.element)});
            return;
        case MAusdruckArt::AUFRUF: aufruf(ziel, a); return;
        case MAusdruckArt::LISTE:
            rufe("deu_liste_neu", {ziel, zahl(a.typ.element)});
            for (std::size_t i = 0; i < a.kinder.size(); ++i) {
                const std::uint32_t merke = belegt_;
                rufe("deu_liste_anhaengen", {ziel, wert(kind(a, i))});
                belegt_ = merke;
            }
            return;
        case MAusdruckArt::LISTENSUCHE:
        case MAusdruckArt::ARRAYSUCHE: {
            const auto k = kinder(a, 3);
            rufe(a.art == MAusdruckArt::LISTENSUCHE ? "deu_liste_suche" : "deu_array_suche", {ziel, k[0], k[1], k[2]});
            return;
        }
        case MAusdruckArt::LISTENAUSWAHL: rufe("deu_liste_waehle", {ziel, kinder(a, 1)[0]}); return;
        case MAusdruckArt::ZUFALL_GANZZAHL:
        case MAusdruckArt::ZUFALL_KOMMAZAHL: {
            const auto k = kinder(a, 2);
            rufe(a.art == MAusdruckArt::ZUFALL_GANZZAHL ? "deu_zufall_ganzzahl" : "deu_zufall_kommazahl", {ziel, k[0], k[1]});
            return;
        }
        case MAusdruckArt::DATEIINHALT: rufe("deu_datei_lesen", {ziel, kinder(a, 1)[0]}); return;
        default: vertragsbruch("Bedingung als Wert verwendet");
        }
    }

    /** @brief Übersetzt eine Umwandlung. @param ziel Zielslot. @param a Ausdruck der Art UMWANDLUNG. */
    void umwandlung(const Operand& ziel, const MAusdruck& a) {
        const Typ& von = kind(a, 0).typ;
        const Operand quelle = kinder(a, 1)[0];
        switch (von.art) {
        case TypArt::EINZELWERT:
            rufe("deu_wandle_um", {ziel, zahl(a.typ.element), quelle, zahl(von.element), zahl(a.warnen)});
            return;
        case TypArt::LISTE: rufe("deu_liste_als_text", {ziel, quelle}); return;
        case TypArt::ARRAY: rufe("deu_array_als_text", {ziel, quelle}); return;
        default: vertragsbruch("Umwandlung dieses Typs ist nicht möglich");
        }
    }

    /** @brief Übersetzt eine Verkettung. @param ziel Zielslot. @param a Ausdruck der Art VERKETTUNG. */
    void verkettung(const Operand& ziel, const MAusdruck& a) {
        // Jeder Teil wird sofort übernommen; spätere Aufrufe ändern ihn deshalb nicht mehr.
        befehl(Befehlsart::KOPIERE, {ziel, wert(kind(a, 0))});
        for (std::size_t i = 1; i < a.kinder.size(); ++i) {
            const std::uint32_t merke = belegt_;
            rufe("deu_text_verkette", {ziel, ziel, wert(kind(a, i))});
            belegt_ = merke;
        }
    }

    /** @brief Übersetzt einen Funktionsaufruf. @param ziel Slot für das Ergebnis. @param a Ausdruck der Art AUFRUF. */
    void aufruf(const Operand& ziel, const MAusdruck& a) {
        const std::uint32_t nummer = programm_.funktion(a.funktion);
        const semantik::Funktion& gerufen = programm_.modell().funktionen[a.funktion];
        if (gerufen.parameter.size() != a.kinder.size()) vertragsbruch("falsche Anzahl der Argumente");
        std::size_t letzterAufruf = 0;
        for (std::size_t i = 0; i < a.kinder.size(); ++i) {
            if (ruftAuf(kind(a, i))) letzterAufruf = i;
        }
        std::vector<Operand> argumente{a.typ.art == TypArt::KEIN ? Operand{} : ziel};
        for (std::size_t i = 0; i < a.kinder.size(); ++i) {
            const MAusdruck& k = kind(a, i);
            if (variable(gerufen.parameter[i]).istReferenz) {
                if (k.art != MAusdruckArt::VARIABLE) vertragsbruch("Referenzparameter ohne Variable");
                argumente.push_back(variablenslot(k.variable));
            } else {
                argumente.push_back(gesichert(eigenerWert(k), k, i < letzterAufruf));
            }
        }
        funktion_.befehle.push_back({Befehlsart::FUNKTIONSAUFRUF, std::move(argumente), {}, nummer, Bedingung::GLEICH});
    }

    /**
     * @brief Übersetzt eine Bedingung in Sprünge; rechte Seiten von UND und ODER nur bei Bedarf.
     * @param a Ausdruck vom Typ WAHRHEIT. @param wahr Ziel, wenn sie gilt. @param falsch Ziel, wenn sie nicht gilt.
     */
    void pruefe(const MAusdruck& a, std::uint32_t wahr, std::uint32_t falsch) {
        const std::uint32_t merke = belegt_;
        Bedingung bedingung = bedingungZu(a.vergleich);
        switch (a.art) {
        case MAusdruckArt::WAHR: sprung(Befehlsart::SPRUNG, wahr); return;
        case MAusdruckArt::NICHT: pruefe(kind(a, 0), falsch, wahr); return;
        case MAusdruckArt::UND:
        case MAusdruckArt::ODER: {
            const std::uint32_t mitte = neueMarke();
            pruefe(kind(a, 0), a.art == MAusdruckArt::UND ? mitte : wahr, a.art == MAusdruckArt::UND ? falsch : mitte);
            sprung(Befehlsart::MARKE, mitte);
            pruefe(kind(a, 1), wahr, falsch);
            return;
        }
        case MAusdruckArt::VERGLEICH: {
            const auto k = kinder(a, 2);
            rufe("deu_vergleiche",
                 {k[0], zahl(a.kinder[0]->typ.element), k[1], zahl(a.kinder[1]->typ.element), zahl(a.warnen)});
            break;
        }
        case MAusdruckArt::LAENGENVERGLEICH: {
            const auto k = kinder(a, 2);
            rufe("deu_text_vergleiche_laenge", {k[0], k[1]});
            break;
        }
        case MAusdruckArt::TEXTGLEICH: {
            const auto k = kinder(a, 2);
            rufe("deu_text_gleich", {k[0], k[1]});
            bedingung = Bedingung::UNGLEICH;   // Ergebnis 1 bedeutet gleich
            break;
        }
        default: vertragsbruch("Wert als Bedingung verwendet");
        }
        sprung(Befehlsart::SPRUNG_WENN, wahr, bedingung);
        sprung(Befehlsart::SPRUNG, falsch);
        belegt_ = merke;
    }

    // --- Anweisungen ---------------------------------------------------------

    /** @brief Übersetzt eine Folge von Anweisungen. @param b Anweisungen. */
    void block(const MBlock& b) {
        for (const auto& a : b) {
            const std::uint32_t merke = belegt_;
            anweisung(*a);
            belegt_ = merke;
        }
    }

    /** @brief Speichert einen Einzelwert in einem Ziel. @param ziel VARIABLE, FELD, LISTENELEMENT oder ARRAYELEMENT. @param quelle Slot. */
    void speichere(const MAusdruck& ziel, const Operand& quelle) {
        switch (ziel.art) {
        case MAusdruckArt::VARIABLE:
        case MAusdruckArt::FELD: befehl(Befehlsart::KOPIERE, {wert(ziel), quelle}); return;
        case MAusdruckArt::LISTENELEMENT: {
            const auto k = kinder(ziel, 2);
            rufe("deu_liste_setze", {k[0], k[1], quelle});
            return;
        }
        case MAusdruckArt::ARRAYELEMENT: {
            const auto k = kinder(ziel, 2);
            rufe("deu_array_setze", {k[0], k.size() > 2 ? k[2] : Operand{}, k[1], quelle});
            return;
        }
        default: vertragsbruch("ungültiges Ziel einer Zuweisung");
        }
    }

    /** @brief Übersetzt eine Zuweisung: zuerst der Wert, dann die Position des Ziels. @param a Anweisung der Art ZUWEISEN. */
    void zuweisung(const MAnweisung& a) {
        const MAusdruck& ziel = pflicht(a.ziel);
        const MAusdruck& quelle = pflicht(a.wert);
        const Operand w = gesichert(wert(quelle), quelle, ruftAuf(ziel));
        if (istZusammengesetzt(quelle.typ)) {
            uebernimm(wert(ziel), w, quelle.typ);
        } else {
            speichere(ziel, w);
        }
    }

    /** @brief Übersetzt eine Eingabe. @param a Anweisung der Art EINGEBEN. */
    void eingabe(const MAnweisung& a) {
        const MAusdruck& ziel = pflicht(a.ziel);
        // Elemente laufen über einen Zwischenwert mit dem bisherigen Inhalt, falls die Laufzeit ihn nicht ändert.
        const bool direkt = ziel.art == MAusdruckArt::VARIABLE || ziel.art == MAusdruckArt::FELD;
        const Operand slot = wert(ziel);
        rufe("deu_eingabe", {slot, zahl(ziel.typ.element), zahl(a.zahlenabfrage ? 1 : 0)});
        if (!direkt) speichere(ziel, slot);
    }

    /** @brief Übersetzt eine Verzweigung. @param a Anweisung der Art WENN. */
    void verzweigung(const MAnweisung& a) {
        const std::uint32_t dann = neueMarke();
        const std::uint32_t sonst = neueMarke();
        pruefe(pflicht(a.wert), dann, sonst);
        sprung(Befehlsart::MARKE, dann);
        block(a.koerper);
        if (a.sonst.empty()) {
            sprung(Befehlsart::MARKE, sonst);
            return;
        }
        const std::uint32_t ende = neueMarke();
        sprung(Befehlsart::SPRUNG, ende);
        sprung(Befehlsart::MARKE, sonst);
        block(a.sonst);
        sprung(Befehlsart::MARKE, ende);
    }

    /** @brief Übersetzt eine Schleife. @param a Anweisung der Art SCHLEIFE. */
    void schleife(const MAnweisung& a) {
        const std::uint32_t anfang = neueMarke();
        const std::uint32_t weiter = neueMarke();
        const std::uint32_t pruefung = neueMarke();
        const std::uint32_t ende = neueMarke();
        if (a.kopfgeprueft) sprung(Befehlsart::SPRUNG, pruefung);
        sprung(Befehlsart::MARKE, anfang);
        schleifen_.push_back({weiter, ende});
        block(a.koerper);
        schleifen_.pop_back();
        sprung(Befehlsart::MARKE, weiter);
        block(a.schritt);
        sprung(Befehlsart::MARKE, pruefung);
        pruefe(pflicht(a.wert), anfang, ende);
        sprung(Befehlsart::MARKE, ende);
    }

    /** @brief Setzt das Ergebnis auf den Standardwert und verlässt die Funktion. */
    void gibStandardZurueck() {
        if (!ohneErgebnis_) setzeStandard(am(Ort::INDIREKT, rueckgabeslot_), quelle_.rueckgabe);
        befehl(Befehlsart::RUECKGABE);
    }

    /** @brief Übersetzt eine Rückgabe. @param a Anweisung der Art RUECKGABE. */
    void rueckgabe(const MAnweisung& a) {
        if (ohneErgebnis_) {
            if (a.wert) werteAus(*a.wert);
            befehl(Befehlsart::RUECKGABE);
            return;
        }
        if (!a.wert) {
            gibStandardZurueck();
            return;
        }
        befehl(Befehlsart::KOPIERE, {am(Ort::INDIREKT, rueckgabeslot_), eigenerWert(*a.wert)});
        befehl(Befehlsart::RUECKGABE);
    }

    /** @brief Wertet einen Ausdruck aus und verwirft das Ergebnis. @param a Ausdruck oder Bedingung. */
    void werteAus(const MAusdruck& a) {
        if (a.typ.art != TypArt::WAHRHEIT) {
            wert(a);
            return;
        }
        const std::uint32_t ende = neueMarke();
        pruefe(a, ende, ende);
        sprung(Befehlsart::MARKE, ende);
    }

    /** @brief Übersetzt eine Anweisung mit einer Liste als Ziel und einem Wert. @param name Symbol der Laufzeit. @param a Anweisung. @param mitAnzeige Übergibt zusätzlich den Anzeigetext. */
    void listenanweisung(const char* name, const MAnweisung& a, bool mitAnzeige = false) {
        const Operand liste = wert(pflicht(a.ziel));
        const MAusdruck& ausdruck = pflicht(a.wert);
        const bool aufrufFolgt = mitAnzeige && ruftAuf(pflicht(a.anzeige));
        std::vector<Operand> operanden{liste, gesichert(wert(ausdruck), ausdruck, aufrufFolgt)};
        if (mitAnzeige) operanden.push_back(wert(pflicht(a.anzeige)));
        rufe(name, std::move(operanden));
    }

    /** @brief Übersetzt eine Anweisung. @param a Anweisung. */
    void anweisung(const MAnweisung& a) {
        switch (a.art) {
        case MAnweisungArt::ANLEGEN: setzeStandard(variablenslot(a.variable), variable(a.variable).typ); return;
        case MAnweisungArt::ZUWEISEN: zuweisung(a); return;
        case MAnweisungArt::REFERENZ:
            // Beide Slots zeigen danach auf dasselbe Objekt; der Garbage Collector hält es auch
            // dann am Leben, wenn die Quelle ihren Gültigkeitsbereich verlässt (REQ-SYN-03).
            befehl(Befehlsart::KOPIERE, {variablenslot(a.variable), wert(pflicht(a.wert))});
            return;
        case MAnweisungArt::AUSGEBEN: {
            const MAusdruck& w = pflicht(a.wert);
            rufe("deu_ausgabe", {wert(w), zahl(w.typ.element), zahl(a.modus)});
            return;
        }
        case MAnweisungArt::EINGEBEN: eingabe(a); return;
        case MAnweisungArt::LISTE_ANHAENGEN:
            if (pflicht(a.wert).typ.art == TypArt::LISTE) {
                const Operand liste = wert(pflicht(a.ziel));
                rufe("deu_liste_anhaengen_liste", {liste, wert(*a.wert), zahl(a.warnen)});
                return;
            }
            listenanweisung("deu_liste_anhaengen", a);
            return;
        case MAnweisungArt::LISTE_ENTFERNE_WERT: listenanweisung("deu_liste_entferne_wert", a, true); return;
        case MAnweisungArt::LISTE_ENTFERNE_POSITION: listenanweisung("deu_liste_entferne_position", a); return;
        case MAnweisungArt::LISTE_ENTFERNE_LETZTES: rufe("deu_liste_entferne_letztes", {wert(pflicht(a.ziel))}); return;
        case MAnweisungArt::LISTE_LEEREN: rufe("deu_liste_leeren", {wert(pflicht(a.ziel))}); return;
        case MAnweisungArt::DATEI_SCHREIBEN: {
            const Operand name = gesichert(wert(pflicht(a.anzeige)), *a.anzeige, ruftAuf(pflicht(a.wert)));
            rufe("deu_datei_schreiben", {name, wert(*a.wert), zahl(a.anhaengen ? 1 : 0)});
            return;
        }
        case MAnweisungArt::AUSWERTEN: werteAus(pflicht(a.wert)); return;
        case MAnweisungArt::WENN: verzweigung(a); return;
        case MAnweisungArt::SCHLEIFE: schleife(a); return;
        case MAnweisungArt::WEITER:
        case MAnweisungArt::ABBRUCH:
            if (schleifen_.empty()) vertragsbruch("Schleifensteuerung außerhalb einer Schleife");
            sprung(Befehlsart::SPRUNG, a.art == MAnweisungArt::WEITER ? schleifen_.back().weiter : schleifen_.back().abbruch);
            return;
        case MAnweisungArt::RUECKGABE: rueckgabe(a); return;
        case MAnweisungArt::PROGRAMMENDE: rufe("deu_programmende", {}); return;
        case MAnweisungArt::LAUFZEITFEHLER:
            rufe("deu_laufzeitfehler", {zahl(a.fehler), a.anzeige ? wert(*a.anzeige) : Operand{}});
            return;
        }
        vertragsbruch("unbekannte Anweisung");
    }

    Programmbau& programm_;
    const semantik::Funktion& quelle_;
    ZcFunktion funktion_;
    std::map<semantik::VariableId, Operand> lokale_;
    std::vector<Schleifenziele> schleifen_;
    bool ohneErgebnis_ = false;   ///< Hauptprogramm oder void.
    std::uint32_t rueckgabeslot_ = 0;
    std::uint32_t belegt_ = 0;
};

} // namespace

/**
 * @brief Übersetzt das Hauptprogramm und alle davon erreichbaren Funktionen.
 *
 * Namen werden nicht übernommen (REQ-MOD-05). Nie aufgerufene Funktionen
 * fehlen im Ergebnis.
 * @param modell Fehlerfreies Modell.
 * @return Zwischencode; Funktion 0 ist das Hauptprogramm.
 * @throws std::runtime_error wenn das Modell dem Vertrag in Modell.hpp widerspricht.
 */
ZcModul erzeugeZwischencode(const semantik::Modell& modell) {
    Programmbau programm(modell);
    for (std::size_t i = 0; const semantik::Funktion* quelle = programm.quelle(i); ++i) {
        programm.modul.funktionen.push_back(Funktionsbau(programm, *quelle).uebersetze(i == 0));
    }
    return std::move(programm.modul);
}

} // namespace deutsch::codegen
