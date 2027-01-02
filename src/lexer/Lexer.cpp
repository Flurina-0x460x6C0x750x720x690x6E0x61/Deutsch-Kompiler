/**
 * @file Lexer.cpp
 * @brief Handgeschriebener Scanner über Unicode-Codepoints.
 */
#include "deutsch/lexer/Lexer.hpp"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>

#include "deutsch/lexer/Wortschatz.hpp"
#include "deutsch/quelle/Utf8.hpp"

namespace deutsch::lexer {
namespace {

using quelle::Quellposition;
using quelle::Zeichen;

/** @brief Zusammengehörende Anführungszeichen (Abschnitt 3.3). */
struct Zitatpaar {
    Zitatart art;        ///< Art.
    char32_t oeffnend;   ///< Öffnendes Zeichen.
    char32_t schliessend;///< Schließendes Zeichen.
};

constexpr Zitatpaar ZITATPAARE[] = {{Zitatart::DOPPELT, U'"', U'"'},       {Zitatart::EINFACH, U'\'', U'\''},
                                    {Zitatart::AKUT, U'\u00B4', U'\u00B4'}, {Zitatart::GRAVIS, U'`', U'`'},
                                    {Zitatart::DEUTSCH, U'„', U'“'},       {Zitatart::GUILLEMET, U'»', U'«'}};

/** @brief Prüft auf eine Ziffer 0–9. @param z Codepoint. @return true bei einer Ziffer. */
bool istZiffer(char32_t z) { return z >= U'0' && z <= U'9'; }

/** @brief Prüft auf Leerraum (Leerzeichen, Tabulator, Zeilenumbruch). @param z Codepoint. @return true bei Leerraum. */
bool istLeerraum(char32_t z) { return z == U' ' || z == U'\t' || z == U'\n' || z == U'\r'; }

/** @brief Prüft auf ein Zeichen, das in einem Wort hinter dem ersten stehen darf (REQ-LEX-01). @param z Codepoint. @return true, wenn erlaubt. */
bool istWortzeichen(char32_t z) { return quelle::istKleinbuchstabe(z) || istZiffer(z) || z == U'_'; }

/** @brief Sucht das Paar zu einem öffnenden Anführungszeichen. @param z Codepoint. @return Paar oder nullptr. */
const Zitatpaar* zitatpaar(char32_t z) {
    const auto* ende = std::end(ZITATPAARE);
    const auto* treffer = std::find_if(std::begin(ZITATPAARE), ende, [z](const Zitatpaar& p) { return p.oeffnend == z; });
    return treffer == ende ? nullptr : treffer;
}

/** @brief Prüft auf ein öffnendes oder schließendes Anführungszeichen. @param z Codepoint. @return true bei einem Anführungszeichen. */
bool istAnfuehrungszeichen(char32_t z) { return zitatpaar(z) != nullptr || z == U'“' || z == U'«'; }

/**
 * @brief Prüft auf ein Satzzeichen, das erlaubt ist, aber in keiner Phrase vorkommt (REQ-FILE-05).
 *
 * Annahme: Als Satzzeichen gelten die im Deutschen üblichen; andere Sonderzeichen wie "%" oder "@" sind
 * außerhalb von Strings nicht erlaubt.
 * @param z Codepoint.
 * @return true bei einem solchen Zeichen.
 */
bool istSatzzeichenOhneBedeutung(char32_t z) {
    return std::u32string_view(U"!?;–—…“”‘’‚‹›«").find(z) != std::u32string_view::npos;
}

/** @brief Scanner für einen Text. */
class Scanner {
public:
    /**
     * @brief Bereitet das Lexen vor.
     * @param text Text.
     * @param anfang Stelle des ersten Zeichens.
     * @param sammler Erzeugt Meldungstexte.
     */
    Scanner(std::string_view text, Quellposition anfang, const diagnose::DiagnoseSammler& sammler)
        : text_(text), stelle_(anfang), sammler_(sammler),
          // Der Inhalt eines Zitats beginnt nie in Zeile 1, Spalte 1, weil davor das Anführungszeichen steht.
          // Daran erkennt der Lexer, ob die Ausnahme für Einrückungen gilt (REQ-LEX-02a).
          inZitat_(anfang.zeile != 1 || anfang.spalte != 1) {}

