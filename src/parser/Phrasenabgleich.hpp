#ifndef PHRASENABGLEICH_HPP
#define PHRASENABGLEICH_HPP
/**
 * @file Phrasenabgleich.hpp
 * @brief Abgleich von Mehrwortphrasen mit Platzhaltern (REQ-LEX-10).
 *
 * Aufbau eines Musters (Teile durch Leerzeichen getrennt):
 *  - `wort` oder `a|b|c`   eines dieser Wörter,
 *  - `!sagt|ruft`          finites Verb; die Pluralformen gelten automatisch, sie verlangen ein
 *                          Plural-Subjekt und die Singularformen ein einzelnes Subjekt; alle so
 *                          bezeichneten Verben eines Musters stehen im selben Numerus,
 *  - `~werden|wird`        finites Verb ohne Prüfung des Numerus,
 *  - `, : * ( )`           Satzzeichen,
 *  - `[ … ]`               wahlfreier Teil, auch verschachtelt,
 *  - `{W}` oder `{W:a}`    Satzteil der Art W, abrufbar unter dem Buchstaben a (ohne Angabe der
 *                          kleingeschriebene erste Buchstabe der Art).
 * Pronomen, die das Muster nicht nennt, werden übersprungen (REQ-LEX-02).
 */
#include <array>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "Satz.hpp"

