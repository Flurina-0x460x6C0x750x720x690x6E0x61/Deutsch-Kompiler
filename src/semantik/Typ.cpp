/**
 * @file Typ.cpp
 * @brief Hilfsfunktionen zu den Typen der Sprache (REQ-SYN-01).
 */
#include "deutsch/semantik/Typ.hpp"

#include <algorithm>

namespace deutsch::semantik {
namespace {

/** @brief Liefert den Namen einer Wertart. @param art Wertart. @return "int", "double" oder "str". */
std::string artname(Wertart art) {
    switch (art) {
    case Wertart::GANZZAHL: return "int";
    case Wertart::KOMMAZAHL: return "double";
    case Wertart::TEXT: break;
    }
    return "str";
}

} // namespace

/** @brief Erzeugt den Typ eines Einzelwerts. @param art Wertart. @return Typ. */
Typ einzelwert(Wertart art) {
    Typ typ;
    typ.art = TypArt::EINZELWERT;
    typ.element = art;
    return typ;
}

/** @brief Erzeugt einen Listentyp. @param art Elementart. @return Typ. */
Typ listeVon(Wertart art) {
    Typ typ;
    typ.art = TypArt::LISTE;
    typ.element = art;
    return typ;
}

/** @brief Prüft auf int oder double. @param typ Typ. @return true bei einer Zahl. */
bool istZahl(const Typ& typ) {
    return typ.art == TypArt::EINZELWERT && typ.element != Wertart::TEXT;
}

/** @brief Prüft auf str. @param typ Typ. @return true bei einem Text. */
bool istText(const Typ& typ) {
    return typ.art == TypArt::EINZELWERT && typ.element == Wertart::TEXT;
}

/** @brief Liefert den Typnamen für Meldungen. @param typ Typ. @return Typname; bei Strukturen der Strukturname. */
std::string typname(const Typ& typ) {
    switch (typ.art) {
    case TypArt::EINZELWERT: return artname(typ.element);
    case TypArt::LISTE: return "list<" + artname(typ.element) + ">";
    case TypArt::ARRAY: return "array";
    case TypArt::STRUKTUR: return typ.struktur != nullptr ? typ.struktur->name : "struct";
    case TypArt::WAHRHEIT: return "bool";
    case TypArt::KEIN: return "void";
    case TypArt::UNBEKANNT:
    case TypArt::FEHLER: break;
    }
    return "unbekannt";
}

/** @brief Liefert die gemeinsame Elementart gemischter Listen (int → double → str). @param a Art. @param b Art. @return Gemeinsame Art. */
Wertart gemeinsameArt(Wertart a, Wertart b) {
    // Die Zahlenwerte von Wertart sind in genau dieser Reihenfolge geordnet.
    return std::max(a, b);
}

} // namespace deutsch::semantik
