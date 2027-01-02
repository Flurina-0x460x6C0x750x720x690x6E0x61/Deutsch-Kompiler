/**
 * @file Dateipruefung.cpp
 * @brief Prüfung der Quelldateien vor dem Lexen (REQ-FILE-01 bis REQ-FILE-06).
 */
#include "deutsch/vorpruefung/Dateipruefung.hpp"

#include <algorithm>

#include "deutsch/quelle/Quelldatei.hpp"
#include "deutsch/quelle/Utf8.hpp"

namespace deutsch::vorpruefung {
namespace {

using namespace std::string_view_literals;

constexpr std::size_t GEPRUEFTE_BYTES = 100;

/** @brief Kennzeichnende Bytefolge eines Dateityps. */
struct Signatur {
    std::size_t versatz;       ///< Stelle der Bytefolge.
    std::string_view bytes;    ///< Bytefolge.
};

// Annahme: Die Spezifikation verlangt "die gängigen Magic Bytes", ohne sie
// aufzuzählen. Aufgenommen sind nur Signaturen, mit denen ein gültiges
// .deu-Programm nicht beginnen kann: Sie enthalten ein Steuerzeichen, kein
// gültiges UTF-8 oder eine Zeichenfolge, die kein Satzanfang ist. Kurze
// Buchstabenfolgen wie "BM" (BMP) oder "MZ" (Windows-Programm) könnten ein
// Name sein und gelten deshalb nur zusammen mit weiteren Merkmalen.
constexpr Signatur SIGNATUREN[] = {
    {0, "\x7F" "ELF"sv},                       // Linux-Programm
    {0, "\xFE\xED\xFA\xCE"sv},                 // Mach-O
    {0, "\xFE\xED\xFA\xCF"sv},
    {0, "\xCE\xFA\xED\xFE"sv},
    {0, "\xCF\xFA\xED\xFE"sv},
    {0, "\xCA\xFE\xBA\xBE"sv},                 // Java-Klasse, Mach-O
    {0, "\0asm"sv},                            // WebAssembly
    {0, "!<arch>\n"sv},                        // Statische Bibliothek
    {0, "\x89PNG\r\n\x1A\n"sv},
    {0, "\xFF\xD8\xFF"sv},                     // JPEG
    {0, "GIF87a"sv},
    {0, "GIF89a"sv},
    {0, "II*\0"sv},                            // TIFF
    {0, "MM\0*"sv},
    {0, "\0\0\1\0"sv},                         // ICO
    {0, "\0\0\2\0"sv},                         // CUR
    {0, "8BPS\0"sv},                           // Photoshop
    {0, "%PDF-"sv},
    {0, "%!PS"sv},
    {0, "{\\rtf"sv},
    {0, "\xD0\xCF\x11\xE0\xA1\xB1\x1A\xE1"sv}, // Altes Office-Format
    {0, "PK\x03\x04"sv},                       // ZIP, auch Office-Dateien und JAR
    {0, "PK\x05\x06"sv},
    {0, "PK\x07\x08"sv},
    {0, "\x1F\x8B"sv},                         // gzip
    {0, "\x1F\x9D"sv},                         // compress
    {0, "\x1F\xA0"sv},
    {0, "\xFD" "7zXZ\0"sv},
    {0, "7z\xBC\xAF\x27\x1C"sv},
    {0, "Rar!\x1A\x07"sv},
    {0, "\x28\xB5\x2F\xFD"sv},                 // Zstandard
    {0, "\x04\x22\x4D\x18"sv},                 // LZ4
    {0, "LZIP\x01"sv},
    {0, "ID3\x02"sv},                          // MP3
    {0, "ID3\x03"sv},
    {0, "ID3\x04"sv},
    {0, "\xFF\xFB"sv},
    {0, "\xFF\xF3"sv},
    {0, "\xFF\xF2"sv},
    {0, "fLaC\0"sv},
    {0, "OggS\0"sv},
    {0, "MThd\0"sv},                           // MIDI
    {0, "\x1A\x45\xDF\xA3"sv},                 // Matroska, WebM
    {0, "\0\0\1\xBA"sv},                       // MPEG
    {0, "\0\0\1\xB3"sv},
    {0, "\x30\x26\xB2\x75\x8E\x66\xCF\x11"sv}, // WMV, WMA
    {0, "FLV\x01"sv},
    {0, "SQLite format 3\0"sv},
    {0, "wOFF"sv},
    {0, "wOF2"sv},
    {0, "\0\1\0\0\0"sv},                       // TrueType
    {0, "OTTO\0"sv},
    {0, "\xED\xAB\xEE\xDB"sv},                 // RPM
};

/**
 * @brief Prüft auf eine Bytefolge an einer Stelle.
 * @param kopf Anfang der Datei.
 * @param versatz Stelle.
 * @param bytes Erwartete Bytes.
 * @return true, wenn sie dort vollständig stehen.
 */
bool stehtBei(std::string_view kopf, std::size_t versatz, std::string_view bytes) {
    return kopf.size() >= versatz && kopf.substr(versatz).starts_with(bytes);
}

/**
 * @brief Prüft Dateitypen, die mit druckbaren Buchstaben beginnen und weitere Merkmale brauchen.
 * @param kopf Anfang der Datei.
 * @return true bei RIFF (WAV, AVI, WebP), MP4, BMP, bzip2 oder einem Windows-Programm.
 */
bool istTypMitMerkmalen(std::string_view kopf) {
    if (stehtBei(kopf, 0, "RIFF") &&
        (stehtBei(kopf, 8, "WAVE") || stehtBei(kopf, 8, "AVI ") || stehtBei(kopf, 8, "WEBP"))) {
        return true;
    }
    if (stehtBei(kopf, 0, "\0\0\0"sv) && stehtBei(kopf, 4, "ftyp")) {
        return true;
    }
    if (stehtBei(kopf, 0, "BM") && stehtBei(kopf, 6, "\0\0\0\0"sv)) {
        return true;
    }
    if (stehtBei(kopf, 0, "BZh") && stehtBei(kopf, 4, "\x31\x41\x59\x26\x53\x59")) {
        return true;
    }
    return stehtBei(kopf, 0, "MZ") && kopf.find('\0') != std::string_view::npos;
}

} // namespace

/**
 * @brief Prüft die Endung ".deu" ohne Beachtung der Groß- und Kleinschreibung.
 * @param pfad Pfad.
 * @return true bei .deu, .DEU, .Deu usw.
 */
bool hatDeuEndung(std::string_view pfad) {
    constexpr std::string_view ENDUNG = ".deu";
    if (pfad.size() < ENDUNG.size()) {
        return false;
    }
    return std::ranges::equal(pfad.substr(pfad.size() - ENDUNG.size()), ENDUNG, [](char a, char b) {
        return (a >= 'A' && a <= 'Z' ? static_cast<char>(a - 'A' + 'a') : a) == b;
    });
}

/**
 * @brief Vergleicht die ersten 100 Bytes mit gängigen Dateisignaturen (REQ-FILE-05).
 * @param bytes Inhalt der Datei.
 * @return true, wenn eine Signatur passt.
 */
bool istBinaerdatei(std::string_view bytes) {
    const std::string_view kopf = bytes.substr(0, GEPRUEFTE_BYTES);
    // Die Byte Order Mark für UTF-32 (Big Endian) beginnt wie manche Signatur
    // mit Nullbytes; Byte Order Marks sind ein Codierungsfehler (REQ-FILE-04).
    if (hatFremdeBom(kopf)) {
        return false;
    }
    return istTypMitMerkmalen(kopf) || std::ranges::any_of(SIGNATUREN, [&](const Signatur& signatur) {
        return stehtBei(kopf, signatur.versatz, signatur.bytes);
    });
}

/**
 * @brief Prüft auf eine Byte Order Mark für UTF-16 oder UTF-32 am Anfang.
 * @param bytes Inhalt.
 * @return true, wenn eine vorhanden ist.
 */
bool hatFremdeBom(std::string_view bytes) {
    // FF FE deckt auch UTF-32 (Little Endian, FF FE 00 00) ab.
    return bytes.starts_with("\xFF\xFE"sv) || bytes.starts_with("\xFE\xFF"sv) ||
           bytes.starts_with("\0\0\xFE\xFF"sv);
}

/**
 * @brief Prüft eine Datei und meldet Fehler und Warnungen dazu.
 * @param pfad Pfad wie übergeben; Meldungen nennen nur den Dateinamen.
 * @param bytes Roher Inhalt.
 * @param sammler Erhält die Meldungen.
 * @return true, wenn die Datei geparst werden darf.
 */
bool pruefeDatei(const std::string& pfad, std::string_view bytes, diagnose::DiagnoseSammler& sammler) {
    const std::string dateiname = quelle::dateinameVon(pfad);
    if (istBinaerdatei(bytes)) {
        sammler.meldeOhneStelle(FEHLER_FALSCHER_DATEITYP, {{"Dateiname", dateiname}});
        return false;
    }
    if (hatFremdeBom(bytes) || !quelle::istGueltigesUtf8(bytes)) {
        sammler.meldeOhneStelle(FEHLER_DATEI_NICHT_UTF8, {{"Datei", dateiname}});
        return false;
    }
    if (!hatDeuEndung(pfad)) {
        sammler.meldeOhneStelle(WARNUNG_DATEIENDUNG_NICHT_DEU, {{"Dateiname", dateiname}});
    }
    return true;
}

} // namespace deutsch::vorpruefung
