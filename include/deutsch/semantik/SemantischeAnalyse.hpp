#ifndef SEMANTISCHEANALYSE_HPP
#define SEMANTISCHEANALYSE_HPP
/**
 * @file SemantischeAnalyse.hpp
 * @brief Einstieg in die semantische Analyse (Spezifikation, Abschnitt 4).
 */
#include <memory>

#include "deutsch/diagnose/DiagnoseSammler.hpp"
#include "deutsch/module/Modulaufloesung.hpp"
#include "deutsch/semantik/Modell.hpp"

namespace deutsch::semantik {

/**
 * @brief Prüft das ganze Programm und löst es in ein Modell auf.
 *
 * Läuft auch bei Fehlern vollständig durch und sammelt alle Meldungen (NFR-03).
 * @param graph Module des Programms; Modul 0 ist das Hauptprogramm.
 * @param quellen Quellverwaltung (Bibliotheknamen, Dateinamen).
 * @param sammler Erhält die Meldungen.
 * @return Modell; nur verwendbar, wenn der Sammler keinen Fehler enthält. Nie nullptr.
 */
std::unique_ptr<Modell> analysiere(const module::Modulgraph& graph, const quelle::Quellverwaltung& quellen,
                                   diagnose::DiagnoseSammler& sammler);

} // namespace deutsch::semantik
#endif // SEMANTISCHEANALYSE_HPP
