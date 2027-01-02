/**
 * @file Eingabe.cpp
 * @brief Eingabe von stdin (REQ-SYN-18).
 */
#include "Intern.hpp"
#include "Systemaufrufe.hpp"
#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"

namespace deu::laufzeit {
namespace {

constexpr std::size_t LESEGROESSE = 4096;

/** @brief Gelesene Eingabezeile. */
struct Zeile {
    DeuText* text;      ///< Zeile ohne Zeilenumbruch.
    bool dateiende;     ///< Es gab keine Zeile mehr.
};

/** @brief Liest von stdin und wiederholt unterbrochene Aufrufe. @param ziel Puffer. @param bytes Größe. @return Anzahl der Bytes; 0 am Dateiende oder bei einem Lesefehler. */
std::size_t liesStdin(char* ziel, std::size_t bytes) {
    for (;;) {
        const long gelesen = rufeSystem(Aufruf::READ, 0, alsArgument(ziel), static_cast<long>(bytes));
        if (gelesen == UNTERBROCHEN) {
            continue;
        }
        if (gelesen == SPAETER) {
            // Nicht blockierendes stdin: Noch keine Eingabe ist kein Dateiende, also warten.
            struct {
                int kanal;
                short gewuenscht;
                short gemeldet;
            } warte{0, 1, 0};
            rufeSystem(Aufruf::POLL, alsArgument(&warte), 1, -1);
            continue;
        }
        return gelesen > 0 ? static_cast<std::size_t>(gelesen) : 0;
    }
}

/**
 * @brief Verwirft alles, was hinter der gelesenen Zeile schon im Eingabepuffer steht.
 *
 * REQ-SYN-18 gilt auch für Pipes und umgeleitete Dateien (Sonderfälle.txt,
 * SF-177): Bei einer Datei ist das der ganze Rest, bei einer Pipe oder an der
 * Tastatur alles, was ohne Warten gelesen werden kann.
 */
void verwirfRest() {
    if (rufeSystem(Aufruf::LSEEK, 0, 0, 2) >= 0) {
        return;
    }
    char rest[LESEGROESSE];
    for (;;) {
        struct {
            int kanal;
            short gewuenscht;
            short gemeldet;
        } bereit{0, 1, 0};
        if (rufeSystem(Aufruf::POLL, alsArgument(&bereit), 1, 0) != 1 || (bereit.gemeldet & 1) == 0 ||
            liesStdin(rest, sizeof(rest)) == 0) {
            return;
        }
    }
}

/** @brief Liest eine Zeile und verwirft den Rest des Eingabepuffers. @return Zeile. */
Zeile liesZeile() {
    DeuText* text = neuerText(LESEGROESSE);
    std::size_t platz = LESEGROESSE;
    std::size_t laenge = 0;
    for (;;) {
        if (laenge == platz) {
            DeuText* groesser = neuerText(platz * 2);
            kopiere(&groesser->bytes[0], &text->bytes[0], laenge);
            text = groesser;
            platz *= 2;
        }
        char* ort = &text->bytes[0] + laenge;
        const std::size_t gelesen = liesStdin(ort, platz - laenge);
        if (gelesen == 0) {
            // Text ohne Zeilenumbruch am Dateiende ist eine gewöhnliche Eingabe.
            text->laenge = static_cast<std::int64_t>(laenge);
            return {text, laenge == 0};
        }
        for (std::size_t i = 0; i < gelesen; ++i) {
            if (ort[i] == '\n') {
                laenge += i;
                // CRLF gilt wie im Quelltext als ein Zeilenumbruch (NFR-02).
                if (laenge > 0 && text->bytes[laenge - 1] == '\r') {
                    --laenge;
                }
                text->laenge = static_cast<std::int64_t>(laenge);
                verwirfRest();
                return {text, false};
            }
        }
        laenge += gelesen;
    }
}

/** @brief Liest eine 32-Bit-Zahl aus einer Kernelstruktur. @param struktur Anfang. @param versatz Versatz in Bytes. @return Wert. */
std::uint32_t wortIn(const char* struktur, std::size_t versatz) {
    std::uint32_t wert = 0;
    kopiere(&wert, struktur + versatz, sizeof(wert));
    return wert;
}

/** @brief Gibt den Hinweis zum Dateiende aus; er hängt davon ab, woher die Eingabe stammt. */
void meldeDateiende() {
    // struct stat für x86-64: 144 Bytes, st_nlink bei 16, st_mode bei 24.
    char zustand[144] = {};
    const bool bekannt = rufeSystem(Aufruf::FSTAT, 0, alsArgument(zustand)) == 0;
    if (!bekannt || (wortIn(zustand, 24) & 0xF000U) != 0x8000U) {
        melde(1, HINWEIS_EINGABE_LEER);
        return;
    }
    char pfad[LESEGROESSE];
    const long laenge = rufeSystem(Aufruf::READLINK, alsArgument("/proc/self/fd/0"), alsArgument(pfad), sizeof(pfad));
    if (laenge <= 0 || wortIn(zustand, 16) == 0) {
        melde(1, HINWEIS_EINGABEDATEI_NAME_NICHT_ERMITTELBAR);
        return;
    }
    const auto ende = static_cast<std::size_t>(laenge);
    std::size_t anfang = ende;
    while (anfang > 0 && pfad[anfang - 1] != '/') {
        --anfang;
    }
    const Einsatz einsatz{"Dateiname", {pfad + anfang, ende - anfang}};
    melde(1, HINWEIS_EINGABEDATEI_LEER, &einsatz, 1);
}

/** @brief Gibt den Hinweis aus, dass die Eingabe keine Zahl ist. @param eingabe Eingabe. @param wert Umgewandelter Wert. */
void meldeKeineZahl(Textsicht eingabe, const Wert& wert) {
    const Einsatz einsaetze[] = {{"Eingabe", eingabe}, {"Wert", darstellung(wert)}};
    melde(1, HINWEIS_EINGABE_KEINE_ZAHL, einsaetze, 2);
}

/** @brief Bricht ab, weil eine eingegebene Zahl außerhalb des Wertebereichs liegt. @param eingabe Eingabe ohne Leerraum am Rand. @param art Typ der Variable. */
[[noreturn]] void brichEingabeAb(Textsicht eingabe, Wertart art) {
    const Einsatz einsatz{"Literal", eingabe};
    brichAb(EXITCODE_TYPEN_UND_SEMANTIK,
            art == Wertart::GANZZAHL ? LAUFZEITFEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH
                                     : LAUFZEITFEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH,
            &einsatz, 1);
}

} // namespace
} // namespace deu::laufzeit

