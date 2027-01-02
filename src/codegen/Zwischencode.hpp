#ifndef ZWISCHENCODE_HPP
#define ZWISCHENCODE_HPP
/**
 * @file Zwischencode.hpp
 * @brief Eigener Zwischencode zwischen Modell und Maschinencode (NFR-01).
 *
 * Der Zwischencode ist unabhängig vom Prozessor. Alle Werte der Sprache liegen
 * in Slots (Laufzeit.hpp); gerechnet wird ausschließlich durch Aufrufe der
 * Laufzeit. Befehle kennen deshalb nur Adressen von Slots und Maschinenzahlen.
 */
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace deutsch::codegen {

/** @brief Größe eines Slots in Bytes (Laufzeit.hpp). */
inline constexpr std::int64_t SLOTGROESSE = 32;

/** @brief Worauf sich ein Operand bezieht. */
enum class Ort {
    NULLZEIGER,   ///< Nullzeiger.
    ZAHL,         ///< Maschinenzahl "zahl".
    LOKAL,        ///< Adresse des lokalen Slots "index".
    INDIREKT,     ///< Adresse, die im lokalen Slot "index" gespeichert ist (Referenzparameter, Rückgabeziel).
    GLOBAL,       ///< Adresse des globalen Slots "index".
    KONSTANTE     ///< Adresse der Konstante "index".
};

/** @brief Operand eines Befehls; außer bei ZAHL und NULLZEIGER eine Slotadresse. */
struct Operand {
    Ort ort = Ort::NULLZEIGER;   ///< Bezug.
    std::uint32_t index = 0;     ///< Nummer des Slots bzw. der Konstante.
    std::int64_t zahl = 0;       ///< Nur ZAHL.
    bool istFeld = false;        ///< Gemeint ist der Slot "feld" des Strukturobjekts, dessen Zeiger am Ort steht.
    std::uint32_t feld = 0;      ///< Nur bei istFeld: Feldnummer ab 0.
    /** @brief Vergleicht alle Angaben. */
    bool operator==(const Operand&) const = default;
};

/** @brief Art eines Befehls. */
enum class Befehlsart {
    LAUFZEITAUFRUF,     ///< Ruft "name" mit "operanden" auf; das Ergebnis gilt nur für einen direkt folgenden SPRUNG_WENN.
    FUNKTIONSAUFRUF,    ///< Ruft die Funktion "marke" mit "operanden" auf.
    KOPIERE,            ///< Kopiert den Slot operanden[1] nach operanden[0].
    NULLE,              ///< Füllt den Slot operanden[0] mit 0.
    MARKE,              ///< Sprungziel "marke".
    SPRUNG,             ///< Springt zu "marke".
    SPRUNG_WENN,        ///< Springt zu "marke", wenn das Ergebnis des letzten Aufrufs "bedingung" erfüllt.
    RUECKGABE           ///< Verlässt die Funktion.
};

/** @brief Vergleich eines Aufrufergebnisses mit 0. */
enum class Bedingung { GROESSER, KLEINER, GROESSER_GLEICH, KLEINER_GLEICH, GLEICH, UNGLEICH };

/** @brief Ein Befehl; welche Felder gelten, steht bei Befehlsart. */
struct Befehl {
    Befehlsart art{};                        ///< Art.
    std::vector<Operand> operanden;          ///< Operanden.
    std::string name;                        ///< LAUFZEITAUFRUF: Symbol der Laufzeit.
    std::uint32_t marke = 0;                 ///< Marke bzw. Nummer der Funktion.
    Bedingung bedingung = Bedingung::GLEICH; ///< SPRUNG_WENN.
};

/** @brief Parameter einer Funktion; übergeben wird immer eine Slotadresse. */
struct ZcParameter {
    std::uint32_t slot = 0;     ///< Lokaler Slot, der den Parameter aufnimmt.
    bool alsAdresse = false;    ///< true: Die Adresse selbst wird gespeichert; false: der Inhalt des Slots wird kopiert.
};

/** @brief Funktion; die Parameter werden vor dem ersten Befehl übernommen. */
struct ZcFunktion {
    std::vector<ZcParameter> parameter;   ///< Parameter in Reihenfolge.
    std::uint32_t slots = 0;              ///< Anzahl der lokalen Slots.
    std::uint32_t marken = 0;             ///< Anzahl der vergebenen Marken.
    std::vector<Befehl> befehle;          ///< Befehle; der letzte ist RUECKGABE.
};

/** @brief Unveränderlicher Slot. */
struct ZcKonstante {
    bool istText = false;                    ///< Der Slot verweist auf ein Textobjekt mit dem Inhalt "text".
    std::array<std::uint64_t, 4> worte{};    ///< Inhalt bei Zahlen.
    std::string text;                        ///< Inhalt bei Texten.
};

/** @brief Ganzes Programm; Funktion 0 ist das Hauptprogramm. */
struct ZcModul {
    std::vector<ZcFunktion> funktionen;    ///< Alle erreichbaren Funktionen.
    std::vector<ZcKonstante> konstanten;   ///< Konstanten ohne Duplikate.
    std::uint32_t globale = 0;             ///< Anzahl der globalen Slots.
};

/**
 * @brief Prüft die Regeln des Zwischencodes.
 *
 * Geprüft werden Nummern von Slots, Konstanten, Funktionen und Marken, die
 * Anzahl der Operanden, der Platz von SPRUNG_WENN und das Funktionsende.
 * @param modul Modul.
 * @return Leer, wenn alles stimmt, sonst eine Beschreibung des ersten Verstoßes.
 */
std::string pruefe(const ZcModul& modul);

/**
 * @brief Stellt ein Modul als stabilen Text dar (für Tests).
 * @param modul Modul.
 * @return Je Befehl eine Zeile.
 */
std::string alsText(const ZcModul& modul);

} // namespace deutsch::codegen
#endif // ZWISCHENCODE_HPP
