/**
 * @file Wortschatz.cpp
 * @brief Wortlisten aus Synonyme.md und der EBNF.
 */
#include "deutsch/lexer/Wortschatz.hpp"

#include <algorithm>
#include <array>
#include <string>

#include "deutsch/quelle/Utf8.hpp"

namespace deutsch::lexer {
namespace {

using std::string_view_literals::operator""sv;

// EBNF "article".
constexpr std::array ARTIKEL = {"der"sv, "die"sv,  "das"sv,   "den"sv,   "dem"sv,  "des"sv,
                                "ein"sv, "eine"sv, "einen"sv, "einem"sv, "einer"sv};

// EBNF "pronoun". Annahme: "ihre", "ihrer", "seine" und "seiner" gehören dazu. Die EBNF zählt sie nicht auf,
// die Phrasen verwenden sie aber ("… ihre Liste", "… seine Liste"), und REQ-LEX-02 nennt die Pronomen nur als Beispiele.
constexpr std::array PRONOMEN = {"ihr"sv,    "ihre"sv,   "ihren"sv,  "ihrem"sv, "ihrer"sv, "ihres"sv, "sein"sv, "seine"sv,
                                 "seinen"sv, "seinem"sv, "seiner"sv, "seines"sv, "er"sv,   "sie"sv,   "es"sv,   "sich"sv};

// Synonyme.md, Abschnitt 8.
constexpr std::array WERTNOMEN_ZAHL = {"Alter"sv, "Größe"sv, "Gewicht"sv, "Reichweite"sv, "Zahl"sv,
                                       "Länge"sv, "Höhe"sv,  "Menge"sv,   "Anzahl"sv,     "Betrag"sv};
constexpr std::array WERTNOMEN_TEXT = {"Name"sv, "Namen"sv,       "Eingabe"sv,  "Titel"sv, "Spruch"sv,
                                       "Satz"sv, "Bezeichnung"sv, "Wortlaut"sv, "Text"sv};
constexpr std::array WERTNOMEN_JEDER = {"Wert"sv,   "Ergebnis"sv,    "Inhalt"sv,
                                        "Angabe"sv, "Information"sv, "Stand"sv};

// Synonyme.md, Abschnitt 12 (abschließende Liste, ohne die Wertnomen "Text" und "Zahl").
constexpr std::array SCHLUESSELNOMEN = {
    "Anmerkung"sv,     "Array"sv,      "Arrays"sv,     "Auskunft"sv,         "Buchstabe"sv,
    "Buchstaben"sv,    "Differenz"sv,  "Faktor"sv,     "Feld"sv,             "Feldern"sv,
    "Funktion"sv,      "Ganzzahl"sv,   "Ganzzahlen"sv, "Gleitkommazahl"sv,   "Gleitkommazahlen"sv,
    "Jahr"sv,          "Jahre"sv,      "Kilo"sv,       "Kopf"sv,             "Liste"sv,
    "Modul"sv,         "Negative"sv,   "Parameter"sv,  "Position"sv,         "Produkt"sv,
    "Programm"sv,      "Quotient"sv,   "Quotienten"sv, "Referenz"sv,         "Schleife"sv,
    "Schritt"sv,       "Schritte"sv,   "Stelle"sv,     "Schleifendurchgang"sv, "Struktur"sv,
    "Summe"sv,         "Texte"sv,      "Variable"sv,   "Variablen"sv,        "Zahlen"sv,
    "Zeichenkette"sv,  "Zeichenketten"sv, "Zeile"sv};

// Annahme: REQ-LEX-01 nennt Schlüsselwörter nur als Beispiele ("Wenn", "Solange", "Im"). Gemeint sind hier die
// Funktionswörter der Phrasen (Konjunktionen, Präpositionen, hinweisende und bezügliche Wörter). Verben und
// Operatoren sind laut REQ-LEX-01 eigene Klassen und nicht verboten, ebenso die Verbpartikel "Ab", "An", "Aus",
// "Auf" und "Zu": REQ-SYN-07 führt "Ab" ausdrücklich als automatischen Namen.
constexpr std::array SCHLUESSELWOERTER = {
    "als"sv,     "am"sv,     "bei"sv,      "beide"sv,    "bis"sv,     "dann"sv,    "dies"sv,    "diese"sv,
    "diesem"sv,  "diesen"sv, "dieser"sv,   "dieses"sv,   "durch"sv,   "falls"sv,   "für"sv,     "hier"sv,
    "im"sv,      "immer"sv,  "in"sv,       "insofern"sv, "mit"sv,     "nach"sv,    "nun"sv,     "nur"sv,
    "oder"sv,    "sofern"sv, "solange"sv,  "sonst"sv,    "um"sv,      "und"sv,     "vom"sv,     "von"sv,
    "was"sv,     "welche"sv, "welcher"sv,  "welches"sv,  "wenn"sv,    "wie"sv,     "wo"sv,      "wobei"sv,
    "zwischen"sv};

constexpr std::array ZAHLWOERTER = {"eins"sv,   "zwei"sv, "drei"sv, "vier"sv, "fünf"sv, "sechs"sv,
                                    "sieben"sv, "acht"sv, "neun"sv, "zehn"sv, "elf"sv,  "zwölf"sv};

// Ordinalzahlen 1 bis 12 ohne Flexionsendung (REQ-LEX-09).
constexpr std::array ORDINALSTAEMME = {"erst"sv,  "zweit"sv, "dritt"sv, "viert"sv, "fünft"sv, "sechst"sv,
                                       "siebt"sv, "acht"sv,  "neunt"sv, "zehnt"sv, "elft"sv,  "zwölft"sv};

constexpr std::array FLEXIONEN = {"e"sv, "en"sv, "er"sv, "es"sv, "em"sv};

// ISO 4217, Liste A.1 (aktuelle Codes einschließlich Fonds- und Sondercodes). Annahme: Auch die Codes von
// Währungen mit eigenem Symbol gelten ("EUR", "USD"); als Bezeichner wären sie ohnehin ungültig (REQ-LEX-01).
constexpr std::string_view ISO_4217 =
    "AED AFN ALL AMD AOA ARS AUD AWG AZN BAM BBD BDT BHD BIF BMD BND BOB BOV BRL BSD BTN BWP BYN BZD CAD CDF CHE CHF "
    "CHW CLF CLP CNY COP COU CRC CUP CVE CZK DJF DKK DOP DZD EGP ERN ETB EUR FJD FKP GBP GEL GHS GIP GMD GNF GTQ GYD "
    "HKD HNL HTG HUF IDR ILS INR IQD IRR ISK JMD JOD JPY KES KGS KHR KMF KPW KRW KWD KYD KZT LAK LBP LKR LRD LSL LYD "
    "MAD MDL MGA MKD MMK MNT MOP MRU MUR MVR MWK MXN MXV MYR MZN NAD NGN NIO NOK NPR NZD OMR PAB PEN PGK PHP PKR PLN "
    "PYG QAR RON RSD RUB RWF SAR SBD SCR SDG SEK SGD SHP SLE SOS SRD SSP STN SVC SYP SZL THB TJS TMT TND TOP TRY TTD "
    "TWD TZS UAH UGX USD USN UYI UYU UYW UZS VED VES VND VUV WST XAF XAG XAU XBA XBB XBC XBD XCD XCG XDR XOF XPD XPF "
    "XPT XSU XTS XUA XXX YER ZAR ZMW ZWG ";

/** @brief Zusammenhängender Bereich von Codepoints. */
struct Bereich {
    char32_t von;   ///< Erster Codepoint.
    char32_t bis;   ///< Letzter Codepoint.
};

// Unicode 15.0, allgemeine Kategorie Sc (Synonyme.md, Abschnitt 10).
constexpr std::array WAEHRUNGSSYMBOLE = {
    Bereich{0x24, 0x24},       Bereich{0xA2, 0xA5},       Bereich{0x58F, 0x58F},     Bereich{0x60B, 0x60B},
    Bereich{0x7FE, 0x7FF},     Bereich{0x9F2, 0x9F3},     Bereich{0x9FB, 0x9FB},     Bereich{0xAF1, 0xAF1},
    Bereich{0xBF9, 0xBF9},     Bereich{0xE3F, 0xE3F},     Bereich{0x17DB, 0x17DB},   Bereich{0x20A0, 0x20C0},
    Bereich{0xA838, 0xA838},   Bereich{0xFDFC, 0xFDFC},   Bereich{0xFE69, 0xFE69},   Bereich{0xFF04, 0xFF04},
    Bereich{0xFFE0, 0xFFE1},   Bereich{0xFFE5, 0xFFE6},   Bereich{0x11FDD, 0x11FE0}, Bereich{0x1E2FF, 0x1E2FF},
    Bereich{0x1ECB0, 0x1ECB0}};

/** @brief Ein Fragewort und seine Operation. */
struct Fragewort {
    std::string_view wort;      ///< Wort mit kleinem Anfangsbuchstaben.
    Frageoperation operation;   ///< Erfragte Operation.
};

// Synonyme.md, Abschnitt 9.
constexpr std::array FRAGEWOERTER = {Fragewort{"zusammen", Frageoperation::SUMME},
                                     Fragewort{"summe", Frageoperation::SUMME},
                                     Fragewort{"mal", Frageoperation::PRODUKT},
                                     Fragewort{"produkt", Frageoperation::PRODUKT},
                                     Fragewort{"mehr", Frageoperation::DIFFERENZ},
                                     Fragewort{"älter", Frageoperation::DIFFERENZ},
                                     Fragewort{"schwerer", Frageoperation::DIFFERENZ},
                                     Fragewort{"weniger", Frageoperation::DIFFERENZ},
                                     Fragewort{"jünger", Frageoperation::DIFFERENZ},
                                     Fragewort{"leichter", Frageoperation::DIFFERENZ},
                                     Fragewort{"differenz", Frageoperation::DIFFERENZ},
                                     Fragewort{"größer", Frageoperation::DIFFERENZ},
                                     Fragewort{"kleiner", Frageoperation::DIFFERENZ},
                                     Fragewort{"höher", Frageoperation::DIFFERENZ},
                                     Fragewort{"länger", Frageoperation::DIFFERENZ},
                                     Fragewort{"weiter", Frageoperation::DIFFERENZ},
                                     Fragewort{"stärker", Frageoperation::DIFFERENZ},
                                     Fragewort{"niedriger", Frageoperation::DIFFERENZ},
                                     Fragewort{"kürzer", Frageoperation::DIFFERENZ},
                                     Fragewort{"geringer", Frageoperation::DIFFERENZ},
                                     Fragewort{"schwächer", Frageoperation::DIFFERENZ},
                                     Fragewort{"faktor", Frageoperation::QUOTIENT},
                                     Fragewort{"wievielmal", Frageoperation::QUOTIENT},
                                     Fragewort{"quotient", Frageoperation::QUOTIENT},
                                     Fragewort{"geteilt", Frageoperation::QUOTIENT}};

/**
 * @brief Sucht ein Wort in einer Wortliste.
 * @param liste Liste.
 * @param wort Wort, genau wie in der Liste geschrieben.
 * @return true, wenn es enthalten ist.
 */
template <class Liste> bool enthaelt(const Liste& liste, std::string_view wort) {
    return std::find(liste.begin(), liste.end(), wort) != liste.end();
}

} // namespace

/** @brief Prüft auf einen Artikel der EBNF, auch mit großem Anfang. @param wort Wort. @return true bei einem Artikel. */
bool istArtikel(std::string_view wort) { return enthaelt(ARTIKEL, quelle::mitKleinemAnfang(wort)); }

/** @brief Prüft auf ein Pronomen der EBNF, auch mit großem Anfang. @param wort Wort. @return true bei einem Pronomen. */
bool istPronomen(std::string_view wort) { return enthaelt(PRONOMEN, quelle::mitKleinemAnfang(wort)); }

/**
 * @brief Liefert die Wortart eines reservierten Worts.
 * @param wort Wort wie im Quelltext (mit großem Anfangsbuchstaben).
 * @return Wortart oder nullopt, wenn das Wort als Name erlaubt ist. Ein Wertnomen
 *         zählt immer als WERTNOMEN, auch wenn es zusätzlich in einer Phrase steht.
 */
std::optional<Wortart> reservierteWortart(std::string_view wort) {
    if (wertnomenKategorie(wort)) {
        return Wortart::WERTNOMEN;
    }
    if (enthaelt(SCHLUESSELNOMEN, wort)) {
        return Wortart::SCHLUESSELNOMEN;
    }
    if (istArtikel(wort)) {
        return Wortart::ARTIKEL;
    }
    if (istPronomen(wort)) {
        return Wortart::PRONOMEN;
    }
    if (enthaelt(SCHLUESSELWOERTER, quelle::mitKleinemAnfang(wort))) {
        return Wortart::SCHLUESSELWORT;
    }
    return std::nullopt;
}

/** @brief Liefert die Kategorie eines Wertnomens. @param wort Wort. @return Kategorie oder nullopt. */
std::optional<WertnomenKategorie> wertnomenKategorie(std::string_view wort) {
    if (enthaelt(WERTNOMEN_ZAHL, wort)) {
        return WertnomenKategorie::NUR_ZAHLEN;
    }
    if (enthaelt(WERTNOMEN_TEXT, wort)) {
        return WertnomenKategorie::NUR_TEXT;
    }
    if (enthaelt(WERTNOMEN_JEDER, wort)) {
        return WertnomenKategorie::JEDER_TYP;
    }
    return std::nullopt;
}

/** @brief Liefert die Grundform eines Wertnomens (REQ-SYN-10). @param wort Wertnomen. @return Nominativ Singular ("Namen" → "Name"), sonst das Wort selbst. */
std::string grundform(std::string_view wort) {
    // "Namen" ist die einzige gebeugte Form in Synonyme.md, Abschnitt 8.
    return std::string(wort == "Namen" ? "Name"sv : wort);
}

/** @brief Liefert den Wert eines Zahlworts. @param wort "eins" bis "zwölf". @return 1 bis 12 oder nullopt. */
std::optional<int> zahlwortwert(std::string_view wort) {
    const auto stelle = std::find(ZAHLWOERTER.begin(), ZAHLWOERTER.end(), wort);
    if (stelle == ZAHLWOERTER.end()) {
        return std::nullopt;
    }
    return static_cast<int>(stelle - ZAHLWOERTER.begin()) + 1;
}

/**
 * @brief Liefert den Wert einer Ordinalzahl in jeder Flexionsform (REQ-LEX-09).
 * @param wort "erste" bis "zwölften" oder ab 13 Ziffern mit "te", "ten", "ter", "tes".
 * @return Ziffernfolge ("3", "13") oder nullopt.
 */
std::optional<std::string> ordinalwert(std::string_view wort) {
    for (std::size_t i = 0; i < ORDINALSTAEMME.size(); ++i) {
        if (wort.starts_with(ORDINALSTAEMME[i]) && enthaelt(FLEXIONEN, wort.substr(ORDINALSTAEMME[i].size()))) {
            return std::to_string(i + 1);
        }
    }
    const std::size_t ziffern = std::min(wort.find_first_not_of("0123456789"), wort.size());
    const std::string_view endung = wort.substr(ziffern);
    if (ziffern == 0 || !endung.starts_with('t') || !enthaelt(FLEXIONEN, endung.substr(1))) {
        return std::nullopt;
    }
    std::string_view zahl = wort.substr(0, ziffern);
    zahl.remove_prefix(std::min(zahl.find_first_not_of('0'), zahl.size()));
    // Bis zwölf werden Ordinalzahlen ausgeschrieben (REQ-LEX-09).
    if (zahl.size() < 2 || (zahl.size() == 2 && zahl < "13")) {
        return std::nullopt;
    }
    return std::string(zahl);
}

/** @brief Prüft auf eine Währungsangabe (Synonyme.md, Abschnitt 10). @param text Symbol der Kategorie Sc oder ISO-4217-Kürzel. @return true bei einer Währung. */
bool istWaehrung(std::string_view text) {
    if (text.size() == 3 && text.find(' ') == std::string_view::npos && ISO_4217.find(text) != std::string_view::npos) {
        return true;
    }
    const quelle::Zeichen zeichen = quelle::dekodiere(text, 0);
    return zeichen.laenge != 0 && zeichen.laenge == text.size() && istWaehrungssymbol(zeichen.wert);
}

/** @brief Prüft auf ein Währungssymbol. @param zeichen Codepoint. @return true bei Unicode-Kategorie Sc (Unicode 15.0). */
bool istWaehrungssymbol(char32_t zeichen) {
    return std::any_of(WAEHRUNGSSYMBOLE.begin(), WAEHRUNGSSYMBOLE.end(),
                       [zeichen](const Bereich& b) { return zeichen >= b.von && zeichen <= b.bis; });
}

/** @brief Prüft auf eine Einheit (REQ-SYN-17). @param text Text. @return true bei km, m, g, kilo, Kilo, Jahr, Jahre oder einer Währung. */
bool istEinheit(std::string_view text) {
    constexpr std::array EINHEITEN = {"km"sv, "m"sv, "g"sv, "kilo"sv, "Kilo"sv, "Jahr"sv, "Jahre"sv};
    return enthaelt(EINHEITEN, text) || istWaehrung(text);
}

/** @brief Gibt an, ob eine Einheit den Typ double festlegt (REQ-SYN-02). @param einheit Einheit. @return true außer bei Jahr und Jahre. */
bool einheitErgibtKommazahl(std::string_view einheit) { return einheit != "Jahr" && einheit != "Jahre"; }

/** @brief Liefert die Operation eines Frageworts (Synonyme.md, Abschnitt 9). @param wort Wort der Frage, Groß- und Kleinschreibung des Anfangs egal. @return Operation oder nullopt. */
std::optional<Frageoperation> fragewortOperation(std::string_view wort) {
    const std::string klein = quelle::mitKleinemAnfang(wort);
    for (const Fragewort& fragewort : FRAGEWOERTER) {
        if (fragewort.wort == klein) {
            return fragewort.operation;
        }
    }
    return std::nullopt;
}

/** @brief Schreibt eine Anzahl als Zahlwort. @param anzahl Anzahl ab 0. @return "zwei" bis "zwölf", sonst (auch 0 und 1) Ziffern bzw. "eins" bei 1. */
std::string anzahlAlsWort(std::size_t anzahl) {
    if (anzahl == 0 || anzahl > ZAHLWOERTER.size()) {
        return std::to_string(anzahl);
    }
    return std::string(ZAHLWOERTER[anzahl - 1]);
}

} // namespace deutsch::lexer
