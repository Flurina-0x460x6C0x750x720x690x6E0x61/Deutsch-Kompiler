/**
 * @file Zwischencode.cpp
 * @brief Prüfung und Textdarstellung des Zwischencodes.
 */
#include "Zwischencode.hpp"

#include <algorithm>

namespace deutsch::codegen {
namespace {

/**
 * @brief Prüft die Nummer eines Operanden.
 * @param o Operand. @param f Funktion, in der er steht. @param modul Modul.
 * @return true, wenn Slot bzw. Konstante existieren.
 */
bool istGueltig(const Operand& o, const ZcFunktion& f, const ZcModul& modul) {
    switch (o.ort) {
    case Ort::NULLZEIGER:
    case Ort::ZAHL: return !o.istFeld;
    case Ort::LOKAL:
    case Ort::INDIREKT: return o.index < f.slots;
    case Ort::GLOBAL: return o.index < modul.globale;
    case Ort::KONSTANTE: return o.index < modul.konstanten.size() && !o.istFeld;
    }
    return false;
}

/** @brief Prüft eine Funktion. @param f Funktion. @param modul Modul. @return Leer oder Beschreibung des Verstoßes. */
std::string pruefeFunktion(const ZcFunktion& f, const ZcModul& modul) {
    std::vector<int> gesetzt(f.marken, 0);
    for (const ZcParameter& p : f.parameter) {
        if (p.slot >= f.slots) return "Parameter ohne Slot";
    }
    for (const Befehl& b : f.befehle) {
        if (b.art == Befehlsart::MARKE) {
            if (b.marke >= f.marken) return "unbekannte Marke";
            ++gesetzt[b.marke];
        }
    }
    if (std::any_of(gesetzt.begin(), gesetzt.end(), [](int n) { return n != 1; })) return "Marke nicht genau einmal gesetzt";
    for (std::size_t i = 0; i < f.befehle.size(); ++i) {
        const Befehl& b = f.befehle[i];
        for (const Operand& o : b.operanden) {
            if (!istGueltig(o, f, modul)) return "ungültiger Operand";
        }
        std::size_t anzahl = 0;
        switch (b.art) {
        case Befehlsart::LAUFZEITAUFRUF:
            if (b.name.empty()) return "Aufruf ohne Namen";
            continue;
        case Befehlsart::FUNKTIONSAUFRUF:
            if (b.marke >= modul.funktionen.size()) return "unbekannte Funktion";
            anzahl = modul.funktionen[b.marke].parameter.size();
            break;
        case Befehlsart::KOPIERE: anzahl = 2; break;
        case Befehlsart::NULLE: anzahl = 1; break;
        case Befehlsart::SPRUNG_WENN:
            if (i == 0 || (f.befehle[i - 1].art != Befehlsart::LAUFZEITAUFRUF)) return "Sprung ohne Ergebnis";
            [[fallthrough]];
        case Befehlsart::SPRUNG:
            if (b.marke >= f.marken) return "unbekannte Marke";
            break;
        case Befehlsart::MARKE:
        case Befehlsart::RUECKGABE: break;
        }
        if (b.operanden.size() != anzahl) return "falsche Anzahl der Operanden";
    }
    if (f.befehle.empty() || f.befehle.back().art != Befehlsart::RUECKGABE) return "Funktion ohne Ende";
    return {};
}

/** @brief Stellt einen Operanden dar. @param o Operand. @return Text, z. B. "l3", "*l0", "g1.2", "k5", "#7". */
std::string text(const Operand& o) {
    std::string aus;
    switch (o.ort) {
    case Ort::NULLZEIGER: return "null";
    case Ort::ZAHL: return "#" + std::to_string(o.zahl);
    case Ort::LOKAL: aus = "l"; break;
    case Ort::INDIREKT: aus = "*l"; break;
    case Ort::GLOBAL: aus = "g"; break;
    case Ort::KONSTANTE: aus = "k"; break;
    }
    aus += std::to_string(o.index);
    if (o.istFeld) aus += "." + std::to_string(o.feld);
    return aus;
}

/** @brief Stellt eine Bedingung dar. @param b Bedingung. @return Vergleichszeichen. */
std::string text(Bedingung b) {
    switch (b) {
    case Bedingung::GROESSER: return ">";
    case Bedingung::KLEINER: return "<";
    case Bedingung::GROESSER_GLEICH: return ">=";
    case Bedingung::KLEINER_GLEICH: return "<=";
    case Bedingung::GLEICH: return "==";
    case Bedingung::UNGLEICH: return "!=";
    }
    return "?";
}

/** @brief Stellt einen Befehl dar. @param b Befehl. @return Text ohne Zeilenumbruch. */
std::string text(const Befehl& b) {
    std::string aus;
    switch (b.art) {
    case Befehlsart::LAUFZEITAUFRUF: aus = "  rufe " + b.name; break;
    case Befehlsart::FUNKTIONSAUFRUF: aus = "  rufe f" + std::to_string(b.marke); break;
    case Befehlsart::KOPIERE: aus = "  kopiere"; break;
    case Befehlsart::NULLE: aus = "  nulle"; break;
    case Befehlsart::MARKE: aus = "m" + std::to_string(b.marke) + ":"; break;
    case Befehlsart::SPRUNG: aus = "  springe m" + std::to_string(b.marke); break;
    case Befehlsart::SPRUNG_WENN: aus = "  springe m" + std::to_string(b.marke) + " wenn " + text(b.bedingung) + " 0"; break;
    case Befehlsart::RUECKGABE: aus = "  zurück"; break;
    }
    for (const Operand& o : b.operanden) aus += " " + text(o);
    return aus;
}

} // namespace

/**
 * @brief Prüft die Regeln des Zwischencodes.
 *
 * Geprüft werden Nummern von Slots, Konstanten, Funktionen und Marken, die
 * Anzahl der Operanden, der Platz von SPRUNG_WENN und das Funktionsende.
 * @param modul Modul.
 * @return Leer, wenn alles stimmt, sonst eine Beschreibung des ersten Verstoßes.
 */
std::string pruefe(const ZcModul& modul) {
    if (modul.funktionen.empty()) return "kein Hauptprogramm";
    for (std::size_t i = 0; i < modul.funktionen.size(); ++i) {
        const std::string verstoss = pruefeFunktion(modul.funktionen[i], modul);
        if (!verstoss.empty()) return "Zwischencode, Funktion " + std::to_string(i) + ": " + verstoss;
    }
    return {};
}

/**
 * @brief Stellt ein Modul als stabilen Text dar (für Tests).
 * @param modul Modul.
 * @return Je Befehl eine Zeile.
 */
std::string alsText(const ZcModul& modul) {
    std::string aus = "globale " + std::to_string(modul.globale) + "\n";
    for (std::size_t i = 0; i < modul.konstanten.size(); ++i) {
        const ZcKonstante& k = modul.konstanten[i];
        aus += "k" + std::to_string(i) + " = ";
        if (k.istText) {
            aus += "\"" + k.text + "\"";
        } else {
            for (std::size_t w = 0; w < k.worte.size(); ++w) aus += (w == 0 ? "" : " ") + std::to_string(k.worte[w]);
        }
        aus += "\n";
    }
    for (std::size_t i = 0; i < modul.funktionen.size(); ++i) {
        const ZcFunktion& f = modul.funktionen[i];
        aus += "funktion f" + std::to_string(i) + " slots " + std::to_string(f.slots);
        for (const ZcParameter& p : f.parameter) aus += (p.alsAdresse ? " *l" : " l") + std::to_string(p.slot);
        aus += "\n";
        for (const Befehl& b : f.befehle) aus += text(b) + "\n";
    }
    return aus;
}

} // namespace deutsch::codegen