namespace deutsch::parser {

/** @brief Arten von Satzteilen in Mustern; der Kommentar nennt die Schreibweise im Muster. */
enum class Teilart {
    SUBJEKT,        ///< S: Variable, "er", "die zwei", "beide" oder "A und B", auch mit Artikel.
    AENDERUNGSZIEL, ///< Q: wie S oder ein einzelnes Element (EBNF modify_target).
    ZUWEISUNGSZIEL, ///< T: wie S oder ein Element nach element_ref (array_write, list_write).
    NAME,           ///< N: Name, auch mit Artikel.
    BEZEICHNER,     ///< B: Name ohne Artikel.
    MODULNAME,      ///< M: Bibliothekname, auch reservierte Wörter.
    FELDNAME,       ///< FN: Feldname.
    WERT,           ///< W: EBNF value.
    OPERAND,        ///< OP: EBNF operand.
    RECHNUNG,       ///< C: Werte mit mindestens einem Rechenzeichen, ohne Klammern.
    ZAHL,           ///< L: Zahl-Literal oder Zahlwort.
    POSITION,       ///< P: Zahl oder Name.
    ORDINALZAHL,    ///< O: Ordinalzahl.
    EINHEIT,        ///< E: Einheit oder Währung.
    WERTNOMEN,      ///< K: Wertnomen.
    AUSGABEINHALT,  ///< I: Wertnomen mit oder ohne Pronomen, Feld nach Pronomen, Zahl, Feldzugriff, Ergebnis.
    ZEICHENKETTE,   ///< Z: Zitat; nach einem Doppelpunkt nur mit Leerzeichen davor.
    TEXT_ODER_NAME, ///< ZN: Zitat oder Name.
    DATEI,          ///< D: Dateiname.
    ARTIKEL,        ///< ART: Artikel.
    ARGUMENTE,      ///< R: EBNF argument_list.
    WERTELISTE,     ///< LL: EBNF list_literal.
    SUMMANDEN,      ///< LU: Werte, durch Komma oder "und" getrennt, auch mit mehreren "und" und mit "diese zwei Zahlen"; in Funktionen auch ohne Trennzeichen.
    FELDANGABE,     ///< RF: EBNF field_ref.
    ELEMENT,        ///< EL: EBNF element_ref.
    LISTENNAME,     ///< X: Pronomen oder Name.
    ERGEBNIS,       ///< ER: "das Ergebnis", "die Summe" …
    DIES_ERGEBNIS,  ///< DR: "diese Summe", "dieses Produkt" …
    VERGLEICHSWORT, ///< V: "größer", "jünger" …
    REST            ///< REST: alles bis zum Ende, mindestens ein Token.
};

/** @brief Ein Teil eines übersetzten Musters. */
struct Musterteil {
    enum class Art { WORT, ZEICHEN, FANG } art = Art::WORT;   ///< Art.
    std::vector<std::string> woerter;                         ///< WORT: Alternativen.
    std::vector<std::string> plural;                          ///< WORT: zusätzliche Pluralformen.
    bool finit = false;                                       ///< WORT: finites Verb (für die Inversion).
    bool numerus = false;                                     ///< WORT: Numerus wird geprüft.
    TokenArt zeichen = TokenArt::KOMMA;                       ///< ZEICHEN: Tokenart.
    Teilart teilart = Teilart::WERT;                          ///< FANG: Art des Satzteils.
    char buchstabe = 'w';                                     ///< FANG: Name.
};
/** @brief Muster ohne wahlfreie Teile. */
using Muster = std::vector<Musterteil>;

/** @brief Ergebnis eines Abgleichs. */
struct Treffer {
    std::array<Bereich, 26> fang{};   ///< Satzteile nach Buchstaben; leer, wenn nicht vorhanden.
    int numerus = 0;                  ///< 0 ungeprüft, 1 Singular, 2 Plural.
    /** @brief Liefert einen Satzteil. @param c Buchstabe. @return Bereich, leer, wenn nicht vorhanden. */
    const Bereich& operator[](char c) const { return fang[static_cast<std::size_t>(c - 'a')]; }
    /** @brief Prüft, ob ein Satzteil vorhanden ist. @param c Buchstabe. @return true, wenn vorhanden. */
    bool hat(char c) const { return (*this)[c].laenge() > 0; }
};

/** @brief Übersetzt ein Muster. @param text Muster in der oben beschriebenen Schreibweise. @return Alle Varianten der wahlfreien Teile, die längsten zuerst. */
std::vector<Muster> uebersetze(std::string_view text);
/** @brief Stellt das finite Verb vor das Subjekt (Inversion, z. B. "sagt Anna ihren Wert"). @param muster Muster, das mit dem Subjekt beginnt. @return Umgestelltes Muster oder ein leeres, wenn an zweiter Stelle kein finites Verb steht. */
Muster umgestellt(const Muster& muster);

/**
 * @brief Gleicht einen Bereich vollständig mit einem Muster ab.
 * @param s Satz. @param bereich Bereich, der genau passen muss. @param muster Muster. @param treffer Erhält die Satzteile.
 * @param mitPronomen Pronomen, die das Muster nicht nennt, werden übersprungen (REQ-LEX-02).
 * @param weitester Wird auf das hinterste erreichte Token erhöht (für Fehlermeldungen); darf nullptr sein.
 * @return true bei einem Treffer.
 */
bool passt(const Satz& s, Bereich bereich, const Muster& muster, Treffer& treffer, std::size_t* weitester = nullptr, bool mitPronomen = true);

/**
 * @brief Bestimmt, wo ein Satzteil enden kann.
 * @param s Satz. @param art Art. @param anfang Erstes Token. @param grenze Hinter dem letzten erlaubten Token.
 * @return Mögliche Enden, die längsten zuerst.
 */
std::vector<std::size_t> enden(const Satz& s, Teilart art, std::size_t anfang, std::size_t grenze);

/** @brief Muster eines zusammengesetzten Satzteils (RF oder EL). @param art FELDANGABE oder ELEMENT. @return Muster. */
const std::vector<Muster>& untermuster(Teilart art);

/** @brief Prüft auf ein Rechenzeichen oder Rechenwort (EBNF calc_op). @param s Satz. @param i Index. @return true bei einer Operation. */
bool istRechenzeichen(const Satz& s, std::size_t i);

/** @brief Ein Operand einer Rechnung ohne Klammern samt der Operation davor. */
struct Rechenglied {
    std::size_t zeichen = 0;        ///< Token der Operation; beim ersten Glied ohne Bedeutung.
    Bereich operand;                ///< Operand.
    bool minusInZahl = false;       ///< Das Minuszeichen der Operation steckt im Zahl-Token ("Emma -2").
};
/** @brief Zerlegt eine Rechnung in Glieder. @param s Satz. @param bereich Bereich. @return Glieder in geschriebener Reihenfolge; leer, wenn der Bereich keine Folge von Werten und Rechenzeichen ist. */
std::vector<Rechenglied> zerlegeRechnung(const Satz& s, Bereich bereich);

/** @brief Ein Wert einer Aufzählung. */
struct Aufzaehlungsglied {
    Bereich wert;             ///< Wert.
    std::size_t fuer = 0;     ///< Index des Namens nach "für" oder 0.
    bool istDiese = false;    ///< "diese [zwei] Zahlen" oder "diese [zwei] Texte" statt eines Werts (nur LU).
};
/** @brief Zerlegt eine Aufzählung (R, LL oder LU) in ihre Werte. @param s Satz. @param bereich Bereich eines Treffers. @param summanden true bei LU: In Funktionskörpern darf das Trennzeichen fehlen. @return Glieder in geschriebener Reihenfolge; leer, wenn der Bereich keine Aufzählung ist. */
std::vector<Aufzaehlungsglied> zerlegeAufzaehlung(const Satz& s, Bereich bereich, bool summanden = false);

/** @brief Sucht die schließende Klammer eines Platzhalters. @param s Satz. @param auf Index der öffnenden. @param grenze Ende der Suche. @return Index der schließenden oder grenze. */
std::size_t platzhalterende(const Satz& s, std::size_t auf, std::size_t grenze);

} // namespace deutsch::parser
#endif // PHRASENABGLEICH_HPP
