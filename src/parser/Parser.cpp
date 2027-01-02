/**
 * @file Parser.cpp
 * @brief Einstieg der Syntaxanalyse.
 */
#include "deutsch/parser/Parser.hpp"

#include <utility>

#include "Satzbau.hpp"

namespace deutsch::parser {

/**
 * @brief Parst eine Quelldatei vollständig.
 *
 * Sammelt alle lexikalischen und syntaktischen Meldungen und setzt nach einem
 * Fehler beim nächsten Satz fort. Text hinter "Das Programm endet hier." bzw.
 * "Die Funktion endet hier." wird ignoriert und führt zu keiner Meldung
 * (REQ-SEM-07). Den fehlenden Endpunkt und leere Dateien meldet der Parser
 * nicht, weil er die Rolle der Datei nicht kennt.
 * @param datei Quelldatei.
 * @param sammler Erhält die Meldungen.
 * @return Programm; nicht parsbare Sätze stehen als FEHLER-Knoten darin.
 */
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