    /** @brief Zerlegt den ganzen Text. @return Token und Meldungen. */
    Lexergebnis lexe() {
        while (true) {
            leseLeerraum();
            if (amEnde()) {
                beginne(TokenArt::DATEIENDE);
                beende();
                break;
            }
            leseToken();
        }
        std::stable_sort(ergebnis_.meldungen.begin(), ergebnis_.meldungen.end(),
                         [](const auto& a, const auto& b) { return a.stelle < b.stelle; });
        return std::move(ergebnis_);
    }

private:
    std::string_view text_;
    std::size_t byte_ = 0;
    Quellposition stelle_;
    const diagnose::DiagnoseSammler& sammler_;
    bool inZitat_;
    Lexergebnis ergebnis_;
    Token token_;
    std::size_t tokenanfang_ = 0;
    bool leerraum_ = true;
    bool zeile_ = false;
    int platzhalter_ = 0;   ///< Anzahl offener spitzer und eckiger Klammern im Satz.

    /** @brief Gibt an, ob der Text zu Ende ist. @return true am Ende. */
    bool amEnde() const { return byte_ >= text_.size(); }

    /** @brief Liefert ein Zeichen, ohne es zu lesen. @param versatz Byteversatz ab der aktuellen Stelle. @return Codepoint; 0 am Ende. */
    char32_t sieh(std::size_t versatz = 0) const { return quelle::dekodiere(text_, byte_ + versatz).wert; }

    /** @brief Prüft, ob an einer Stelle der Text endet oder Leerraum steht. @param versatz Byteversatz ab der aktuellen Stelle. @return true am Ende oder bei Leerraum. */
    bool endeOderLeerraum(std::size_t versatz) const {
        return byte_ + versatz >= text_.size() || istLeerraum(sieh(versatz));
    }

    /** @brief Liest ein Zeichen und führt Zeile und Spalte nach; CRLF ist ein Zeilenumbruch (NFR-02). */
    void vor() {
        if (text_.substr(byte_).starts_with("\r\n")) {
            ++byte_;
        }
        if (text_[byte_] == '\n') {
            ++byte_;
            ++stelle_.zeile;
            stelle_.spalte = 1;
            return;
        }
        byte_ += quelle::dekodiere(text_, byte_).laenge;
        ++stelle_.spalte;
    }

    /** @brief Liest bis zu einem Byteversatz. @param ende Absoluter Versatz im Text. */
    void vorBis(std::size_t ende) {
        while (byte_ < ende) {
            vor();
        }
    }

    /** @brief Merkt eine Meldung vor. @param vorlage Vorlage. @param stelle Stelle. @param argumente Platzhalter. */
    void melde(std::string_view vorlage, Quellposition stelle, const diagnose::Argumente& argumente = {}) {
        ergebnis_.meldungen.push_back(sammler_.erzeuge(vorlage, stelle, argumente));
    }

    /** @brief Beginnt ein Token an der aktuellen Stelle. @param art Art. */
    void beginne(TokenArt art) {
        token_ = Token{};
        token_.art = art;
        token_.anfang = stelle_;
        token_.leerraumDavor = leerraum_;
        token_.zeileDavor = zeile_;
        tokenanfang_ = byte_;
    }

    /** @brief Schließt das Token an der aktuellen Stelle ab; ohne eigenen Text erhält es den Quelltext. */
    void beende() {
        token_.original = std::string(text_.substr(tokenanfang_, byte_ - tokenanfang_));
        if (token_.text.empty() && token_.art != TokenArt::ZITAT) {
            token_.text = token_.original;
        }
        ergebnis_.token.push_back(std::move(token_));
        leerraum_ = false;
        zeile_ = false;
    }

    /** @brief Liest Leerraum und meldet überzählige Zeichen (REQ-LEX-02a). */
    void leseLeerraum() {
        bool zeilenanfang = stelle_.spalte == 1;
        while (!amEnde()) {
            std::optional<Quellposition> ueberzaehlig;
            bool tabulator = false;
            for (bool erstes = true; sieh() == U' ' || sieh() == U'\t'; erstes = false) {
                if (!ueberzaehlig && (!erstes || sieh() == U'\t')) {
                    ueberzaehlig = stelle_;
                    tabulator = sieh() == U'\t';
                }
                leerraum_ = true;
                vor();
            }
            if (sieh() == U'\n' || text_.substr(byte_).starts_with("\r\n")) {
                // Leerraum am Zeilenende wird ignoriert.
                vor();
                leerraum_ = zeile_ = zeilenanfang = true;
                continue;
            }
            // Das Ende eines Blockinhalts ist kein Zeilenende, das Dateiende schon.
            const bool erlaubt = (amEnde() && !inZitat_) || (zeilenanfang && inZitat_);
            if (ueberzaehlig && !erlaubt) {
                melde(tabulator ? FEHLER_TABULATOR : FEHLER_ZU_VIELE_LEERZEICHEN, *ueberzaehlig);
            }
            return;
        }
    }

