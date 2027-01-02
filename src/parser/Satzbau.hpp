#ifndef SATZBAU_HPP
#define SATZBAU_HPP
/**
 * @file Satzbau.hpp
 * @brief Baut aus den Token eines Blocks die Anweisungen des AST.
 */
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "Phrasenabgleich.hpp"
#include "deutsch/ast/Ast.hpp"
#include "deutsch/diagnose/DiagnoseSammler.hpp"

namespace deutsch::parser {

/** @brief Umgebung eines Blocks; bestimmt, welche Anweisungen erlaubt sind. */
struct Kontext {
    bool oberste = true;       ///< Oberste Ebene der Datei.
    bool inFunktion = false;   ///< In einem Funktionskörper, auch in dessen Blöcken.
    bool inSchleife = false;   ///< In einem Schleifenkörper.
};

/** @brief Verwendung eines Namens; steht in den Meldungen zu verbotenen Wörtern. */
enum class Rolle { VARIABLE, FUNKTION, STRUKTUR };

/** @brief Ergebnis eines Blocks. */
struct Blockergebnis {
    ast::Anweisungen anweisungen;   ///< Anweisungen bis höchstens zum Programm- bzw. Funktionsende.
    bool hatEndpunkt = false;       ///< Endet mit "Das Programm endet hier.".
};

/** @brief Parst einen Block. */
class Satzbau {
public:
    /**
     * @brief Bereitet das Parsen eines Blocks vor.
     * @param sammler Erzeugt Meldungstexte; aufgenommen wird nichts.
     * @param kontext Umgebung des Blocks.
     */
    Satzbau(const diagnose::DiagnoseSammler& sammler, Kontext kontext) : sammler_(sammler), kontext_(kontext) {}

    /** @brief Parst einen ganzen Block. @param text Inhalt. @param anfang Stelle des ersten Zeichens. @return Anweisungen. */
    Blockergebnis parse(std::string_view text, quelle::Quellposition anfang);
    /** @brief Liefert alle Meldungen, auch die übernommenen des Lexers. @return Meldungen. */
    std::vector<diagnose::Diagnose>& meldungen() { return meldungen_; }

    // --- Für die Regeln der Anweisungen ---

    /** @brief Liefert den aktuellen Satz. @return Satz. */
    const Satz& satz() const { return satz_; }
    /** @brief Liefert die Umgebung. @return Kontext. */
    const Kontext& kontext() const { return kontext_; }
    /** @brief Liefert die Stelle eines Tokens. @param i Index. @return Stelle. */
    quelle::Quellposition stelle(std::size_t i) const { return satz_[i].anfang; }
    /** @brief Liefert die Stelle, an der die laufende Anweisung beginnt. @return Stelle. */
    quelle::Quellposition anweisungsanfang() const { return stelle(anweisung_.anfang); }
    /** @brief Merkt eine Meldung vor. @param vorlage Makro aus Fehlermeldungen.hpp. @param wo Stelle. @param argumente Platzhalter. */
    void melde(std::string_view vorlage, quelle::Quellposition wo, const diagnose::Argumente& argumente = {});
    /** @brief Merkt einen Syntaxfehler vor. @param wo Stelle. @param grund Satz, der den Grund nennt. */
    void meldeSyntax(quelle::Quellposition wo, const std::string& grund);
    /** @brief Erhöht das hinterste erreichte Token. @param i Index. */
    void erreicht(std::size_t i) { weitester_ = i > weitester_ ? i : weitester_; }
    /** @brief Lässt alle Meldungen des Lexers ab einem Token weg (REQ-SEM-07). @param i Index. */
    void ignoriereAb(std::size_t i) { ignoriertAb_ = i; }
    /** @brief Sucht ein Wort in der laufenden Anweisung. @param wort Wort. @return true, wenn es vorkommt. */
    bool enthaelt(std::string_view wort) const;
    /** @brief Liefert die Stelle eines Worts in der laufenden Anweisung. @param wort Wort. @return Stelle oder der Anfang der Anweisung. */
    quelle::Quellposition stelleVon(std::string_view wort) const;

