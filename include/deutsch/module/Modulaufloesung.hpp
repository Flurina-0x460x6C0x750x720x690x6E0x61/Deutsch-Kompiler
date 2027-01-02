#ifndef MODULAUFLOESUNG_HPP
#define MODULAUFLOESUNG_HPP
/**
 * @file Modulaufloesung.hpp
 * @brief Ordnet Einbindungen den übergebenen Dateien zu (REQ-MOD-01 bis REQ-MOD-10, REQ-FILE-03, 07, 08).
 */
#include <optional>
#include <string>
#include <vector>

#include "deutsch/ast/Ast.hpp"
#include "deutsch/diagnose/DiagnoseSammler.hpp"
#include "deutsch/quelle/Quelldatei.hpp"

namespace deutsch::module {

/** @brief Eine auf der Kommandozeile übergebene Datei. */
struct UebergebeneDatei {
    std::string pfad;                                                ///< Pfad wie übergeben.
    quelle::Ladefehler ladefehler = quelle::Ladefehler::KEINER;      ///< Grund, warum sie nicht gelesen werden konnte.
    bool abgewiesen = false;                                         ///< Gelesen, aber falscher Typ oder falsche Codierung (schon gemeldet).
    std::optional<ast::Programm> programm;                           ///< AST, wenn die Datei geparst wurde.
};

/** @brief Einbindung einer Bibliothek. */
struct Einbindung {
    std::string name;     ///< Bibliothekname, mit dem die Datei sie anspricht.
    std::size_t ziel;     ///< Index in Modulgraph::module.
};

/** @brief Ein Modul des Programms. */
struct Modul {
    std::string name;                        ///< Bibliothekname.
    quelle::DateiId datei = 0;               ///< Datei.
    const ast::Programm* programm = nullptr; ///< AST; gehört der übergebenen Datei.
    std::vector<Einbindung> einbindungen;    ///< Gültige Einbindungen dieser Datei, je Bibliothek eine.
};

/** @brief Ergebnis der Modulauflösung. */
struct Modulgraph {
    std::vector<Modul> module;             ///< Hauptprogramm (Index 0) und alle davon direkt oder indirekt eingebundenen Bibliotheken.
    std::vector<std::size_t> reihenfolge;  ///< Verarbeitungsreihenfolge: eingebundene zuerst; innerhalb eines Zyklus Kommandozeilenreihenfolge.
    bool vollstaendig = true;              ///< false, wenn eine Datei eine Bibliothek einbindet, die fehlt, nicht lesbar oder nicht eindeutig ist.
};

/**
 * @brief Löst alle Einbindungen auf und meldet Fehler und Hinweise zu Dateien und Bibliotheken.
 *
 * Meldet fehlende und unlesbare Dateien (REQ-FILE-07), leere Bibliotheken
 * (REQ-FILE-08), nicht übergebene, mehrfach übergebene und mehrfach
 * eingebundene Bibliotheken (REQ-MOD-02, 04, 07) und nicht verwendete
 * Bibliotheken (REQ-MOD-03), außerdem den fehlenden festen Endpunkt des
 * Hauptprogramms (REQ-SEM-07), auch wenn es leer ist.
 * @param dateien Übergebene Dateien; die erste ist das Hauptprogramm (REQ-CLI-01). Muss länger leben als das Ergebnis.
 * @param quellen Quellverwaltung mit den gelesenen Dateien.
 * @param sammler Erhält die Meldungen.
 * @return Modulgraph; ohne Module, wenn das Hauptprogramm nicht geparst werden konnte.
 */
Modulgraph loeseAuf(const std::vector<UebergebeneDatei>& dateien, const quelle::Quellverwaltung& quellen,
                    diagnose::DiagnoseSammler& sammler);

} // namespace deutsch::module
#endif // MODULAUFLOESUNG_HPP