    /** @brief Liest ein Token oder eine Anmerkung; die aktuelle Stelle ist kein Leerraum und nicht das Ende. */
    void leseToken() {
        if (text_.substr(byte_).starts_with("Anmerkung:")) {
            leseAnmerkung();
            return;
        }
        const char32_t z = sieh();
        if (const Zitatpaar* paar = zitatpaar(z)) {
            leseZitat(*paar);
            return;
        }
        if (leseDateiname()) {
            return;
        }
        if (istZiffer(z) || (z == U'-' && istZiffer(sieh(1)))) {
            leseZahl();
            return;
        }
        if (quelle::istGrossbuchstabe(z) || quelle::istKleinbuchstabe(z)) {
            leseWort();
            return;
        }
        if (z == U'.') {
            lesePunkt();
            return;
        }
        if (istWaehrungssymbol(z)) {
            leseEinzelzeichen(TokenArt::EINHEIT);
            return;
        }
        leseSonstiges(z);
    }

    /** @brief Liest ein Token aus einem Zeichen. @param art Art. */
    void leseEinzelzeichen(TokenArt art) {
        beginne(art);
        vor();
        beende();
    }

    /** @brief Liest ein Satz-, Rechen- oder Klammerzeichen oder meldet ein nicht verwertbares Zeichen. @param z Aktuelles Zeichen. */
    void leseSonstiges(char32_t z) {
        static constexpr std::pair<char32_t, TokenArt> ZEICHEN[] = {
            {U',', TokenArt::KOMMA},        {U':', TokenArt::DOPPELPUNKT},   {U'+', TokenArt::PLUS},
            {U'-', TokenArt::MINUS},        {U'*', TokenArt::STERN},         {U'/', TokenArt::SCHRAEGSTRICH},
            {U'(', TokenArt::KLAMMER_AUF},  {U')', TokenArt::KLAMMER_ZU},    {U'<', TokenArt::SPITZ_AUF},
            {U'>', TokenArt::SPITZ_ZU},     {U'[', TokenArt::ECKIG_AUF},     {U']', TokenArt::ECKIG_ZU}};
        for (const auto& [zeichen, art] : ZEICHEN) {
            if (zeichen == z) {
                if (art == TokenArt::SPITZ_AUF || art == TokenArt::ECKIG_AUF) {
                    ++platzhalter_;
                } else if ((art == TokenArt::SPITZ_ZU || art == TokenArt::ECKIG_ZU) && platzhalter_ > 0) {
                    --platzhalter_;
                }
                leseEinzelzeichen(art);
                return;
            }
        }
        std::string anzeige(text_.substr(byte_, quelle::dekodiere(text_, byte_).laenge));
        if (istSatzzeichenOhneBedeutung(z)) {
            melde(FEHLER_SYNTAX, stelle_, {{"Grund", "Das Zeichen '" + anzeige + "' hat hier keine Bedeutung."}});
        } else {
            if (z < 0x20 || z == 0x7F) {
                // Steuerzeichen würden die Meldung unlesbar machen.
                char puffer[16];
                std::snprintf(puffer, sizeof puffer, "U+%04X", static_cast<unsigned>(z));
                anzeige = puffer;
            }
            melde(FEHLER_ZEICHEN_NICHT_ERLAUBT, stelle_, {{"Zeichen", anzeige}});
        }
        leseEinzelzeichen(TokenArt::FEHLER);
    }

    /** @brief Liest einen Punkt außerhalb eines Dateinamens; ohne folgenden Leerraum mit Meldung (REQ-LEX-04). */
    void lesePunkt() {
        if (!endeOderLeerraum(1)) {
            melde(FEHLER_SYNTAX, stelle_, {{"Grund", "Nach dem Punkt fehlt ein Leerzeichen."}});
        }
        platzhalter_ = 0;
        leseEinzelzeichen(TokenArt::PUNKT);
    }