    /** @brief Baut einen Namen und meldet verbotene oder kleingeschriebene. @param i Index des Namens. @param rolle Verwendung. @return Name. */
    ast::Name name(std::size_t i, Rolle rolle = Rolle::VARIABLE);
    /** @brief Baut einen Namen aus einem Bereich mit oder ohne Artikel. @param b Bereich. @param rolle Verwendung. @return Name. */
    ast::Name name(Bereich b, Rolle rolle = Rolle::VARIABLE) { return name(b.ende - 1, rolle); }
    /**
     * @brief Baut ein Subjekt, für das der AST einen einzelnen Namen und jede andere Form getrennt führt (REQ-LEX-09).
     * @param b Bereich eines Subjekts. @param einzeln Erhält den Namen; bleibt sonst leer.
     * @param andere Erhält ein Pronomen oder ein Plural-Subjekt ("X und Y", "die zwei", "beide"); bleibt bei einem Namen leer.
     */
    void nameOderSubjekt(Bereich b, ast::Name& einzeln, std::optional<ast::Subjekt>& andere);
    /**
     * @brief Meldet ein Plural-Subjekt bei einer Anweisung, die nur ein einzelnes Subjekt haben kann, und legt dann einen FEHLER-Knoten an.
     * @param b Bereich des Subjekts. @param grund Satz, der den Grund nennt. @param aus Erhält den Knoten.
     * @return true, wenn das Subjekt im Plural steht.
     */
    bool lehnePluralAb(Bereich b, const std::string& grund, ast::Anweisungen& aus);
    /** @brief Baut einen Feldnamen und meldet verbotene. @param b Bereich. @param struktur Strukturname für die Meldung. @return Name. */
    ast::Name feldname(Bereich b, const std::string& struktur);
    /** @brief Baut einen Parameternamen aus einem Zitat. @param i Index des Zitats. @return Name; leer nach einer Meldung. */
    ast::Name parametername(std::size_t i);
    /** @brief Baut einen Wert (EBNF value, operand). @param b Bereich eines Treffers. @return Ausdruck. */
    ast::AusdruckPtr wert(Bereich b);
    /** @brief Baut eine Zahl. @param i Index. @param negativ Kehrt das Vorzeichen um ("minus 3"). @return Ausdruck. */
    std::unique_ptr<ast::ZahlAusdruck> zahl(std::size_t i, bool negativ = false);
    /** @brief Baut einen String mit Escape-Sequenzen und Platzhaltern. @param i Index des Zitats. @return Ausdruck. */
    std::unique_ptr<ast::TextAusdruck> text(std::size_t i);
    /** @brief Baut eine Rechnung; Punkt vor Strich, sonst von links nach rechts (REQ-SYN-14). @param b Bereich. @return Ausdruck. */
    ast::AusdruckPtr rechnung(Bereich b);
    /** @brief Liefert die Operation eines Rechenzeichens. @param glied Glied der Rechnung. @return Operation. */
    ast::Rechenart rechenart(const Rechenglied& glied) const;
    /** @brief Baut den Operanden eines Rechenglieds. @param glied Glied. @return Ausdruck. */
    ast::AusdruckPtr operand(const Rechenglied& glied);
    /** @brief Baut einen Elementzugriff oder Feldzugriff. @param b Bereich. @return ELEMENT oder FELD. */
    ast::AusdruckPtr element(Bereich b);
    /** @brief Baut den Zugriff auf ein Array-Feld. @param b Bereich einer Feldangabe (RF). @param array Array. @return ELEMENT. */
    std::unique_ptr<ast::ElementAusdruck> arrayfeld(Bereich b, ast::Name array);
    /** @brief Wandelt eine Ordinalzahl oder Position um. @param b Bereich. @return ZAHL oder NAME; nullptr bei leerem Bereich. */
    ast::AusdruckPtr position(Bereich b);
    /** @brief Baut ein Subjekt. @param b Bereich. @return Subjekt. */
    ast::Subjekt subjekt(Bereich b);
    /** @brief Liefert ein einzelnes Wort als Text, z. B. Einheit oder Wertnomen. @param b Bereich. @return Text; leer bei leerem Bereich. */
    std::string wort(Bereich b) const { return b.laenge() == 0 ? std::string() : satz_[b.ende - 1].text; }
    /** @brief Baut eine Bedingung. @param b Bereich. @return Bedingung oder nullptr, wenn der Bereich keine ist. */
    ast::BedingungPtr bedingung(Bereich b);
    /** @brief Parst ein Zitat als Block. @param i Index des Zitats. @param kontext Umgebung. @return Anweisungen. */
    ast::Anweisungen block(std::size_t i, Kontext kontext);

private:
    /** @brief Parst einen Satz und merkt Meldungen vor. @param b Bereich ohne Punkt. @param aus Erhält die Anweisungen. */
    void parseSatz(Bereich b, ast::Anweisungen& aus);
    /** @brief Parst einen Satz mit Zeilenumbruch darin möglichst weit, ohne Folgemeldungen. @param b Bereich. @param aus Erhält die Anweisungen. */
    void rette(Bereich b, ast::Anweisungen& aus);
    /** @brief Parst einen Satz ohne Prüfung der Zeilen. @param b Bereich. @param aus Erhält die Anweisungen. @return true, wenn der Satz gültig aufgebaut ist. */
    bool parseInhalt(Bereich b, ast::Anweisungen& aus);
    /** @brief Parst "Wenn …". @param b Bereich. @param aus Erhält die Anweisung. @return true bei gültigem Aufbau. */
    bool parseWenn(Bereich b, ast::Anweisungen& aus);
    /** @brief Parst "Solange …, Körper" oder "Körper, solange …". @param b Bereich. @param solange Index von "solange". @param aus Erhält die Anweisung. @return true bei gültigem Aufbau. */
    bool parseSchleife(Bereich b, std::size_t solange, ast::Anweisungen& aus);
    /** @brief Parst einen Block oder eine einzelne Aktion. @param b Bereich. @param inSchleife Die Aktion ist ein Schleifenkörper. @param aus Erhält die Anweisungen. @return true bei gültigem Aufbau. */
    bool parseAktion(Bereich b, bool inSchleife, ast::Anweisungen& aus);
    /** @brief Parst eine Bedingung und meldet Fehler. @param b Bereich. @return Bedingung oder nullptr nach einer Meldung. */
    ast::BedingungPtr verlangeBedingung(Bereich b);
    /** @brief Parst mit "und" verbundene Anweisungen. @param b Bereich. @param aus Erhält die Anweisungen. @return true bei einem Treffer. */
    bool parseFolge(Bereich b, ast::Anweisungen& aus);
    /** @brief Parst genau eine Anweisung über die Regeln. @param b Bereich. @param alsAktion Einzelne Aktion: Inversion ist erlaubt, dafür nicht jede Anweisung. @param aus Erhält die Anweisungen. @return true bei einem Treffer. */
    bool parseEinfach(Bereich b, bool alsAktion, ast::Anweisungen& aus);
    /**
     * @brief Führt einen Versuch erst streng und dann nachsichtig durch; scheitert beides, entsteht ein Syntaxfehler.
     * @param b Bereich für die Meldung. @param versuch Liefert true bei Erfolg.
     * @return true bei Erfolg.
     */
    bool versuche(Bereich b, const std::function<bool()>& versuch);
    /** @brief Merkt den Syntaxfehler zum hintersten erreichten Token vor. @param b Bereich. */
    void meldeUnpassend(Bereich b);
    /** @brief Meldet eine nicht geschlossene Klammer. @param b Bereich. @return true, wenn eine gefunden wurde. */
    bool pruefeKlammern(Bereich b);
    /** @brief Sucht ein Komma, das eine Bedingung beendet. @param b Bereich ab der Bedingung. @return Index oder b.ende. */
    std::size_t bedingungsende(Bereich b) const;
    /** @brief Parst eine Bedingung aus mit "und" verbundenen Teilen. @param b Bereich. @return Bedingung oder nullptr. */
    ast::BedingungPtr undBedingung(Bereich b);
    /** @brief Parst einen Vergleich oder eine Klammer. @param b Bereich. @return Bedingung oder nullptr. */
    ast::BedingungPtr vergleich(Bereich b);

