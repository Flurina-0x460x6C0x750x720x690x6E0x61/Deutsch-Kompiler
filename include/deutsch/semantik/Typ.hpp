#ifndef TYP_HPP
#define TYP_HPP
/**
 * @file Typ.hpp
 * @brief Typen der Sprache (REQ-SYN-01).
 */
#include <cstdint>
#include <string>
#include <vector>

#include "deutsch/quelle/Quellposition.hpp"
#include "deutsch_laufzeit/Rechnung.hpp"

namespace deutsch::semantik {

/** @brief Grundart eines Einzelwerts: GANZZAHL, KOMMAZAHL oder TEXT. */
using Wertart = deu::Wertart;

/** @brief Art eines Typs. */
enum class TypArt {
    EINZELWERT,   ///< int, double oder str; siehe Typ::element.
    LISTE,        ///< list<T> mit Typ::element.
    ARRAY,        ///< Array mit Typ::element, zeilen und felder.
    STRUKTUR,     ///< Strukturvariable, siehe Typ::struktur.
    WAHRHEIT,     ///< Ergebnis einer Bedingung; nie Typ einer Variable.
    KEIN,         ///< void.
    UNBEKANNT,    ///< Noch nicht ermittelt; kommt im fertigen Modell nicht vor.
    FEHLER        ///< Folge eines gemeldeten Fehlers; kommt im fehlerfreien Modell nicht vor.
};

/** @brief Feld einer Struktur. */
struct Strukturfeld {
    std::string name;                  ///< Feldname wie definiert.
    Wertart art = Wertart::TEXT;       ///< Feldtyp (REQ-SYN-01).
};

/** @brief Strukturtyp; Felder in der Reihenfolge der Definition. */
struct Strukturtyp {
    std::string name;                     ///< Strukturname.
    quelle::DateiId datei = 0;            ///< Datei der Definition.
    std::vector<Strukturfeld> felder;     ///< Felder.
};

/** @brief Typ eines Werts oder einer Variable. */
struct Typ {
    TypArt art = TypArt::UNBEKANNT;             ///< Art.
    Wertart element = Wertart::TEXT;            ///< EINZELWERT: Art; LISTE/ARRAY: Elementart.
    std::int64_t zeilen = 0;                    ///< ARRAY: Zeilen; 0 bei eindimensionalen Arrays.
    std::int64_t felder = 0;                    ///< ARRAY: Felder (je Zeile).
    const Strukturtyp* struktur = nullptr;      ///< STRUKTUR: Strukturtyp.
    /** @brief Vergleicht alle Angaben. */
    bool operator==(const Typ&) const = default;
};

/** @brief Erzeugt den Typ eines Einzelwerts. @param art Wertart. @return Typ. */
Typ einzelwert(Wertart art);
/** @brief Erzeugt einen Listentyp. @param art Elementart. @return Typ. */
Typ listeVon(Wertart art);
/** @brief Prüft auf int oder double. @param typ Typ. @return true bei einer Zahl. */
bool istZahl(const Typ& typ);
/** @brief Prüft auf str. @param typ Typ. @return true bei einem Text. */
bool istText(const Typ& typ);
/**
 * @brief Liefert den Typnamen für Meldungen.
 * @param typ Typ.
 * @return "int", "double", "str", "list<int>" …, "array", bei Strukturen der Strukturname, "void".
 */
std::string typname(const Typ& typ);
/**
 * @brief Liefert die gemeinsame Elementart gemischter Listen (int → double → str, REQ-SYN-01).
 * @param a Art. @param b Art. @return Gemeinsame Art.
 */
Wertart gemeinsameArt(Wertart a, Wertart b);

} // namespace deutsch::semantik
#endif // TYP_HPP
