#ifndef KONSTANTENFALTUNG_HPP
#define KONSTANTENFALTUNG_HPP
/**
 * @file Konstantenfaltung.hpp
 * @brief Werte, die beim Kompilieren feststehen, und das Rechnen mit ihnen.
 *
 * Gerechnet wird mit denselben Funktionen wie in der Laufzeit (Rechnung.hpp),
 * damit Kompiler und erzeugtes Programm dieselben Ergebnisse liefern.
 */
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "deutsch/semantik/Typ.hpp"
#include "deutsch_laufzeit/Rechnung.hpp"

namespace deutsch::semantik {

/** @brief Beim Kompilieren bekannter Einzelwert. */
struct Konst {
    Wertart art = Wertart::GANZZAHL;   ///< Art; bestimmt das gültige Feld.
    deu::Ganzzahl ganz{};              ///< Bei GANZZAHL.
    deu::Kommazahl komma{};            ///< Bei KOMMAZAHL.
    std::string text;                  ///< Bei TEXT.
};
using OptKonst = std::optional<Konst>;

/** @brief Längster Text in Bytes, der beim Kompilieren berechnet wird; längere Texte entstehen erst zur Laufzeit. */
inline constexpr std::size_t MAX_TEXTLAENGE = std::size_t{1} << 20U;

/** @brief Erzeugt eine Ganzzahl. @param wert Zahl. @return Konstante. */
Konst konstAus(std::int64_t wert);
/** @brief Erzeugt einen Text. @param text Inhalt. @return Konstante. */
Konst konstAus(std::string text);
/** @brief Liefert den Standardwert einer Art (REQ-SYN-01). @param art Art. @return 0, 0,0 oder "". */
Konst standardwert(Wertart art);
/** @brief Prüft auf gleiche Art und gleichen Wert. @param a Wert. @param b Wert. @return true bei Gleichheit. */
bool gleich(const Konst& a, const Konst& b);
/** @brief Stellt einen Wert dezimal bzw. als Text dar. @param wert Wert. @return Text wie bei einer Ausgabe. */
std::string alsText(const Konst& wert);

/** @brief Ergebnis einer Rechnung mit Konstanten. */
struct Konstantenrechnung {
    deu::Rechenfehler fehler = deu::Rechenfehler::KEINER;       ///< Fehler; dann fehlt wert.
    OptKonst wert;                                              ///< Ergebnis; fehlt auch bei zu langen Texten.
    deu::Textumwandlung links = deu::Textumwandlung::KEINE;     ///< Umwandlung des linken Operanden.
    deu::Textumwandlung rechts = deu::Textumwandlung::KEINE;    ///< Umwandlung des rechten Operanden.
    bool textWiederholt = false;                                ///< Ein Text wurde wiederholt.
    bool textIstRechts = false;                                 ///< Der wiederholte Text war der rechte Operand.
    bool gerundet = false;                                      ///< Die Anzahl der Wiederholungen wurde gerundet.
    std::string vorher;                                         ///< Bei gerundet: geschriebene Anzahl.
    std::string nachher;                                        ///< Bei gerundet: gerundete Anzahl.
};

/**
 * @brief Rechnet zwei Konstanten nach REQ-SYN-14.
 * @param op Operation. @param a Linker Operand. @param b Rechter Operand.
 * @param ziel Art des Speicherziels; das Ergebnis wird nicht in sie umgewandelt.
 * @return Ergebnis mit allen Anlässen für Warnungen.
 */
Konstantenrechnung rechneKonst(deu::Rechenart op, const Konst& a, const Konst& b, deu::Zielart ziel);

/** @brief Ergebnis einer Umwandlung von Konstanten. */
struct Konstantenumwandlung {
    deu::Rechenfehler fehler = deu::Rechenfehler::KEINER;      ///< Fehler; dann ist wert ungültig.
    Konst wert;                                                ///< Umgewandelter Wert.
    deu::Textumwandlung text = deu::Textumwandlung::KEINE;     ///< Anlass der Warnung String → Zahl.
    bool gerundet = false;                                     ///< Kommazahl → Ganzzahl.
    std::string vorher;                                        ///< Bei gerundet: Wert vor der Rundung.
};

/** @brief Wandelt eine Konstante um (REQ-SYN-02). @param wert Wert. @param ziel Zielart. @return Ergebnis mit Warnungsanlässen. */
Konstantenumwandlung wandleKonst(const Konst& wert, Wertart ziel);
/** @brief Wandelt einen Text in seine Zahl um (REQ-SYN-02). @param text Konstante der Art TEXT. @return Ganzzahl oder Kommazahl. */
Konstantenumwandlung zahlAusText(const Konst& text);
/** @brief Prüft auf einen Zahl-String (REQ-SYN-02). @param text Text. @return true bei einem Zahl-String. */
bool istZahlString(std::string_view text);
/** @brief Vergleicht zwei Zahlen. @param a Zahl. @param b Zahl. @return -1, 0 oder 1. */
int vergleicheZahlen(const Konst& a, const Konst& b);
/** @brief Liest eine Position. @param wert Konstante. @return Zahl, wenn sie eine Ganzzahl in 64 Bit ist. */
std::optional<std::int64_t> alsIndex(const Konst& wert);

/**
 * @brief Prüft exakt dezimal, ob zwei Zahl-Literale mindestens 0,2 auseinanderliegen (REQ-SEM-03).
 * @param von Literal der Untergrenze. @param bis Literal der Obergrenze.
 * @return true, wenn bis - von >= 0,2.
 */
bool istBreitGenug(std::string_view von, std::string_view bis);

} // namespace deutsch::semantik
#endif // KONSTANTENFALTUNG_HPP
