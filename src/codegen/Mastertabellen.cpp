/**
 * @file Mastertabellen.cpp
 * @brief Liest die Master-Tabellen und erzeugt die Werte-Arrays (REQ-SEM-03).
 */
#include "deutsch/codegen/Mastertabellen.hpp"

#include <algorithm>
#include <array>
#include <string_view>
#include <type_traits>
#include <utility>

#include "deutsch/quelle/Quelldatei.hpp"
#include "deutsch/quelle/Utf8.hpp"

namespace deutsch::codegen {
namespace {

constexpr std::string_view LEERRAUM = " \t\r"; // "\r" kommt vor, wenn die Tabelle mit Windows-Zeilenenden gespeichert ist
constexpr std::int64_t GROSSER_EXPONENT = 1'000'000'000; // ab hier ist jeder Wert ohnehin außerhalb jedes Bereichs

/** @brief Zerlegte Zahl einer Tabelle: Ziffern mal 10^(exponent - Nachkommastellen). */
struct Tabellenzahl {
    bool negativ = false;               ///< Ein Minus steht davor.
    std::string_view vorne;             ///< Ziffern vor dem Dezimaltrenner.
    std::string_view hinten;            ///< Ziffern nach dem Dezimaltrenner.
    std::int64_t exponent = 0;          ///< Exponent, betragsmäßig auf GROSSER_EXPONENT begrenzt.

