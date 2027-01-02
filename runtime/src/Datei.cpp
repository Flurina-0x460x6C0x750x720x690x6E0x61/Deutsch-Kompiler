/**
 * @file Datei.cpp
 * @brief Lesen und Schreiben von Dateien (REQ-SYN-06).
 */
#include "Intern.hpp"
#include "Systemaufrufe.hpp"
#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"

namespace deu::laufzeit {
namespace {

// Optionen von open unter Linux x86-64.
constexpr long SCHREIBEN = 1;
constexpr long ANLEGEN = 0100;
constexpr long LEEREN = 01000;
constexpr long ANHAENGEN = 02000;
constexpr long NICHT_VERERBEN = 02000000;

const char* programmordner = "";
std::size_t ordnerlaenge = 0;

/** @brief Löst einen Pfad ab dem Ordner des Programms auf. @param name Pfad aus dem Quelltext. @return Absoluter Pfad mit Nullbyte am Ende (die übrigen Bytes des Objekts sind 0). */
char* loeseAuf(Textsicht name) {
    const bool absolut = name.laenge > 0 && name.text[0] == '/';
    const std::size_t vorne = absolut ? 0 : ordnerlaenge;
    auto* pfad = static_cast<char*>(belege(vorne + name.laenge + 1, Objektart::OHNE_ZEIGER));
    kopiere(pfad, programmordner, vorne);
    kopiere(pfad + vorne, name.text, name.laenge);
    return pfad;
}

/** @brief Bricht mit einem Dateifehler ab. @param vorlage Makro mit <Dateiname>. @param name Dateiname wie im Quelltext. */
[[noreturn]] void brichDateiAb(const char* vorlage, Textsicht name) {
    const Einsatz einsatz{"Dateiname", name};
    brichAb(EXITCODE_DATEIFEHLER, vorlage, &einsatz, 1);
}

/** @brief Prüft, ob unter einem Pfad etwas existiert. @param pfad Pfad. @return true, wenn ja. */
bool existiert(const char* pfad) { return rufeSystem(Aufruf::ACCESS, alsArgument(pfad), 0) == 0; }

/** @brief Öffnet eine Datei und wiederholt unterbrochene Aufrufe. @param pfad Pfad. @param optionen Optionen von open. @return Dateideskriptor oder negative Fehlernummer. */
long oeffne(const char* pfad, long optionen) {
    for (;;) {
        const long datei = rufeSystem(Aufruf::OPEN, alsArgument(pfad), optionen | NICHT_VERERBEN, 0666);
        if (datei != UNTERBROCHEN) {
            return datei;
        }
    }
}

/** @brief Legt alle fehlenden Verzeichnisse eines Pfads an; Fehler zeigen sich beim Öffnen. @param pfad Absoluter Pfad. */
void legeVerzeichnisseAn(char* pfad) {
    for (std::size_t i = 1; pfad[i] != '\0'; ++i) {
        if (pfad[i] == '/') {
            pfad[i] = '\0';
            rufeSystem(Aufruf::MKDIR, alsArgument(pfad), 0777);
            pfad[i] = '/';
        }
    }
}

/** @brief Prüft streng auf gültiges UTF-8 (RFC 3629). @param text Bytes. @param laenge Anzahl. @return true bei gültigem UTF-8. */
bool istUtf8(const char* text, std::size_t laenge) {
    std::size_t i = 0;
    while (i < laenge) {
        const auto b = static_cast<unsigned char>(text[i]);
        if (b < 0x80) {
            ++i;
            continue;
        }
        const std::size_t folgebytes = b >= 0xC2 && b <= 0xDF ? 1 : b >= 0xE0 && b <= 0xEF ? 2 : b >= 0xF0 && b <= 0xF4 ? 3 : 0;
        if (folgebytes == 0 || laenge - i <= folgebytes) {
            return false;
        }
        // Das zweite Byte schließt überlange Formen, U+D800–U+DFFF und Werte über U+10FFFF aus.
        const auto zweites = static_cast<unsigned char>(text[i + 1]);
        const unsigned kleinstes = b == 0xE0 ? 0xA0 : b == 0xF0 ? 0x90 : 0x80;
        const unsigned groesstes = b == 0xED ? 0x9F : b == 0xF4 ? 0x8F : 0xBF;
        if (zweites < kleinstes || zweites > groesstes) {
            return false;
        }
        for (std::size_t k = 2; k <= folgebytes; ++k) {
            if ((static_cast<unsigned char>(text[i + k]) & 0xC0U) != 0x80) {
                return false;
            }
        }
        i += folgebytes + 1;
    }
    return true;
}

} // namespace

/** @brief Merkt den Ordner des Programms für relative Pfade. @param programmpfad Absoluter Pfad des Programms mit Nullbyte am Ende. */
void setzeProgrammpfad(const char* programmpfad) {
    const std::size_t laenge = laengeVon(programmpfad);
    std::size_t ende = laenge;
    while (ende > 0 && programmpfad[ende - 1] != '/') {
        --ende;
    }
    auto* kopie = static_cast<char*>(belegeSeiten(ende + 1));
    if (kopie == nullptr) {
        brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_KEIN_SPEICHER);
    }
    kopiere(kopie, programmpfad, ende);
    programmordner = kopie;
    ordnerlaenge = ende;
}

} // namespace deu::laufzeit

