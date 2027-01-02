#ifndef DATEIPRUEFUNG_HPP
#define DATEIPRUEFUNG_HPP
/**
 * @file Dateipruefung.hpp
 * @brief Prüfung der Quelldateien vor dem Lexen (REQ-FILE-01 bis REQ-FILE-06).
 */
#include <string>
#include <string_view>

#include "deutsch/diagnose/DiagnoseSammler.hpp"

namespace deutsch::vorpruefung {

/** @brief Prüft die Endung ".deu" ohne Beachtung der Groß- und Kleinschreibung. @param pfad Pfad. @return true bei .deu, .DEU, .Deu … */
bool hatDeuEndung(std::string_view pfad);

/**
 * @brief Vergleicht die ersten 100 Bytes mit gängigen Dateisignaturen (REQ-FILE-05).
 * @param bytes Inhalt der Datei; höchstens die ersten 100 Bytes werden beachtet.
 * @return true, wenn eine Signatur passt (z. B. ELF, PNG, JPEG, GIF, PDF, ZIP, gzip). Byte Order Marks sind keine Signaturen.
 */
bool istBinaerdatei(std::string_view bytes);

/** @brief Prüft auf eine Byte Order Mark für UTF-16 oder UTF-32 am Anfang. @param bytes Inhalt. @return true, wenn eine vorhanden ist. */
bool hatFremdeBom(std::string_view bytes);

/**
 * @brief Prüft eine Datei und meldet Fehler und Warnungen dazu.
 *
 * Zuerst Dateisignatur (falscher Dateityp), dann Codierung, dann Endung (nur
 * Warnung). Je Datei erscheint höchstens ein Fehler, und die Warnung
 * nur ohne Fehler. Eine leere Datei ist gültig.
 * @param pfad Pfad wie übergeben; Meldungen nennen nur den Dateinamen.
 * @param bytes Roher Inhalt.
 * @param sammler Erhält die Meldungen.
 * @return true, wenn die Datei geparst werden darf.
 */
bool pruefeDatei(const std::string& pfad, std::string_view bytes, diagnose::DiagnoseSammler& sammler);

} // namespace deutsch::vorpruefung
#endif // DATEIPRUEFUNG_HPP
