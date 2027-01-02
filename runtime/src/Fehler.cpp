/**
 * @file Fehler.cpp
 * @brief Meldungen des laufenden Programms und Programmende (REQ-SEM-06, REQ-SEM-07).
 */
#include "Intern.hpp"
#include "Systemaufrufe.hpp"
#include "deutsch/diagnose/Fehlercodes.hpp"
#include "deutsch/diagnose/Fehlermeldungen.hpp"

namespace deu::laufzeit {
namespace {

/** @brief Sammelt eine Meldung, damit sie möglichst in einem Stück erscheint. */
struct Sammelpuffer {
    int kanal;
    std::size_t gefuellt = 0;
    char bytes[2048];

    /** @brief Gibt den Inhalt aus. */
    void leere() {
        schreibeAlles(kanal, bytes, gefuellt);
        gefuellt = 0;
    }
    /** @brief Hängt Bytes an. @param text Bytes. @param laenge Anzahl. */
    void haengeAn(const char* text, std::size_t laenge) {
        if (laenge > sizeof(bytes) - gefuellt) {
            leere();
            if (laenge > sizeof(bytes)) {
                schreibeAlles(kanal, text, laenge);
                return;
            }
        }
        kopiere(bytes + gefuellt, text, laenge);
        gefuellt += laenge;
    }
};

/** @brief Sucht den Platzhalter am Anfang eines Texts. @param text Text ab "<", mit Nullbyte am Ende. @param einsaetze Werte. @param anzahl Anzahl. @return Passender Eintrag oder nullptr. */
const Einsatz* findeEinsatz(const char* text, const Einsatz* einsaetze, std::size_t anzahl) {
    for (std::size_t i = 0; i < anzahl; ++i) {
        const char* name = einsaetze[i].name;
        std::size_t k = 0;
        while (name[k] != '\0' && name[k] == text[1 + k]) {
            ++k;
        }
        if (name[k] == '\0' && text[1 + k] == '>') {
            return &einsaetze[i];
        }
    }
    return nullptr;
}

} // namespace

/** @brief Gibt eine Meldung mit Zeilenumbruch aus, vorher alle gepufferten Ausgaben. @param kanal 1 (stdout) oder 2 (stderr). @param vorlage Makro aus Fehlermeldungen.hpp. @param einsaetze Werte der Platzhalter. @param anzahl Anzahl der Werte. */
void melde(int kanal, const char* vorlage, const Einsatz* einsaetze, std::size_t anzahl) {
    leereAusgabe();
    Sammelpuffer puffer{};
    puffer.kanal = kanal;
    while (*vorlage != '\0') {
        if (*vorlage == '<') {
            const Einsatz* einsatz = findeEinsatz(vorlage, einsaetze, anzahl);
            if (einsatz != nullptr) {
                puffer.haengeAn(einsatz->wert.text, einsatz->wert.laenge);
                vorlage += laengeVon(einsatz->name) + 2;
                continue;
            }
        }
        puffer.haengeAn(vorlage, 1);
        ++vorlage;
    }
    puffer.haengeAn("\n", 1);
    puffer.leere();
}

/** @brief Beendet den Prozess ohne weitere Ausgabe. @param exitcode Exit-Code. */
void beende(int exitcode) {
    for (;;) {
        rufeSystem(Aufruf::EXIT_GROUP, exitcode);
    }
}

/** @brief Gibt einen Laufzeitfehler auf stderr aus und beendet das Programm. @param exitcode Exit-Code. @param vorlage Makro. @param einsaetze Werte der Platzhalter. @param anzahl Anzahl der Werte. */
void brichAb(int exitcode, const char* vorlage, const Einsatz* einsaetze, std::size_t anzahl) {
    melde(2, vorlage, einsaetze, anzahl);
    beende(exitcode);
}

/** @brief Gibt den zu einem Rechenfehler gehörenden Laufzeitfehler aus. @param fehler Fehler, nicht KEINER. */
void brichRechnungAb(Rechenfehler fehler) {
    switch (fehler) {
    case Rechenfehler::GANZZAHL_AUSSERHALB:
        brichAb(EXITCODE_TYPEN_UND_SEMANTIK, LAUFZEITFEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH);
    case Rechenfehler::KOMMAZAHL_AUSSERHALB:
        brichAb(EXITCODE_TYPEN_UND_SEMANTIK, LAUFZEITFEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH);
    case Rechenfehler::NEGATIVE_WIEDERHOLUNG:
        brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_TEXT_WENIGER_ALS_NULL_MAL);
    case Rechenfehler::DIVISION_DURCH_NULL:
    case Rechenfehler::KEINER:
        break;
    }
    brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_DIVISION_DURCH_NULL);
}

} // namespace deu::laufzeit

using namespace deu::laufzeit;

/**
 * @brief Bereitet die Laufzeit vor; ruft der Programmstart auf, in Unit-Tests der Test selbst.
 * @param stapelanfang Höchste Stapeladresse, ab der abwärts nach Objektzeigern gesucht wird.
 * @param programmpfad Absoluter Pfad des laufenden Programms, endet mit Nullbyte; relative Dateipfade gelten ab seinem Ordner.
 */
void deu_initialisiere(const void* stapelanfang, const char* programmpfad) {
    setzeStapelanfang(stapelanfang);
    setzeProgrammpfad(programmpfad);
}

/** @brief Beendet das Programm mit Exit-Code 0 und gibt vorher gepufferte Ausgaben aus. */
void deu_programmende() {
    leereAusgabe();
    beende(EXITCODE_ERFOLG);
}

/**
 * @brief Löst einen Laufzeitfehler aus (REQ-SEM-06).
 * @param fehler Wert aus DeuFehler. @param anzeige Slot mit einem Text für <Wert> oder nullptr.
 */
void deu_laufzeitfehler(std::int64_t fehler, const void* anzeige) {
    if (fehler == static_cast<std::int64_t>(DeuFehler::WERT_NICHT_IN_STRUKTUR)) {
        const Einsatz einsatz{"Wert", anzeige == nullptr ? Textsicht{"", 0} : textIn(anzeige)};
        brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_WERT_NICHT_IN_STRUKTUR, &einsatz, 1);
    }
    brichAb(EXITCODE_LAUFZEITFEHLER, LAUFZEITFEHLER_RUECKGABE_OHNE_ERGEBNIS);
}