using namespace deu::laufzeit;

/** @brief Schreibt einen Text mit abschließendem Zeilenumbruch in eine Datei (REQ-SYN-06); fehlende Dateien und Ordner werden angelegt. @param name Text mit dem Pfad; relative Pfade gelten ab dem Ordner des Programms. @param inhalt Text. @param anhaengen 1 anhängen, 0 überschreiben. Fehler: Exit-Code 3. */
void deu_datei_schreiben(const void* name, const void* inhalt, std::int64_t anhaengen) {
    const Textsicht dateiname = textIn(name);
    const Textsicht text = textIn(inhalt);
    char* pfad = loeseAuf(dateiname);
    const bool vorhanden = existiert(pfad);
    const long optionen = SCHREIBEN | ANLEGEN | (anhaengen != 0 ? ANHAENGEN : LEEREN);
    long datei = oeffne(pfad, optionen);
    if (datei == FEHLT) {
        legeVerzeichnisseAn(pfad);
        datei = oeffne(pfad, optionen);
    }
    if (datei < 0) {
        brichDateiAb(vorhanden ? LAUFZEITFEHLER_DATEI_KEINE_SCHREIBRECHTE : LAUFZEITFEHLER_DATEI_NICHT_ANGELEGT,
                     dateiname);
    }
    const bool geschrieben = schreibeAlles(static_cast<int>(datei), text.text, text.laenge) &&
                             schreibeAlles(static_cast<int>(datei), "\n", 1);
    // Auch bei einer Unterbrechung durch ein Signal (EINTR) ist die Datei unter Linux geschlossen.
    constexpr long UNTERBROCHEN = -4;
    const long ergebnis = rufeSystem(Aufruf::CLOSE, datei);
    const bool geschlossen = ergebnis >= 0 || ergebnis == UNTERBROCHEN;
    // Annahme: Für einen Schreibfehler nach dem Öffnen (z. B. voller Datenträger)
    // nennt die Spezifikation keinen Text; gemeldet wird "konnte nicht angelegt werden".
    if (!geschrieben || !geschlossen || !existiert(pfad)) {
        brichDateiAb(LAUFZEITFEHLER_DATEI_NICHT_ANGELEGT, dateiname);
    }
}

/** @brief Liest eine Datei vollständig (REQ-SYN-06); Fehler: Exit-Code 3. @param ziel Zielslot (Text). @param name Text mit dem Pfad. */
void deu_datei_lesen(void* ziel, const void* name) {
    const Textsicht dateiname = textIn(name);
    const long datei = oeffne(loeseAuf(dateiname), 0);
    if (datei == FEHLT || datei == KEIN_VERZEICHNIS) {
        brichDateiAb(LAUFZEITFEHLER_DATEI_NICHT_VORHANDEN, dateiname);
    }
    if (datei < 0) {
        brichDateiAb(LAUFZEITFEHLER_DATEI_KEINE_LESERECHTE, dateiname);
    }
    std::size_t platz = 4096;
    std::size_t laenge = 0;
    DeuText* text = neuerText(platz);
    for (;;) {
        if (laenge == platz) {
            DeuText* groesser = neuerText(platz * 2);
            kopiere(&groesser->bytes[0], &text->bytes[0], laenge);
            text = groesser;
            platz *= 2;
        }
        const long gelesen = rufeSystem(Aufruf::READ, datei, alsArgument(&text->bytes[0] + laenge),
                                        static_cast<long>(platz - laenge));
        if (gelesen == UNTERBROCHEN) {
            continue;
        }
        if (gelesen < 0) {
            rufeSystem(Aufruf::CLOSE, datei);
            // Annahme: Ein Verzeichnis ist keine Datei (wie REQ-FILE-07); jeder andere Lesefehler zählt als fehlendes Recht.
            constexpr long IST_VERZEICHNIS = -21;
            brichDateiAb(gelesen == IST_VERZEICHNIS ? LAUFZEITFEHLER_DATEI_NICHT_VORHANDEN
                                                    : LAUFZEITFEHLER_DATEI_KEINE_LESERECHTE,
                         dateiname);
        }
        if (gelesen == 0) {
            break;
        }
        laenge += static_cast<std::size_t>(gelesen);
    }
    rufeSystem(Aufruf::CLOSE, datei);
    if (!istUtf8(&text->bytes[0], laenge)) {
        brichDateiAb(LAUFZEITFEHLER_DATEI_NICHT_UTF8, dateiname);
    }
    text->laenge = static_cast<std::int64_t>(laenge);
    setzeObjekt(ziel, text);
}
