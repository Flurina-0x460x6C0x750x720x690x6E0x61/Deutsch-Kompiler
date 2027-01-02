/**
 * @file DialogAnalyse.cpp
 * @brief Erkennt die erfragte Rechnung in einer Frage (REQ-SEM-01, Synonyme.md Abschnitt 9).
 */
#include "DialogAnalyse.hpp"

#include <string>
#include <string_view>

#include "deutsch/lexer/Wortschatz.hpp"
#include "deutsch/quelle/Utf8.hpp"

namespace deutsch::semantik {
namespace {

/** @brief Merkt sich die vorrangige der nacheinander genannten Operationen. */
class Vorrang {
public:
    /** @brief Nimmt die nächste genannte Operation auf. @param op Operation. */
    void nenne(ast::Rechenart op) {
        if (!beste_ || (istPunktrechnung(op) && !istPunktrechnung(*beste_))) {
            beste_ = op;
        }
    }

    /** @brief Liefert die geltende Operation. @return Operation oder nullopt, wenn keine genannt wurde. */
    std::optional<ast::Rechenart> ergebnis() const { return beste_; }

private:
    /** @brief Prüft auf Multiplikation oder Division. @param op Operation. @return true bei Produkt oder Quotient. */
    static bool istPunktrechnung(ast::Rechenart op) {
        return op == ast::Rechenart::PRODUKT || op == ast::Rechenart::QUOTIENT;
    }

    std::optional<ast::Rechenart> beste_;
};

/** @brief Nennt alle Operationen eines Ausdrucks in geschriebener Reihenfolge. @param ausdruck Ausdruck. @param vorrang Nimmt die Operationen auf. */
void nenneOperationen(const ast::Ausdruck& ausdruck, Vorrang& vorrang) {
    if (ausdruck.art == ast::AusdrucksArt::NEGATION) {
        if (const auto& negation = ast::als<ast::NegationAusdruck>(ausdruck); negation.operand) {
            nenneOperationen(*negation.operand, vorrang);
        }
        return;
    }
    if (ausdruck.art != ast::AusdrucksArt::RECHNUNG) {
        return;
    }
    const auto& rechnung = ast::als<ast::RechnungAusdruck>(ausdruck);
    if (rechnung.links) {
        nenneOperationen(*rechnung.links, vorrang);
    }
    vorrang.nenne(rechnung.op);
    if (rechnung.rechts) {
        nenneOperationen(*rechnung.rechts, vorrang);
    }
}

/** @brief Übersetzt die Operation eines Frageworts in die des AST. @param op Operation aus dem Wortschatz. @return Gleiche Operation. */
ast::Rechenart alsRechenart(lexer::Frageoperation op) {
    switch (op) {
    case lexer::Frageoperation::SUMME: return ast::Rechenart::SUMME;
    case lexer::Frageoperation::DIFFERENZ: return ast::Rechenart::DIFFERENZ;
    case lexer::Frageoperation::PRODUKT: return ast::Rechenart::PRODUKT;
    case lexer::Frageoperation::QUOTIENT: break;
    }
    return ast::Rechenart::QUOTIENT;
}

/** @brief Nennt die Operationen aller Fragewörter eines Texts. @param text Fester Text; Wörter sind Folgen deutscher Buchstaben. @param vorrang Nimmt die Operationen auf. */
void nenneFragewoerter(std::string_view text, Vorrang& vorrang) {
    std::size_t wortanfang = 0;
    for (std::size_t i = 0;;) {
        const quelle::Zeichen zeichen = quelle::dekodiere(text, i);
        const bool imWort = zeichen.laenge > 0 && (quelle::istGrossbuchstabe(zeichen.wert) ||
                                                    quelle::istKleinbuchstabe(zeichen.wert));
        if (!imWort) {
            if (i > wortanfang) {
                if (const auto op = lexer::fragewortOperation(text.substr(wortanfang, i - wortanfang))) {
                    vorrang.nenne(alsRechenart(*op));
                }
            }
            if (zeichen.laenge == 0) {
                return;
            }
            wortanfang = i + zeichen.laenge;
        }
        i += zeichen.laenge;
    }
}

} // namespace

/** @brief Bestimmt die in einer Frage verlangte Rechenoperation. @param frage Fragetext. @return Operation oder nullopt, wenn keine hervorgeht. */
std::optional<ast::Rechenart> erfragteOperation(const ast::TextAusdruck& frage) {
    // Annahme: Enthält ein Platzhalter mehrere Operationen, gilt für sie dieselbe Rangfolge wie für Fragewörter.
    Vorrang platzhalter;
    for (const ast::Textteil& teil : frage.teile) {
        if (teil.ausdruck) {
            nenneOperationen(*teil.ausdruck, platzhalter);
        }
    }
    if (platzhalter.ergebnis()) {
        return platzhalter.ergebnis();
    }
    Vorrang fragewoerter;
    for (const ast::Textteil& teil : frage.teile) {
        if (!teil.ausdruck) {
            nenneFragewoerter(teil.text, fragewoerter);
        }
    }
    return fragewoerter.ergebnis();
}

} // namespace deutsch::semantik
