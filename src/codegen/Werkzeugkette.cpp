/**
 * @file Werkzeugkette.cpp
 * @brief Verbindet Zwischencode, Codegenerator und Linker; schreibt das Programm.
 */
#include "deutsch/codegen/Werkzeugkette.hpp"

#include <cerrno>
#include <cstdio>
#include <exception>
#include <fcntl.h>
#include <unistd.h>

#include "ElfLinker.hpp"
#include "X86Codegenerator.hpp"
#include "Zwischencode.hpp"
#include "ZwischencodeGenerator.hpp"

namespace deutsch::codegen {
namespace {

/** @brief Schreibt alle Bytes. @param datei Dateideskriptor. @param inhalt Bytes. @return true bei Erfolg. */
bool schreibeAlles(int datei, std::string_view inhalt) {
    while (!inhalt.empty()) {
        const ssize_t n = ::write(datei, inhalt.data(), inhalt.size());
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        inhalt.remove_prefix(static_cast<std::size_t>(n));
    }
    return true;
}

} // namespace

/** @copydoc erzeugeProgramm */
std::string erzeugeProgramm(const semantik::Modell& modell, const WerteArrays& werte, std::string_view laufzeit,
                            std::string& fehler) {
    fehler.clear();
    try {
        const ZcModul modul = erzeugeZwischencode(modell);
        fehler = pruefe(modul);
        if (!fehler.empty()) return {};
        return linke(erzeugeMaschinencode(modul, werte), laufzeit);
    } catch (const std::exception& e) {
        fehler = e.what();
        return {};
    }
}

/** @copydoc schreibeProgramm */
bool schreibeProgramm(const std::string& pfad, std::string_view inhalt) {
    const std::size_t ordnerende = pfad.rfind('/');
    const std::string ordner = ordnerende == std::string::npos ? "" : pfad.substr(0, ordnerende + 1);
    const std::string stamm = ordner + ".deutsch-" + std::to_string(::getpid()) + "-";
    std::string zwischendatei;
    int datei = -1;
    // O_EXCL: eine fremde Datei mit diesem Namen wird nie überschrieben.
    for (int versuch = 0; versuch < 100 && datei < 0; ++versuch) {
        zwischendatei = stamm + std::to_string(versuch);
        datei = ::open(zwischendatei.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0777);
        if (datei < 0 && errno != EEXIST) return false;
    }
    if (datei < 0) return false;
    const bool geschrieben = schreibeAlles(datei, inhalt);
    const bool geschlossen = ::close(datei) == 0;
    if (geschrieben && geschlossen && ::rename(zwischendatei.c_str(), pfad.c_str()) == 0) return true;
    ::unlink(zwischendatei.c_str());
    return false;
}

} // namespace deutsch::codegen
