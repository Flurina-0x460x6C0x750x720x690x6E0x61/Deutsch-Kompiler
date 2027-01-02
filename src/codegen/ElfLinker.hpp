#ifndef ELFLINKER_HPP
#define ELFLINKER_HPP
/**
 * @file ElfLinker.hpp
 * @brief Eigener Linker für statische ELF-Programme (NFR-01).
 *
 * Unterstützt nur, was der Kompiler braucht: eigene Objektmodule und die eigene
 * Laufzeitbibliothek, gebaut mit den Schaltern aus runtime/CMakeLists.txt.
 * Alles andere führt zu einer Ausnahme statt zu einem falschen Programm.
 */
#include <string>
#include <string_view>
#include <vector>

#include "Objektmodul.hpp"

namespace deutsch::codegen {

/** @brief Datei in einem ar-Archiv. */
struct Archivteil {
    std::string name;             ///< Dateiname.
    std::string_view inhalt;      ///< Inhalt; verweist auf das Archiv.
};

/**
 * @brief Zerlegt ein ar-Archiv (GNU-Format, auch mit langen Namen).
 * @param archiv Bytes des Archivs; müssen länger leben als das Ergebnis.
 * @return Enthaltene Dateien ohne Symbol- und Namenstabelle.
 * @throws std::runtime_error bei einem beschädigten Archiv.
 */
std::vector<Archivteil> leseArchiv(std::string_view archiv);

/**
 * @brief Liest eine relozierbare ELF-Datei (ET_REL, x86-64).
 * @param bytes Inhalt der Datei.
 * @return Objektmodul; nicht geladene Abschnitte, Hinweise und Entwindungstabellen fehlen.
 * @throws std::runtime_error bei einer beschädigten Datei oder nicht unterstütztem Inhalt (Thread-lokale Daten,
 *         Konstruktoren).
 */
Objektmodul leseObjektdatei(std::string_view bytes);

/**
 * @brief Verbindet das Programm mit den benötigten Teilen der Laufzeitbibliothek.
 *
 * Das Ergebnis ist eine statische ELF-Datei mit fester Ladeadresse, getrennten
 * Segmenten (lesen, ausführen, schreiben) und nicht ausführbarem Stapel, ohne
 * Abschnittstabelle, Symbole und Namen (REQ-MOD-05, REQ-SEM-06).
 * @param programm Erzeugtes Programm.
 * @param laufzeit ar-Archiv der Laufzeitbibliothek; muss _start definieren.
 * @return Bytes der ausführbaren Datei.
 * @throws std::runtime_error bei fehlenden oder doppelten Symbolen und nicht unterstützten Relokationen.
 */
std::string linke(Objektmodul programm, std::string_view laufzeit);

} // namespace deutsch::codegen
#endif // ELFLINKER_HPP