using namespace deu::laufzeit;

/**
 * @brief Liest genau eine Zeile von stdin (REQ-SYN-18) samt aller dort geforderten Hinweise, Warnungen und Fehler.
 *
 * Alles hinter dieser Zeile, was schon im Eingabepuffer steht, wird verworfen,
 * auch bei Pipes und umgeleiteten Dateien (bei einer Datei also der ganze
 * Rest). Hinweise erscheinen auf stdout, Warnungen und Fehler auf stderr.
 * @param ziel Zielslot. @param art Typ der Variable. @param zahlenabfrage 1, wenn nach einer Zahl gefragt wurde, sonst 0.
 */
void deu_eingabe(void* ziel, std::int64_t art, std::int64_t zahlenabfrage) {
    leereAusgabe();
    const auto typ = static_cast<deu::Wertart>(art);
    const Zeile zeile = liesZeile();
    const Textsicht eingabe{&zeile.text->bytes[0], static_cast<std::size_t>(zeile.text->laenge)};
    if (eingabe.laenge == 0) {
        if (zeile.dateiende) {
            meldeDateiende();
        } else if (zahlenabfrage != 0) {
            melde(1, HINWEIS_EINGABE_LEER);
        }
        setzeStandardwert(ziel, typ);
        return;
    }

    const deu::Textanalyse analyse = deu::analysiere(eingabe.text, eingabe.laenge);
    const bool istZahl = analyse.art == deu::Textart::GANZZAHL || analyse.art == deu::Textart::KOMMAZAHL;
    if (typ == deu::Wertart::TEXT) {
        if (zahlenabfrage != 0 && !istZahl) {
            deu::Wert summe;
            if (analyse.art == deu::Textart::TEXT) {
                summe.ganz = deu::byteSumme(eingabe.text, eingabe.laenge);
            }
            meldeKeineZahl(eingabe, summe);
        }
        setzeObjekt(ziel, zeile.text);
        return;
    }

    deu::Wert wert;
    wert.art = typ;
    if (!istZahl) {
        deu::Ganzzahl zahl{};
        if (analyse.art == deu::Textart::TEXT) {
            zahl = deu::byteSumme(eingabe.text, eingabe.laenge);
        }
        if (typ == deu::Wertart::GANZZAHL) {
            wert.ganz = zahl;
        } else {
            wert.komma = deu::alsKommazahl(zahl);
        }
        if (zahlenabfrage != 0) {
            meldeKeineZahl(eingabe, wert);
        } else {
            // Annahme: Wurde nach einem Wert gefragt, gilt für die Umwandlung in
            // eine Zahlvariable die gewöhnliche Warnung aus REQ-SYN-02.
            warneText(analyse.art == deu::Textart::TEXT ? deu::Textumwandlung::BYTE_SUMME
                                                        : deu::Textumwandlung::ALS_ZAHL);
        }
        speichere(ziel, wert);
        return;
    }

    const Textsicht literal{eingabe.text + analyse.vorne, eingabe.laenge - analyse.vorne - analyse.hinten};
    if (typ == deu::Wertart::GANZZAHL && analyse.art == deu::Textart::GANZZAHL) {
        if (deu::liesGanzzahl(wert.ganz, eingabe.text, eingabe.laenge) != deu::Zahlstatus::OK) {
            brichEingabeAb(literal, typ);
        }
    } else {
        if (deu::liesKommazahl(wert.komma, eingabe.text, eingabe.laenge) != deu::Zahlstatus::OK) {
            brichEingabeAb(literal, typ);
        }
        if (typ == deu::Wertart::GANZZAHL) {
            if (deu::rundeZurGeraden(wert.ganz, wert.komma) != deu::Zahlstatus::OK) {
                brichEingabeAb(literal, typ);
            }
            warneRundung(wert.komma, wert.ganz);
        }
    }
    speichere(ziel, wert);
}
