#ifndef WERKZEUGKETTE_HPP
#define WERKZEUGKETTE_HPP
/**
 * @file Werkzeugkette.hpp
 * @brief Modell → Zwischencode → Maschinencode → ELF-Datei (NFR-01).
 */
#include <string>
#include <string_view>

#include "deutsch/codegen/Mastertabellen.hpp"
#include "deutsch/diagnose/DiagnoseSammler.hpp"
#include "deutsch/semantik/Modell.hpp"

namespace deutsch::codegen {

/**
 * @brief Erzeugt das ausführbare Programm im Speicher.
 * @param modell Fehlerfreies Modell.
 * @param werte Werte-Arrays; leer, wenn modell.brauchtWerteArrays false ist.
 * @param laufzeit Inhalt der Laufzeitbibliothek (ar-Archiv mit ELF-Objektdateien).
 * @param fehler Erhält bei einem internen Fehler eine Beschreibung.
 * @return Statisch gelinkte ELF-Datei für x86-64-Linux; leer bei einem internen Fehler.
 */
std::string erzeugeProgramm(const semantik::Modell& modell, const WerteArrays& werte, std::string_view laufzeit,
                            std::string& fehler);

/**
 * @brief Liefert die in den Kompiler eingebettete Laufzeitbibliothek.
 * @return Bytes des ar-Archivs.
 */
std::string_view eingebetteteLaufzeit();

/**
 * @brief Schreibt das Programm und macht es ausführbar.
 *
 * Schreibt zuerst eine Zwischendatei im Zielordner und benennt sie um; bei
 * einem Fehler bleibt keine Zwischendatei zurück (NFR-01). SIGINT, SIGTERM
 * und SIGHUP wirken erst danach.
 * @param pfad Zieldatei.
 * @param inhalt Bytes der ELF-Datei.
 * @return true bei Erfolg.
 */
bool schreibeProgramm(const std::string& pfad, std::string_view inhalt);

} // namespace deutsch::codegen
#endif // WERKZEUGKETTE_HPP