    /** @brief Liefert eine Ziffer der Zahl ohne Dezimaltrenner. @param i Stelle ab 0, kleiner als vorne.size() + hinten.size(). @return Ziffer 0 bis 9. */
    unsigned ziffer(std::size_t i) const {
        const char zeichen = i < vorne.size() ? vorne[i] : hinten[i - vorne.size()];
        return static_cast<unsigned>(zeichen - '0');
    }
    /** @brief Zählt die Ziffern. @return Anzahl vor und nach dem Dezimaltrenner. */
    std::size_t ziffern() const { return vorne.size() + hinten.size(); }
    /** @brief Zählt führende Nullen. @return Anzahl; gleich ziffern(), wenn die Zahl 0 ist. */
    std::size_t fuehrendeNullen() const {
        std::size_t i = 0;
        while (i < ziffern() && ziffer(i) == 0) {
            ++i;
        }
        return i;
    }
    /** @brief Prüft auf eine Kommazahl nach REQ-LEX-03. @return true, wenn nach dem Verschieben des Kommas geschriebene Nachkommastellen übrig bleiben. */
    bool istKommazahl() const { return static_cast<std::int64_t>(hinten.size()) > exponent; }
};

/** @brief Nimmt führende Ziffern von einem Text. @param text Text; verliert die Ziffern. @return Ziffern, möglicherweise keine. */
std::string_view nimmZiffern(std::string_view& text) {
    const std::size_t ende = std::min(text.find_first_not_of("0123456789"), text.size());
    const std::string_view ziffern = text.substr(0, ende);
    text.remove_prefix(ende);
    return ziffern;
}

/** @brief Liest eine Zahl in der Schreibweise der Master-Tabellen. @param text Inhalt einer Spalte. @param zahl Ergebnis. @return false, wenn der Text keine Zahl ist. */
bool liesZahl(std::string_view text, Tabellenzahl& zahl) {
    zahl = {};
    if (text.starts_with('-')) {
        zahl.negativ = true;
        text.remove_prefix(1);
    }
    zahl.vorne = nimmZiffern(text);
    if (zahl.vorne.empty()) {
        return false;
    }
    if (text.starts_with(',') || text.starts_with('.')) {
        text.remove_prefix(1);
        zahl.hinten = nimmZiffern(text);
        if (zahl.hinten.empty()) {
            return false;
        }
    }
    if (text.starts_with('e') || text.starts_with('E')) {
        text.remove_prefix(1);
        const bool minus = text.starts_with('-');
        if (minus || text.starts_with('+')) {
            text.remove_prefix(1);
        }
        const std::string_view ziffern = nimmZiffern(text);
        if (ziffern.empty()) {
            return false;
        }
        for (const char zeichen : ziffern) {
            zahl.exponent = std::min(zahl.exponent * 10 + (zeichen - '0'), GROSSER_EXPONENT);
        }
        if (minus) {
            zahl.exponent = -zahl.exponent;
        }
    }
    return text.empty();
}

/** @brief Prüft, ob ein Text einen Buchstaben enthält. @param text UTF-8-Text. @return true bei einem lateinischen, griechischen oder kyrillischen Buchstaben. */
bool enthaeltBuchstaben(std::string_view text) {
    for (std::size_t i = 0; i < text.size();) {
        const quelle::Zeichen z = quelle::dekodiere(text, i);
        const char32_t w = z.wert;
        if (quelle::istGrossbuchstabe(w) || quelle::istKleinbuchstabe(w) ||
            (w >= 0xC0 && w <= 0x52F && w != 0xD7 && w != 0xF7 && !(w >= 0x2B0 && w <= 0x36F))) {
            return true;
        }
        i += z.laenge;
    }
    return false;
}

/** @brief Berechnet den Wert einer Ganzzahl. @param zahl Ganzzahl nach REQ-LEX-03. @param wert Ergebnis von 0 bis 2^255 - 1. @return false außerhalb dieses Bereichs. */
bool ganzzahlwert(const Tabellenzahl& zahl, deu::Ganzzahl& wert) {
    wert = {};
    const std::size_t nullen = zahl.fuehrendeNullen();
    if (nullen == zahl.ziffern()) {
        return true; // 0, auch "-0"
    }
    const std::int64_t angehaengt = zahl.exponent - static_cast<std::int64_t>(zahl.hinten.size());
    const std::int64_t stellen = static_cast<std::int64_t>(zahl.ziffern() - nullen) + angehaengt;
    if (zahl.negativ || stellen > 77) { // 2^255 - 1 hat 77 Stellen
        return false;
    }
    for (std::int64_t i = 0; i < stellen; ++i) {
        const std::size_t stelle = nullen + static_cast<std::size_t>(i);
        std::uint64_t uebertrag = stelle < zahl.ziffern() ? zahl.ziffer(stelle) : 0;
        for (std::uint64_t& wort : wert.w) {
            // Mit 10 multiplizieren in zwei Hälften zu 32 Bit, damit kein größerer Typ nötig ist.
            const std::uint64_t unten = (wort & 0xFFFFFFFFU) * 10 + uebertrag;
            const std::uint64_t oben = (wort >> 32U) * 10 + (unten >> 32U);
            wort = (oben << 32U) | (unten & 0xFFFFFFFFU);
            uebertrag = oben >> 32U;
        }
        if (uebertrag != 0) {
            return false;
        }
    }
    return (wert.w[3] >> 63U) == 0;
}

/** @brief Berechnet den Wert eines Bruchs. @param zahl Zahl. @param text Dieselbe Zahl wie geschrieben. @param wert Ergebnis zwischen 0 und 1. @return false, wenn die Zahl nicht größer als 0 und kleiner als 1 ist. */
bool bruchwert(const Tabellenzahl& zahl, std::string_view text, deu::Kommazahl& wert) {
    const std::size_t nullen = zahl.fuehrendeNullen();
    const std::int64_t vorKomma =
        static_cast<std::int64_t>(zahl.vorne.size()) - static_cast<std::int64_t>(nullen) + zahl.exponent;
    if (zahl.negativ || nullen == zahl.ziffern() || vorKomma > 0) {
        return false;
    }
    std::string mitKomma(text);
    std::replace(mitKomma.begin(), mitKomma.end(), '.', ',');
    if (deu::liesKommazahl(wert, mitKomma.data(), mitKomma.size()) != deu::Zahlstatus::OK) {
        return false;
    }
    // Annahme: Ein Bruch, der beim Umwandeln in 256 Bit zu 0 oder 1 wird, liegt auch nicht im Bereich.
    const deu::Kommazahl null = deu::alsKommazahl(deu::ganzzahlAus(0));
    const deu::Kommazahl eins = deu::alsKommazahl(deu::ganzzahlAus(1));
    return deu::vergleiche(wert, null) > 0 && deu::vergleiche(wert, eins) < 0;
}

/**
 * @brief Prüft eine Master-Tabelle und erzeugt ihr Werte-Array.
 * @tparam T deu::Ganzzahl für die Ganzzahl-Tabelle, deu::Kommazahl für die Gleitkomma-Tabelle.
 */
template <class T> class Tabelle {
public:
    /** @brief Liest die Datei. @param ordner Ordner der Tabelle. @param sammler Erhält die Fehler. */
    Tabelle(const std::string& ordner, diagnose::DiagnoseSammler& sammler) : sammler_(sammler) {
        quelle::Ladeergebnis ergebnis =
            quelle::ladeDatei(ordner + "/Mastertabelle_" + std::string(NAME) + ".txt");
        ladefehler_ = ergebnis.fehler;
        inhalt_ = std::move(ergebnis.bytes);
        // Annahme: Wie bei Quelldateien (REQ-FILE-06) darf ein UTF-8-BOM am Anfang stehen.
        text_ = inhalt_;
        if (text_.starts_with("\xEF\xBB\xBF")) {
            text_.remove_prefix(3);
        }
    }

    /** @brief Prüft, ob die Datei gelesen wurde, aber keinen Eintrag enthält. @return true bei einer leeren Tabelle. */
    bool istLeer() const {
        return ladefehler_ == quelle::Ladefehler::KEINER &&
               text_.find_first_not_of(" \t\r\n") == std::string_view::npos;
    }

    /** @brief Prüft die Tabelle, meldet alle Fehler und erzeugt das Werte-Array. @param startindex Erster Index, kleiner als MASTERTABELLE_EINTRAEGE. @return Werte in Zyklusreihenfolge; leer bei einem Fehler. */
    std::vector<T> erzeuge(std::size_t startindex) {
        if (ladefehler_ != quelle::Ladefehler::KEINER) {
            melde(ladefehler_ == quelle::Ladefehler::FEHLT ? FEHLER_MASTERTABELLE_FEHLT
                                                           : FEHLER_MASTERTABELLE_KEINE_LESERECHTE);
            return {};
        }
        if (istLeer()) {
            melde(FEHLER_MASTERTABELLE_LEER);
            return {};
        }
        if (const std::size_t anzahl = zaehleEintraege(); anzahl != MASTERTABELLE_EINTRAEGE) {
            fehlerhaft_ = true;
            melde(FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE, {{"Anzahl", std::to_string(anzahl)}});
        }
        werte_.resize(MASTERTABELLE_EINTRAEGE);
        spruenge_.resize(MASTERTABELLE_EINTRAEGE);
        ersteZeile_.assign(MASTERTABELLE_EINTRAEGE, 0);
        fuerJedeZeile([this](std::size_t nummer, std::string_view zeile) { pruefeZeile(nummer, zeile); });
        return fehlerhaft_ ? std::vector<T>() : folgeZyklus(startindex);
    }

private:
    static constexpr bool GANZZAHL = std::is_same_v<T, deu::Ganzzahl>;
    static constexpr std::string_view NAME = GANZZAHL ? "Ganzzahl" : "Gleitkommazahl";

    /** @brief Meldet einen Fehler dieser Tabelle. @param vorlage Makro aus Fehlermeldungen.hpp. @param argumente Platzhalter außer dem Tabellennamen. */
    void melde(std::string_view vorlage, diagnose::Argumente argumente = {}) {
        argumente.emplace_back("Ganzzahl/Gleitkommazahl", std::string(NAME));
        sammler_.meldeOhneStelle(vorlage, argumente);
    }

    /** @brief Meldet einen Fehler in einer Zeile. @param vorlage Makro. @param zeile Zeilennummer ab 1. @param argumente Übrige Platzhalter. */
    void meldeZeile(std::string_view vorlage, std::size_t zeile, diagnose::Argumente argumente = {}) {
        fehlerhaft_ = true;
        argumente.emplace_back("Zeile", std::to_string(zeile));
        melde(vorlage, std::move(argumente));
    }

    /** @brief Ruft eine Funktion für jede nicht leere Zeile auf. @param funktion Erhält Zeilennummer ab 1 und Inhalt. */
    template <class F> void fuerJedeZeile(F funktion) const {
        std::string_view rest = text_;
        for (std::size_t nummer = 1; !rest.empty(); ++nummer) {
            const std::size_t ende = std::min(rest.find('\n'), rest.size());
            const std::string_view zeile = rest.substr(0, ende);
            rest.remove_prefix(std::min(ende + 1, rest.size()));
            if (zeile.find_first_not_of(LEERRAUM) != std::string_view::npos) {
                funktion(nummer, zeile);
            }
        }
    }

    /** @brief Zählt die Einträge. @return Anzahl der nicht leeren Zeilen. */
    std::size_t zaehleEintraege() const {
        std::size_t anzahl = 0;
        fuerJedeZeile([&anzahl](std::size_t, std::string_view) { ++anzahl; });
        return anzahl;
    }

    /** @brief Prüft eine Zeile, meldet höchstens ihren ersten Fehler und übernimmt ihre Werte. @param nummer Zeilennummer. @param zeile Inhalt. */
    void pruefeZeile(std::size_t nummer, std::string_view zeile) {
        std::array<std::string_view, 3> spalten;
        std::size_t anzahl = 0;
        for (std::size_t i = zeile.find_first_not_of(LEERRAUM); i != std::string_view::npos;) {
            const std::size_t ende = std::min(zeile.find_first_of(LEERRAUM, i), zeile.size());
            if (anzahl < spalten.size()) {
                spalten[anzahl] = zeile.substr(i, ende - i);
            }
            ++anzahl;
            i = zeile.find_first_not_of(LEERRAUM, ende);
        }
        if (anzahl != spalten.size()) {
            meldeZeile(FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN, nummer,
                       {{"wenige/viele", anzahl < spalten.size() ? "wenige" : "viele"},
                        {"Anzahl", std::to_string(anzahl)}});
            return;
        }

        std::array<Tabellenzahl, 3> zahlen;
        bool buchstabe = false;
        bool sonderzeichen = false;
        std::size_t index = MASTERTABELLE_EINTRAEGE;
        std::size_t erste = 0;
        for (std::size_t i = 0; i < spalten.size(); ++i) {
            if (!liesZahl(spalten[i], zahlen[i])) {
                (enthaeltBuchstaben(spalten[i]) ? buchstabe : sonderzeichen) = true;
            } else if (i == 0 && !zahlen[i].istKommazahl() && liesIndex(zahlen[i], index)) {
                // Das erste Vorkommen zählt auch, wenn die Zeile selbst einen anderen Fehler hat.
                erste = ersteZeile_[index];
                if (erste == 0) {
                    ersteZeile_[index] = nummer;
                }
            }
        }
        if (buchstabe || sonderzeichen) {
            meldeZeile(buchstabe ? FEHLER_MASTERTABELLE_BUCHSTABE : FEHLER_MASTERTABELLE_SONDERZEICHEN, nummer);
            return;
        }
        constexpr std::array<std::string_view, 3> SPALTENNAMEN = {"Index", "Sprung-Index", "Wert"};
        for (std::size_t i = 0; i < (GANZZAHL ? 3U : 2U); ++i) {
            if (zahlen[i].istKommazahl()) {
                meldeZeile(FEHLER_MASTERTABELLE_KOMMAZAHL, nummer,
                           {{"Index/Sprung-Index/Wert", std::string(SPALTENNAMEN[i])}});
                return;
            }
        }
        std::size_t sprung = 0;
        if (index == MASTERTABELLE_EINTRAEGE || !liesIndex(zahlen[1], sprung)) {
            meldeZeile(FEHLER_MASTERTABELLE_INDEX_AUSSERHALB, nummer);
            return;
        }
        T wert{};
        if (!liesWert(zahlen[2], spalten[2], wert)) {
            meldeZeile(GANZZAHL ? FEHLER_MASTERTABELLE_GANZZAHL_WERT_AUSSERHALB
                                : FEHLER_MASTERTABELLE_GLEITKOMMA_WERT_AUSSERHALB,
                       nummer);
            return;
        }
        if (erste != 0) {
            meldeZeile(FEHLER_MASTERTABELLE_DOPPELTER_INDEX, nummer,
                       {{"Index", std::string(spalten[0])}, {"Zeile des ersten Vorkommens", std::to_string(erste)}});
            return;
        }
        spruenge_[index] = sprung;
        werte_[index] = wert;
    }

    /** @brief Liest einen Index. @param zahl Ganzzahl. @param index Ergebnis. @return false außerhalb von 0 bis 250000 (Ergebnis unverändert). */
    static bool liesIndex(const Tabellenzahl& zahl, std::size_t& index) {
        deu::Ganzzahl wert;
        if (!ganzzahlwert(zahl, wert) || (wert.w[1] | wert.w[2] | wert.w[3]) != 0 ||
            wert.w[0] >= MASTERTABELLE_EINTRAEGE) {
            return false;
        }
        index = wert.w[0];
        return true;
    }

    /** @brief Liest den Wert einer Zeile. @param zahl Zahl. @param text Dieselbe Zahl wie geschrieben. @param wert Ergebnis. @return false außerhalb des Bereichs der Tabelle. */
    static bool liesWert(const Tabellenzahl& zahl, std::string_view text, T& wert) {
        if constexpr (GANZZAHL) {
            static_cast<void>(text);
            return ganzzahlwert(zahl, wert);
        } else {
            return bruchwert(zahl, text, wert);
        }
    }

    /** @brief Folgt den Sprung-Indizes durch die Tabelle. @param startindex Erster Index. @return Werte in Zyklusreihenfolge; leer nach der Meldung, wenn nicht alle Einträge einen einzigen Zyklus bilden. */
    std::vector<T> folgeZyklus(std::size_t startindex) {
        std::vector<int> besucht(MASTERTABELLE_EINTRAEGE, -1);
        std::vector<T> ergebnis;
        ergebnis.reserve(MASTERTABELLE_EINTRAEGE);
        std::size_t index = startindex;
        while (besucht[index] == -1) {
            besucht[index] = 1;
            ergebnis.push_back(werte_[index]);
            index = spruenge_[index];
        }
        if (index != startindex || ergebnis.size() != MASTERTABELLE_EINTRAEGE) {
            melde(FEHLER_MASTERTABELLE_MEHRERE_ZYKLEN);
            return {};
        }
        return ergebnis;
    }

    diagnose::DiagnoseSammler& sammler_;
    quelle::Ladefehler ladefehler_ = quelle::Ladefehler::KEINER;
    std::string inhalt_;
    std::string_view text_;                ///< Inhalt ohne Byte Order Mark.
    std::vector<T> werte_;                 ///< Wert je Index.
    std::vector<std::size_t> spruenge_;    ///< Sprung-Index je Index.
    std::vector<std::size_t> ersteZeile_;  ///< Zeile des ersten Vorkommens je Index, 0 = noch keine.
    bool fehlerhaft_ = false;              ///< Ein Fehler in Anzahl oder Zeilen wurde gemeldet.
};

} // namespace

/** @brief Prüft beide Master-Tabellen und erzeugt die Werte-Arrays. @param ordner Ordner der Tabellen. @param startwert Zeitabhängiger Wert. @param sammler Erhält die Fehler. @return Je 250001 Werte oder leere Arrays, wenn ein Fehler gemeldet wurde. */
WerteArrays erzeugeWerteArrays(const std::string& ordner, std::uint64_t startwert, diagnose::DiagnoseSammler& sammler) {
    Tabelle<deu::Ganzzahl> ganzzahlen(ordner, sammler);
    Tabelle<deu::Kommazahl> brueche(ordner, sammler);
    if (ganzzahlen.istLeer() && brueche.istLeer()) {
        sammler.meldeOhneStelle(FEHLER_MASTERTABELLEN_BEIDE_LEER);
        return {};
    }
    const std::size_t startindex = startwert % MASTERTABELLE_EINTRAEGE;
    WerteArrays arrays;
    arrays.ganzzahlen = ganzzahlen.erzeuge(startindex);
    arrays.brueche = brueche.erzeuge(startindex);
    if (arrays.ganzzahlen.empty() || arrays.brueche.empty()) {
        return {};
    }
    return arrays;
}

} // namespace deutsch::codegen