    const diagnose::DiagnoseSammler& sammler_;
    Kontext kontext_;
    Satz satz_;
    Bereich anweisung_;
    std::vector<diagnose::Diagnose> meldungen_;
    std::size_t weitester_ = 0;
    std::size_t ignoriertAb_ = 0;   ///< 0 = nichts ignorieren.
    std::uint32_t satznummer_ = 0;
};

/** @brief Baut aus einem Treffer Anweisungen; false verwirft den Treffer und die nächste Regel ist an der Reihe. */
using Bauweise = bool (*)(Satzbau&, const Treffer&, int, ast::Anweisungen&);

/** @brief Eine Phrase und ihre Bedeutung. */
struct Regel {
    std::string_view muster;    ///< Muster nach Phrasenabgleich.hpp.
    Bauweise bau;               ///< Baut die Anweisung.
    int wert = 0;               ///< Zusatz für bau, z. B. die Operation.
    bool alsAktion = true;      ///< Darf ohne Block in Verzweigungen und Schleifen stehen (EBNF single_loop_action, loop_control).
};

/** @brief Regeln für Import, Einstiegspunkt, Programm- und Funktionsende sowie Funktionen. @return Regeln. */
std::span<const Regel> regelnFunktionen();
/** @brief Regeln für Zuweisungen, Deklarationen, Strukturen und Arrays. @return Regeln. */
std::span<const Regel> regelnZuweisungen();
/** @brief Regeln für Berechnungen und Zufallszahlen. @return Regeln. */
std::span<const Regel> regelnBerechnungen();
/** @brief Regeln für Ausgabe, Eingabe und Dialog. @return Regeln. */
std::span<const Regel> regelnDialog();
/** @brief Regeln für Listen. @return Regeln. */
std::span<const Regel> regelnListen();
/** @brief Regeln für Bewegung, Schleifensteuerung und Dateien. @return Regeln. */
std::span<const Regel> regelnBewegung();

/** @brief Legt eine Anweisung an der Stelle der laufenden Anweisung an und hängt sie an. @tparam T Knotentyp. @param b Satzbau. @param aus Ziel. @return Neuer Knoten. */
template <class T> T& neu(Satzbau& b, ast::Anweisungen& aus) {
    auto knoten = std::make_unique<T>(b.anweisungsanfang());
    T& verweis = *knoten;
    aus.push_back(std::move(knoten));
    return verweis;
}

} // namespace deutsch::parser
#endif // SATZBAU_HPP