    /**
     * @brief Liest ab einem öffnenden Anführungszeichen bis hinter das schließende; "\" schützt das folgende Zeichen.
     *
     * Meldet ein nicht geschlossenes Zitat an der Stelle des öffnenden Zeichens und liest dann bis zum Ende.
     * @param paar Anführungszeichen.
     * @return Byteversatz des schließenden Zeichens oder nullopt.
     */
    std::optional<std::size_t> ueberspringeZitat(const Zitatpaar& paar) {
        const Quellposition anfang = stelle_;
        vor();
        while (!amEnde()) {
            const char32_t z = sieh();
            if (z == paar.schliessend) {
                const std::size_t ende = byte_;
                vor();
                return ende;
            }
            vor();
            if (z == U'\\' && !amEnde()) {
                vor();
            }
        }
        melde(FEHLER_ANFUEHRUNGSZEICHEN_NICHT_GESCHLOSSEN, anfang, {{"Zeichen", quelle::kodiere(paar.oeffnend)}});
        return std::nullopt;
    }

    /** @brief Liest ein Zitat; der Inhalt bleibt roh. @param paar Anführungszeichen. */
    void leseZitat(const Zitatpaar& paar) {
        beginne(TokenArt::ZITAT);
        const std::size_t inhalt = byte_ + quelle::dekodiere(text_, byte_).laenge;
        token_.inhaltsanfang = stelle_;
        ++token_.inhaltsanfang.spalte;
        token_.zitatart = paar.art;
        if (const auto ende = ueberspringeZitat(paar)) {
            token_.text = std::string(text_.substr(inhalt, *ende - inhalt));
        } else {
            token_.art = TokenArt::FEHLER;
        }
        beende();
    }

    /** @brief Liest eine Anmerkung; sie erzeugt kein Token (REQ-LEX-07). */
    void leseAnmerkung() {
        vorBis(byte_ + std::string_view("Anmerkung:").size());
        while (sieh() == U' ' || sieh() == U'\t') {
            vor();
        }
        const Zitatpaar* paar = zitatpaar(sieh());
        if (paar == nullptr) {
            leseZeilenrest();
            return;
        }
        const std::uint32_t zeile = stelle_.zeile;
        if (!ueberspringeZitat(*paar)) {
            return;
        }
        if (sieh() == U'.' && endeOderLeerraum(1)) {
            vor();
        } else if (stelle_.zeile == zeile) {
            // Annahme: 'Anmerkung: "Emma" ist ein Name.' ist eine einzeilige Anmerkung, die mit einem Zitat beginnt
            // (EBNF REST_OF_LINE); der Punkt ist nur nach mehrzeiligen Anmerkungen Pflicht.
            leseZeilenrest();
        } else {
            melde(FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT, stelle_);
        }
    }

    /** @brief Liest bis vor den nächsten Zeilenumbruch oder bis zum Ende. */
    void leseZeilenrest() {
        while (!amEnde() && sieh() != U'\n' && !text_.substr(byte_).starts_with("\r\n")) {
            vor();
        }
    }

    /**
     * @brief Bestimmt das Ende einer Folge, die ein Dateiname sein könnte (REQ-LEX-05).
     *
     * Annahme: Außer Leerraum beenden auch Klammern und Anführungszeichen den Namen, ebenso ein Komma oder
     * Doppelpunkt am Ende; in einem Platzhalter ("<Mathe.A+Mathe.B>") auch Rechenzeichen, weil dort keine
     * Dateinamen stehen können.
     * @return Byteversatz hinter der Folge; ein abschließender Punkt gehört nicht mehr dazu.
     */
    std::size_t endeDerFolge() const {
        std::size_t i = byte_;
        while (i < text_.size()) {
            const Zeichen z = quelle::dekodiere(text_, i);
            if (z.wert == U'\\' && i + 1 < text_.size() && text_[i + 1] == ' ') {
                i += 2;
                continue;
            }
            const char32_t danach = quelle::dekodiere(text_, i + z.laenge).wert;
            const bool trennt = (z.wert == U',' || z.wert == U':') &&
                                (danach == 0 || istLeerraum(danach) || istAnfuehrungszeichen(danach));
            const bool rechnet = platzhalter_ > 0 && std::u32string_view(U"+-*/").find(z.wert) != std::u32string_view::npos;
            if (istLeerraum(z.wert) || istAnfuehrungszeichen(z.wert) || trennt || rechnet ||
                std::u32string_view(U"()<>[]").find(z.wert) != std::u32string_view::npos) {
                break;
            }
            i += z.laenge;
        }
        return i > byte_ && text_[i - 1] == '.' ? i - 1 : i;
    }

