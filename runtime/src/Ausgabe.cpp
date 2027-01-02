/**
 * @file Ausgabe.cpp
 * @brief Ausgabe auf stdout (REQ-SYN-04, REQ-SYN-18).
 *
 * Annahme: Ausgaben werden gepuffert und vor jeder Meldung, jeder Eingabe und
 * am Programmende geleert, an einem Terminal nach jeder Zeile. So stimmt die
 * Reihenfolge mit Meldungen auf stderr.
 */
#include "Intern.hpp"
#include "Systemaufrufe.hpp"

namespace deu::laufzeit {
namespace {

constexpr std::size_t PUFFERGROESSE = 65536;
char puffer[PUFFERGROESSE];
std::size_t gefuellt = 0;
int terminal = -1;   // Noch nicht geprüft.

/** @brief Hängt Bytes an den Ausgabepuffer an. @param text Bytes. @param laenge Anzahl. */
void gibAus(const char* text, std::size_t laenge) {
    if (laenge > PUFFERGROESSE - gefuellt) {
        leereAusgabe();
        if (laenge > PUFFERGROESSE) {
            schreibeAlles(1, text, laenge);
            return;
        }
    }
    kopiere(puffer + gefuellt, text, laenge);
    gefuellt += laenge;
}

/** @brief Prüft, ob stdout ein Terminal ist. @return true bei einem Terminal. */
bool anTerminal() {
    if (terminal < 0) {
        char einstellungen[64] = {};
        terminal = rufeSystem(Aufruf::IOCTL, 1, 0x5401, alsArgument(einstellungen)) == 0 ? 1 : 0;
    }
    return terminal == 1;
}

/**
 * @brief Wandelt ein Zeichen in Großschreibung um, unabhängig von Spracheinstellungen.
 *
 * ß wird zu ẞ (REQ-SYN-04). Annahme: Neben den deutschen Buchstaben werden
 * auch die übrigen lateinischen Buchstaben bis U+017E, griechische und
 * kyrillische umgewandelt; andere Zeichen bleiben unverändert.
 * @param z Codepoint.
 * @return Großbuchstabe oder z.
 */
char32_t gross(char32_t z) {
    if ((z >= U'a' && z <= U'z') || (z >= 0xE0 && z <= 0xFE && z != 0xF7) || (z >= 0x3B1 && z <= 0x3C9 && z != 0x3C2) ||
        (z >= 0x430 && z <= 0x44F)) {
        return z - 32;
    }
    if ((z >= 0x100 && z <= 0x137 && z != 0x131) || (z >= 0x14A && z <= 0x177)) {
        return z % 2 == 1 ? z - 1 : z;
    }
    if ((z >= 0x139 && z <= 0x148) || (z >= 0x179 && z <= 0x17E)) {
        return z % 2 == 0 ? z - 1 : z;
    }
    if (z >= 0x450 && z <= 0x45F) {
        return z - 80;
    }
    if (z >= 0x3AD && z <= 0x3AF) {
        return z - 37;
    }
    switch (z) {
    case 0xDF: return 0x1E9E;   // ß → ẞ
    case 0xFF: return 0x178;    // ÿ → Ÿ
    case 0x131: return U'I';    // ı
    case 0x3AC: return 0x386;   // ά
    case 0x3C2: return 0x3A3;   // ς
    case 0x3CC: return 0x38C;   // ό
    case 0x3CD: return 0x38E;   // ύ
    case 0x3CE: return 0x38F;   // ώ
    default: return z;
    }
}

/** @brief Wandelt ein Zeichen in Kleinschreibung um; Gegenstück zu gross. @param z Codepoint. @return Kleinbuchstabe oder z. */
char32_t klein(char32_t z) {
    if ((z >= U'A' && z <= U'Z') || (z >= 0xC0 && z <= 0xDE && z != 0xD7) || (z >= 0x391 && z <= 0x3A9 && z != 0x3A2) ||
        (z >= 0x410 && z <= 0x42F)) {
        return z + 32;
    }
    if ((z >= 0x100 && z <= 0x137 && z != 0x130) || (z >= 0x14A && z <= 0x177)) {
        return z % 2 == 0 ? z + 1 : z;
    }
    if ((z >= 0x139 && z <= 0x148) || (z >= 0x179 && z <= 0x17E)) {
        return z % 2 == 1 ? z + 1 : z;
    }
    if (z >= 0x400 && z <= 0x40F) {
        return z + 80;
    }
    if (z >= 0x388 && z <= 0x38A) {
        return z + 37;
    }
    switch (z) {
    case 0x1E9E: return 0xDF;   // ẞ → ß
    case 0x178: return 0xFF;    // Ÿ → ÿ
    case 0x130: return U'i';    // İ
    case 0x386: return 0x3AC;   // Ά
    case 0x38C: return 0x3CC;   // Ό
    case 0x38E: return 0x3CD;   // Ύ
    case 0x38F: return 0x3CE;   // Ώ
    default: return z;
    }
}

/**
 * @brief Gibt einen Text in Groß- oder Kleinschreibung aus.
 *
 * Alle umwandelbaren Zeichen belegen höchstens drei Bytes; alles andere, auch
 * ungültige Bytefolgen, wird unverändert ausgegeben.
 * @param text Bytes. @param laenge Anzahl. @param alsGross true für Großschreibung.
 */
void gibUmgewandeltAus(const char* text, std::size_t laenge, bool alsGross) {
    std::size_t i = 0;
    while (i < laenge) {
        const auto b0 = static_cast<unsigned char>(text[i]);
        const auto folge = [&](std::size_t k) {
            return i + k < laenge ? static_cast<unsigned char>(text[i + k]) : 0U;
        };
        char32_t zeichen = b0;
        std::size_t bytes = 1;
        if (b0 >= 0xC2 && b0 <= 0xDF && (folge(1) & 0xC0U) == 0x80) {
            zeichen = (b0 & 0x1FU) << 6 | (folge(1) & 0x3FU);
            bytes = 2;
        } else if (b0 >= 0xE0 && b0 <= 0xEF && (folge(1) & 0xC0U) == 0x80 && (folge(2) & 0xC0U) == 0x80 &&
                   (b0 != 0xE0 || folge(1) >= 0xA0)) {   // keine überlange Form
            zeichen = (b0 & 0x0FU) << 12 | (folge(1) & 0x3FU) << 6 | (folge(2) & 0x3FU);
            bytes = 3;
        }
        const bool gueltig = bytes > 1 || b0 < 0x80;
        const char32_t neu = !gueltig ? zeichen : alsGross ? gross(zeichen) : klein(zeichen);
        if (neu == zeichen) {
            gibAus(text + i, bytes);
        } else {
            char aus[3];
            std::size_t n = 0;
            if (neu < 0x80) {
                aus[n++] = static_cast<char>(neu);
            } else if (neu < 0x800) {
                aus[n++] = static_cast<char>(0xC0U | neu >> 6);
                aus[n++] = static_cast<char>(0x80U | (neu & 0x3FU));
            } else {
                aus[n++] = static_cast<char>(0xE0U | neu >> 12);
                aus[n++] = static_cast<char>(0x80U | (neu >> 6 & 0x3FU));
                aus[n++] = static_cast<char>(0x80U | (neu & 0x3FU));
            }
            gibAus(aus, n);
        }
        i += bytes;
    }
}

} // namespace

/** @brief Schreibt alle Bytes sofort in einen Dateideskriptor. @param kanal Dateideskriptor. @param bytes Bytes. @param anzahl Anzahl. @return false bei einem Schreibfehler. */
bool schreibeAlles(int kanal, const char* bytes, std::size_t anzahl) {
    while (anzahl > 0) {
        const long geschrieben = rufeSystem(Aufruf::WRITE, kanal, alsArgument(bytes), static_cast<long>(anzahl));
        if (geschrieben == UNTERBROCHEN) {
            continue;
        }
        if (geschrieben == SPAETER) {
            // Nicht blockierender Kanal: warten, bis wieder Platz ist.
            struct {
                int kanal;
                short gewuenscht;
                short gemeldet;
            } warte{kanal, 4, 0};
            rufeSystem(Aufruf::POLL, alsArgument(&warte), 1, -1);
            continue;
        }
        if (geschrieben <= 0) {
            return false;
        }
        bytes += geschrieben;
        anzahl -= static_cast<std::size_t>(geschrieben);
    }
    return true;
}

/** @brief Gibt alle gepufferten Ausgaben auf stdout aus. */
void leereAusgabe() {
    // Annahme: Lässt sich stdout nicht beschreiben, läuft das Programm ohne Meldung weiter.
    const std::size_t anzahl = gefuellt;
    gefuellt = 0;
    schreibeAlles(1, puffer, anzahl);
}

} // namespace deu::laufzeit

using namespace deu::laufzeit;

/** @brief Gibt einen Wert mit Zeilenumbruch auf stdout aus (REQ-SYN-18). @param wert Slot. @param art Art. @param modus Wert aus DeuModus. */
void deu_ausgabe(const void* wert, std::int64_t art, std::int64_t modus) {
    const Textsicht text = darstellung(wertIn(wert, static_cast<deu::Wertart>(art)));
    if (modus == static_cast<std::int64_t>(DeuModus::NORMAL)) {
        gibAus(text.text, text.laenge);
    } else {
        gibUmgewandeltAus(text.text, text.laenge, modus == static_cast<std::int64_t>(DeuModus::GROSS));
    }
    gibAus("\n", 1);
    if (anTerminal()) {
        leereAusgabe();
    }
}
