/**
 * @file Zufall.cpp
 * @brief Zufallszahlen aus den Werte-Arrays des Programms (REQ-SEM-03).
 *
 * Kommazahlen werden als ganzzahliger Teil und Bruchteil getrennt geführt. Der
 * Bruchteil ist eine Festkommazahl in Vielfachen von 10^-70; damit werden die
 * Grenzen exakt verglichen und kleinere Anteile abgeschnitten.
 */
#include "Intern.hpp"
#include "Systemaufrufe.hpp"

namespace deu::laufzeit {
namespace {

__extension__ using Doppelwort = unsigned __int128;   // Erweiterung von GCC und Clang.

constexpr std::int64_t EINTRAEGE = 250001;
constexpr int STELLEN = 70;   // Nachkommastellen eines Bruchteils.

std::int64_t naechsteGanzzahl = -1;   // -1: noch kein Wert gelesen.
std::int64_t naechsterBruch = -1;

/** @brief Kommazahl als ganzzahliger Teil und Bruchteil ab 0 in 10^-70. Der Wert ist ganz + bruch. */
struct Festkomma {
    Ganzzahl ganz;
    Ganzzahl bruch;
};

/** @brief Addiert mit 256 Bit ohne Bereichsprüfung. @param a Zahl. @param b Zahl. @return Summe. */
Ganzzahl plus(const Ganzzahl& a, const Ganzzahl& b) {
    Ganzzahl summe{};
    Doppelwort uebertrag = 0;
    for (int i = 0; i < 4; ++i) {
        uebertrag += a.w[i];
        uebertrag += b.w[i];
        summe.w[i] = static_cast<std::uint64_t>(uebertrag);
        uebertrag >>= 64;
    }
    return summe;
}

/** @brief Subtrahiert mit 256 Bit ohne Bereichsprüfung. @param a Zahl. @param b Zahl. @return Differenz. */
Ganzzahl minus(const Ganzzahl& a, const Ganzzahl& b) {
    const Ganzzahl umgekehrt{{~b.w[0], ~b.w[1], ~b.w[2], ~b.w[3]}};
    return plus(plus(a, umgekehrt), ganzzahlAus(1));
}

/** @brief Multipliziert mit 10 und addiert eine Ziffer, ohne Bereichsprüfung. @param a Zahl ab 0. @param ziffer 0 bis 9. @return a * 10 + ziffer. */
Ganzzahl malZehnPlus(const Ganzzahl& a, std::uint64_t ziffer) {
    Ganzzahl ergebnis{};
    Doppelwort uebertrag = ziffer;
    for (int i = 0; i < 4; ++i) {
        uebertrag += static_cast<Doppelwort>(a.w[i]) * 10;
        ergebnis.w[i] = static_cast<std::uint64_t>(uebertrag);
        uebertrag >>= 64;
    }
    return ergebnis;
}

/** @brief Dividiert durch 10 und schneidet ab. @param a Zahl ab 0. @return a / 10. */
Ganzzahl durchZehn(const Ganzzahl& a) {
    Ganzzahl ergebnis{};
    std::uint64_t rest = 0;
    for (int i = 3; i >= 0; --i) {
        // In zwei Hälften, damit keine 128-Bit-Division (Hilfsfunktion des Compilers) nötig ist.
        const std::uint64_t oben = rest << 32 | a.w[i] >> 32;
        const std::uint64_t unten = (oben % 10) << 32 | (a.w[i] & 0xFFFFFFFFU);
        ergebnis.w[i] = (oben / 10) << 32 | unten / 10;
        rest = unten % 10;
    }
    return ergebnis;
}

/** @brief Vergleicht zwei 256-Bit-Zahlen mit Vorzeichen ohne Annahme über den Wertebereich. @param a Zahl. @param b Zahl. @return true bei a < b. */
bool kleiner(const Ganzzahl& a, const Ganzzahl& b) {
    const auto x = static_cast<std::int64_t>(a.w[3]);
    const auto y = static_cast<std::int64_t>(b.w[3]);
    if (x != y) {
        return x < y;
    }
    for (int i = 2; i >= 0; --i) {
        if (a.w[i] != b.w[i]) {
            return a.w[i] < b.w[i];
        }
    }
    return false;
}

/** @brief Liefert 10^70, den Bruchteil mit dem Wert 1. @return 10^70. */
Ganzzahl eins() {
    Ganzzahl wert = ganzzahlAus(1);
    for (int i = 0; i < STELLEN; ++i) {
        wert = malZehnPlus(wert, 0);
    }
    return wert;
}

/** @brief Prüft, ob a kleiner als b ist. @param a Zahl, bruch beliebig ab 0. @param b Zahl. @param ganzes 10^70. @return true bei a < b. */
bool kleiner(Festkomma a, const Festkomma& b, const Ganzzahl& ganzes) {
    while (!kleiner(a.bruch, ganzes)) {
        a.bruch = minus(a.bruch, ganzes);
        a.ganz = plus(a.ganz, ganzzahlAus(1));
    }
    return kleiner(a.ganz, b.ganz) || (!kleiner(b.ganz, a.ganz) && kleiner(a.bruch, b.bruch));
}

/**
 * @brief Zerlegt ein Zahl-Literal exakt; Stellen hinter 10^-70 werden abgeschnitten.
 * @param text Literal nach REQ-LEX-03, auch mit Vorzeichen und Exponent.
 * @param ganzes 10^70.
 * @param ziel Ergebnis mit 0 <= bruch < 1.
 * @return false, wenn der ganzzahlige Teil den Wertebereich der Ganzzahlen verlässt.
 */
bool zerlege(Textsicht text, const Ganzzahl& ganzes, Festkomma& ziel) {
    std::size_t i = 0;
    bool negativ = false;
    if (i < text.laenge && (text.text[i] == '-' || text.text[i] == '+')) {
        negativ = text.text[i] == '-';
        ++i;
    }
    const std::size_t anfang = i;
    std::int64_t ziffernDavor = 0;
    std::int64_t ziffern = 0;
    bool komma = false;
    for (; i < text.laenge && text.text[i] != 'e' && text.text[i] != 'E'; ++i) {
        if (text.text[i] == ',') {
            komma = true;
        } else {
            ++ziffern;
            ziffernDavor += komma ? 0 : 1;
        }
    }
    const std::size_t ende = i;
    std::int64_t exponent = 0;
    if (i < text.laenge) {
        ++i;
        bool exponentNegativ = false;
        if (i < text.laenge && (text.text[i] == '-' || text.text[i] == '+')) {
            exponentNegativ = text.text[i] == '-';
            ++i;
        }
        for (; i < text.laenge; ++i) {
            // Größere Exponenten ändern am Ergebnis nichts mehr.
            if (exponent < 1000000000) {
                exponent = exponent * 10 + (text.text[i] - '0');
            }
        }
        exponent = exponentNegativ ? -exponent : exponent;
    }

    // Stellen von links nach rechts verteilen; das Komma steht hinter "vorKomma" Ziffern.
    const std::int64_t vorKomma = ziffernDavor + exponent;
    Ganzzahl ganz{};
    Ganzzahl bruch{};
    std::int64_t stelle = 0;
    for (std::size_t k = anfang; k < ende; ++k) {
        if (text.text[k] == ',') {
            continue;
        }
        const auto ziffer = static_cast<std::uint64_t>(text.text[k] - '0');
        if (stelle < vorKomma) {
            ganz = malZehnPlus(ganz, ziffer);
            if (!imWertebereich(ganz)) {
                return false;
            }
        } else if (stelle - vorKomma < STELLEN) {
            bruch = malZehnPlus(bruch, ziffer);
        }
        ++stelle;
    }
    const Ganzzahl null{};
    for (; stelle < vorKomma && vergleiche(ganz, null) != 0; ++stelle) {
        ganz = malZehnPlus(ganz, 0);
        if (!imWertebereich(ganz)) {
            return false;
        }
    }
    // Fehlende Nachkommastellen rechts auffüllen; führende Nullen ergeben sich aus der Anzahl.
    for (std::int64_t k = ziffern > vorKomma ? ziffern - vorKomma : 0; k < STELLEN; ++k) {
        bruch = malZehnPlus(bruch, 0);
    }
    if (negativ) {
        ganz = minus(null, ganz);
        if (vergleiche(bruch, null) != 0) {
            ganz = minus(ganz, ganzzahlAus(1));
            bruch = minus(ganzes, bruch);
        }
    }
    ziel = {ganz, bruch};
    return true;
}

/** @brief Liefert den nächsten Index eines Werte-Arrays. @param zaehler Zähler des Arrays. @return Index von 0 bis 250000. */
std::int64_t naechsterIndex(std::int64_t& zaehler) {
    if (zaehler < 0) {
        // Erster Wert: Index nur aus der Systemzeit, analog zu srand(time(NULL)).
        std::int64_t zeit[2] = {};
        rufeSystem(Aufruf::CLOCK_GETTIME, 0, alsArgument(zeit));
        auto x = static_cast<std::uint64_t>(zeit[0]) * 1000000000U + static_cast<std::uint64_t>(zeit[1]);
        x = (x ^ x >> 30) * 0xBF58476D1CE4E5B9U;
        x = (x ^ x >> 27) * 0x94D049BB133111EBU;
        zaehler = static_cast<std::int64_t>((x ^ x >> 31) % static_cast<std::uint64_t>(EINTRAEGE));
    }
    const std::int64_t index = zaehler;
    zaehler = index + 1 == EINTRAEGE ? 0 : index + 1;
    return index;
}

/** @brief Liest die nächste Ganzzahl aus dem Werte-Array und bildet sie ab. @param kleinste Kleinster Wert. @param groesste Größter Wert. @return Zahl im geschlossenen Bereich. */
Ganzzahl waehleGanzzahl(const Ganzzahl& kleinste, const Ganzzahl& groesste) {
    const Ganzzahl& zufall = deu_programmbeschreibung.zufallGanzzahlen[naechsterIndex(naechsteGanzzahl)];
    const Ganzzahl anzahl = plus(minus(groesste, kleinste), ganzzahlAus(1));
    return plus(kleinste, restVon(zufall, anzahl));
}

/** @brief Liest den nächsten Bruchteil aus dem Werte-Array. @return Wert größer als 0 und kleiner als 1. */
Kommazahl waehleBruch() { return deu_programmbeschreibung.zufallBrueche[naechsterIndex(naechsterBruch)]; }

char dezimal[KOMMAZAHL_TEXT_MAX];

/** @brief Wandelt einen Bruchteil aus der Tabelle in Festkomma um. @param bruch Wert zwischen 0 und 1. @param ganzes 10^70. @return Vielfaches von 10^-70, abgeschnitten. */
Ganzzahl alsFestkomma(const Kommazahl& bruch, const Ganzzahl& ganzes) {
    Festkomma wert{};
    zerlege({dezimal, schreibe(dezimal, bruch)}, ganzes, wert);
    return wert.bruch;
}

/** @brief Wandelt einen berechneten Bruchteil in eine Kommazahl um. @param bruch Vielfaches von 10^-70, auch ab 1. @return Kommazahl. */
Kommazahl ausFestkomma(Ganzzahl bruch) {
    char text[STELLEN + 3];
    for (int i = STELLEN + 1; i >= 0; --i) {
        if (i == 1) {
            text[i] = ',';
            continue;
        }
        const Ganzzahl rest = durchZehn(bruch);
        text[i] = static_cast<char>('0' + minus(bruch, malZehnPlus(rest, 0)).w[0]);
        bruch = rest;
    }
    Kommazahl ergebnis{};
    liesKommazahl(ergebnis, text, STELLEN + 2);
    return ergebnis;
}

} // namespace

/** @brief Wählt einen zufälligen Index (Wert mod Länge, REQ-SEM-03). @param laenge Anzahl, größer als 0. @return Index von 0 bis laenge - 1. */
std::int64_t zufallsindex(std::int64_t laenge) {
    std::int64_t index = 0;

/** @brief Wandelt in eine Maschinenzahl um. @param a Zahl. @param ziel Ergebnis. @return false, wenn a nicht in 64 Bit passt (Ziel unverändert). */
    alsMaschinenzahl(waehleGanzzahl(Ganzzahl{}, ganzzahlAus(laenge - 1)), index);
    return index;
}

} // namespace deu::laufzeit