    /**
     * @brief Liest einen Dateinamen, Pfad oder qualifizierten Namen, falls hier einer steht (REQ-LEX-05).
     *
     * Ein Pfad ohne Dateiendung wird gemeldet und ergibt ein FEHLER-Token.
     * @return true, wenn ein Token gelesen wurde.
     */
    bool leseDateiname() {
        if (std::u32string_view(U",:+-*()<>[]").find(sieh()) != std::u32string_view::npos) {
            return false;
        }
        const std::size_t ende = endeDerFolge();
        const std::string_view folge = text_.substr(byte_, ende - byte_);
        if (folge.find('.') == std::string_view::npos) {
            return false;
        }
        const std::size_t trenner = folge.rfind('/');
        const std::string_view name = trenner == std::string_view::npos ? folge : folge.substr(trenner + 1);
        const std::size_t punkt = name.rfind('.');
        const bool hatEndung = punkt != std::string_view::npos && punkt + 1 < name.size();
        if (!hatEndung && trenner == std::string_view::npos) {
            return false;
        }
        beginne(hatEndung ? TokenArt::DATEINAME : TokenArt::FEHLER);
        for (std::size_t i = 0; i < folge.size(); ++i) {
            if (folge[i] == '\\' && i + 1 < folge.size() && folge[i + 1] == ' ') {
                continue;
            }
            token_.text += folge[i];
        }
        if (!hatEndung) {
            melde(FEHLER_SYNTAX, stelle_, {{"Grund", "Dem Dateinamen '" + std::string(folge) + "' fehlt die Dateiendung."}});
        }
        vorBis(ende);
        beende();
        return true;
    }

    /** @brief Liest Ziffern. @return Gelesene Ziffern; leer, wenn hier keine steht. */
    std::string leseZiffern() {
        std::string ziffern;
        while (istZiffer(sieh())) {
            ziffern += text_[byte_];
            vor();
        }
        return ziffern;
    }

    /**
     * @brief Bestimmt, ob eine Zahl mit Exponent eine Gleitkommazahl ist (REQ-LEX-03).
     * @param nachkommastellen Anzahl der geschriebenen Nachkommastellen.
     * @param negativ Der Exponent trägt ein Minus.
     * @param exponent Ziffern des Exponenten.
     * @return true, wenn der Exponent kleiner als 0 ist oder nach dem Verschieben Nachkommastellen übrig bleiben.
     */
    static bool istKommazahlMitExponent(std::size_t nachkommastellen, bool negativ, std::string_view exponent) {
        exponent.remove_prefix(std::min(exponent.find_first_not_of('0'), exponent.size()));
        if (negativ && !exponent.empty()) {
            return true;
        }
        const std::string stellen = nachkommastellen == 0 ? "" : std::to_string(nachkommastellen);
        return stellen.size() != exponent.size() ? stellen.size() > exponent.size() : stellen > exponent;
    }

    /** @brief Liest ein Zahl-Literal oder eine Ordinalzahl aus Ziffern und danach eine direkt angehängte Einheit. */
    void leseZahl() {
        beginne(TokenArt::ZAHL);
        std::string zahl;
        if (sieh() == U'-') {
            zahl = "-";
            vor();
        }
        zahl += leseZiffern();
        if (zahl[0] != '-' && ordinalendung()) {
            token_.art = TokenArt::WORT_KLEIN;
            while (quelle::istKleinbuchstabe(sieh())) {
                vor();
            }
            beende();
            return;
        }
        std::size_t kommas = 0;
        std::size_t nachkommastellen = 0;
        while (sieh() == U',' && istZiffer(sieh(1))) {
            vor();
            const std::string ziffern = leseZiffern();
            zahl += (kommas++ == 0 ? "," : "") + ziffern;
            nachkommastellen += ziffern.size();
        }
        token_.istKommazahl = kommas > 0;
        if (sieh() == U'e' || sieh() == U'E') {
            const bool vorzeichen = sieh(1) == U'-' || sieh(1) == U'+';
            if (istZiffer(sieh(vorzeichen ? 2 : 1))) {
                const bool negativ = sieh(1) == U'-';
                zahl += text_.substr(byte_, vorzeichen ? 2 : 1);
                vorBis(byte_ + (vorzeichen ? 2 : 1));
                const std::string exponent = leseZiffern();
                zahl += exponent;
                token_.istKommazahl = istKommazahlMitExponent(nachkommastellen, negativ, exponent);
            }
        }
        token_.text = zahl;
        if (kommas > 1) {
            melde(WARNUNG_ZAHL_MIT_MEHREREN_KOMMAS, token_.anfang,
                  {{"Zahl mit mehreren Kommas", std::string(text_.substr(tokenanfang_, byte_ - tokenanfang_))},
                   {"Zahl mit nur einem Komma", zahl}});
        }
        beende();
        leseAngehaengteEinheit();
    }

