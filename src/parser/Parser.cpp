/**
 * @file Parser.cpp
 * @brief Einstieg der Syntaxanalyse.
 */
#include "deutsch/parser/Parser.hpp"

#include <utility>

#include "Satzbau.hpp"

namespace deutsch::parser {

ast::Programm parseDatei(const quelle::Quelldatei& datei, diagnose::DiagnoseSammler& sammler) {
    Satzbau bau(sammler, Kontext{});
    Blockergebnis ergebnis = bau.parse(datei.inhalt, {datei.id, 1, 1});
    for (diagnose::Diagnose& d : bau.meldungen()) {
        sammler.nimmAuf(std::move(d));
    }
    ast::Programm programm;
    programm.datei = datei.id;
    programm.anweisungen = std::move(ergebnis.anweisungen);
    programm.hatEndpunkt = ergebnis.hatEndpunkt;
    return programm;
}

} // namespace deutsch::parser