using namespace deu::laufzeit;

/** @brief Liefert eine Zufallszahl im geschlossenen Bereich (REQ-SEM-03). @param ziel Zielslot. @param von Kleinster Wert. @param bis Größter Wert. */
void deu_zufall_ganzzahl(void* ziel, const void* von, const void* bis) {
    const Slot zahl = waehleGanzzahl(*static_cast<const Slot*>(von), *static_cast<const Slot*>(bis));
    *static_cast<Slot*>(ziel) = zahl;
}

/** @brief Liefert eine zufällige Kommazahl zwischen zwei Grenzen nach dem Verfahren aus REQ-SEM-03. @param ziel Zielslot. @param untergrenze Text mit dem Zahl-Literal. @param obergrenze Text mit dem Zahl-Literal. */
void deu_zufall_kommazahl(void* ziel, const void* untergrenze, const void* obergrenze) {
    const deu::Ganzzahl ganzes = eins();
    const deu::Ganzzahl einheit = deu::ganzzahlAus(1);
    const Textsicht textA = textIn(untergrenze);
    const Textsicht textB = textIn(obergrenze);
    Festkomma unten{};
    Festkomma oben{};
    if (!zerlege(textA, ganzes, unten) || !zerlege(textB, ganzes, oben)) {
        // Annahme: Grenzen außerhalb des Wertebereichs der Ganzzahlen haben dort keinen
        // ganzzahligen Teil zur Auswahl; dann gilt Untergrenze + Breite * Bruchteil.
        deu::Kommazahl a{};
        deu::Kommazahl b{};
        deu::Kommazahl ergebnis{};
        deu::liesKommazahl(a, textA.text, textA.laenge);
        deu::liesKommazahl(b, textB.text, textB.laenge);
        const deu::Kommazahl bruch = waehleBruch();
        if (deu::subtrahiere(b, b, a) != deu::Zahlstatus::OK || deu::multipliziere(b, b, bruch) != deu::Zahlstatus::OK ||
            deu::addiere(ergebnis, a, b) != deu::Zahlstatus::OK) {
            brichRechnungAb(deu::Rechenfehler::KOMMAZAHL_AUSSERHALB);
        }
        kopiere(ziel, &ergebnis, sizeof(ergebnis));
        return;
    }

    // Effektive Grenzen: A + 10^-70 und B - 10^-70.
    unten.bruch = plus(unten.bruch, einheit);
    if (!kleiner(unten.bruch, ganzes)) {
        unten.bruch = {};
        unten.ganz = plus(unten.ganz, einheit);
    }
    if (deu::vergleiche(oben.bruch, deu::Ganzzahl{}) == 0) {
        oben.bruch = ganzes;
        oben.ganz = minus(oben.ganz, einheit);
    }
    oben.bruch = minus(oben.bruch, einheit);

    // Bei negativen Zahlen ist der ganzzahlige Teil die nächstkleinere Ganzzahl,
    // damit ganz + bruch wie bei positiven Zahlen gilt (Annahme).
    deu::Kommazahl bruchteil = waehleBruch();
    Festkomma summe{waehleGanzzahl(unten.ganz, oben.ganz), alsFestkomma(bruchteil, ganzes)};
    bool berechnet = false;
    const auto wendeFormelAn = [&] {
        summe.bruch = plus(durchZehn(summe.bruch), unten.bruch);
        berechnet = true;
    };
    const auto zuGross = [&] { return !kleiner(summe, {oben.ganz, plus(oben.bruch, einheit)}, ganzes); };
    bool neueGanzzahl = false;
    for (;;) {
        if (kleiner(summe, unten, ganzes)) {
            wendeFormelAn();
        }
        for (int anwendung = 0; anwendung < 2 && zuGross(); ++anwendung) {
            wendeFormelAn();
        }
        if (!zuGross()) {
            break;
        }
        if (!neueGanzzahl) {
            summe.ganz = waehleGanzzahl(unten.ganz, oben.ganz);
        } else {
            bruchteil = waehleBruch();
            summe.bruch = alsFestkomma(bruchteil, ganzes);
            berechnet = false;
        }
        neueGanzzahl = !neueGanzzahl;
    }
    if (berechnet) {
        bruchteil = ausFestkomma(summe.bruch);
    }
    deu::Kommazahl ergebnis{};
    deu::addiere(ergebnis, deu::alsKommazahl(summe.ganz), bruchteil);
    kopiere(ziel, &ergebnis, sizeof(ergebnis));
}