    /** @brief Prüft, ob hier "te", "ten", "ter", "tes" oder "tem" als ganzes Wort folgt. @return true bei einer Ordinalendung. */
    bool ordinalendung() const {
        const std::string_view wort = text_.substr(byte_, buchstabenfolge());
        return wort == "te" || wort == "ten" || wort == "ter" || wort == "tes" || wort == "tem";
    }

    /** @brief Misst die Folge aus Buchstaben, Ziffern und "_" ab hier. @return Länge in Bytes. */
    std::size_t buchstabenfolge() const {
        std::size_t laenge = 0;
        while (istWortzeichen(sieh(laenge)) || quelle::istGrossbuchstabe(sieh(laenge))) {
            laenge += quelle::dekodiere(text_, byte_ + laenge).laenge;
        }
        return laenge;
    }

    /** @brief Liest eine Einheit, die ohne Leerraum an einer Zahl steht (REQ-LEX-03); andere Zeichen bleiben stehen. */
    void leseAngehaengteEinheit() {
        const std::size_t laenge = buchstabenfolge();
        if (laenge > 0 && istEinheit(text_.substr(byte_, laenge))) {
            beginne(TokenArt::EINHEIT);
            vorBis(byte_ + laenge);
            beende();
        }
    }

    /** @brief Liest ein Wort oder ein Währungskürzel (REQ-LEX-01, Synonyme.md Abschnitt 10). */
    void leseWort() {
        const std::size_t folge = buchstabenfolge();
        if (folge == 3 && istWaehrung(text_.substr(byte_, folge))) {
            beginne(TokenArt::EINHEIT);
            vorBis(byte_ + folge);
            beende();
            return;
        }
        beginne(quelle::istGrossbuchstabe(sieh()) ? TokenArt::WORT_GROSS : TokenArt::WORT_KLEIN);
        do {
            vor();
        } while (istWortzeichen(sieh()));
        beende();
    }
};

} // namespace

/**
 * @brief Zerlegt einen Text in Token.
 *
 * Anmerkungen (REQ-LEX-07) erzeugen kein Token. Gemeldet werden: verbotene
 * Zeichen, überzählige Leerzeichen, Tabulatoren, nicht geschlossene
 * Anführungszeichen, Zahlen mit mehreren Kommas und Satzzeichen, die in der
 * Grammatik nicht vorkommen ("!", "?", ";" …: FEHLER_SYNTAX und ein Token
 * FEHLER). "anfang" mit Zeile 1 und Spalte 1 bedeutet eine ganze Datei, jede
 * andere Stelle einen Block, in dem Einrückung erlaubt ist (REQ-LEX-02a).
 * Ein Minus direkt vor einer Ziffer gehört immer zur Zahl. Zitate werden nicht
 * ausgewertet; ihren Inhalt deutet der Parser (Abschnitt 3.3). Ein mit "\"
 * geschütztes Anführungszeichen beendet ein Zitat nicht.
 * @param text Ganzer Dateiinhalt oder Inhalt eines Blocks.
 * @param anfang Stelle des ersten Zeichens im Quelltext.
 * @param sammler Dient nur zum Erzeugen der Meldungstexte; es wird nichts aufgenommen.
 * @return Token und vorgemerkte Meldungen.
 */
Lexergebnis lexe(std::string_view text, quelle::Quellposition anfang, const diagnose::DiagnoseSammler& sammler) {
    return Scanner(text, anfang, sammler).lexe();
}

} // namespace deutsch::lexer
