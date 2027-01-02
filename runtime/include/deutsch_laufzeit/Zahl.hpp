#ifndef ZAHL_HPP
#define ZAHL_HPP
/**
 * @file Zahl.hpp
 * @brief Zahlen der Sprache: 256-Bit-Ganzzahlen und IEEE 754 binary256 (REQ-SYN-01).
 *
 * Wird unverändert in der Laufzeit UND im Kompiler (Konstantenfaltung)
 * verwendet, damit beide gleich rechnen. Die Umsetzung verwendet deshalb
 * weder libc noch C++-Standardbibliothek noch dynamischen Speicher.
 */
#include <cstddef>
#include <cstdint>

namespace deu {

/** @brief Ganzzahl mit 256 Bit im Zweierkomplement, niederwertiges Wort zuerst. */
struct Ganzzahl { std::uint64_t w[4]; };

/** @brief IEEE 754 binary256 (1 Vorzeichen-, 19 Exponenten-, 236 Mantissenbits), niederwertiges Wort zuerst. */
struct Kommazahl { std::uint64_t w[4]; };

/** @brief Ergebnis einer Rechnung oder Umwandlung. */
enum class Zahlstatus {
    OK,                   ///< Ergebnis gültig.
    AUSSERHALB,           ///< Ergebnis außerhalb des Wertebereichs (REQ-SYN-01); Ziel unverändert.
    DIVISION_DURCH_NULL   ///< Divisor ist 0; Ziel unverändert.
};

/** @brief Größe eines Puffers, der jede Ganzzahl als Text aufnimmt. */
inline constexpr std::size_t GANZZAHL_TEXT_MAX = 80;
/** @brief Größe eines Puffers, der jede Kommazahl als Text aufnimmt. */
inline constexpr std::size_t KOMMAZAHL_TEXT_MAX = 79200;

// Wertebereich: -2^128 bis 2^128 - 1, wie ihn die Meldungstexte in REQ-SYN-01
// nennen. Gespeichert wird in 256 Bit.
//
// In allen Funktionen darf "ziel" zugleich Operand sein (auch beide Operanden).

/** @brief Wandelt eine Maschinenzahl um. @param wert Zahl. @return Ganzzahl mit gleichem Wert. */
Ganzzahl ganzzahlAus(std::int64_t wert);
/** @brief Prüft den Wertebereich -2^128 bis 2^128 - 1. @param a Zahl. @return true, wenn a im Wertebereich liegt. */
bool imWertebereich(const Ganzzahl& a);
/** @brief Wandelt in eine Maschinenzahl um. @param a Zahl. @param ziel Ergebnis. @return false, wenn a nicht in 64 Bit passt (Ziel unverändert). */
bool alsMaschinenzahl(const Ganzzahl& a, std::int64_t& ziel);
/** @brief Addiert. @param ziel Ergebnis. @param a Erster Summand. @param b Zweiter Summand. @return OK oder AUSSERHALB. */
Zahlstatus addiere(Ganzzahl& ziel, const Ganzzahl& a, const Ganzzahl& b);
/** @brief Subtrahiert. @param ziel Ergebnis a - b. @param a Minuend. @param b Subtrahend. @return OK oder AUSSERHALB. */
Zahlstatus subtrahiere(Ganzzahl& ziel, const Ganzzahl& a, const Ganzzahl& b);
/** @brief Multipliziert. @param ziel Ergebnis. @param a Erster Faktor. @param b Zweiter Faktor. @return OK oder AUSSERHALB. */
Zahlstatus multipliziere(Ganzzahl& ziel, const Ganzzahl& a, const Ganzzahl& b);
/** @brief Negiert. @param ziel Ergebnis -a. @param a Zahl. @return OK oder AUSSERHALB (bei -2^128). */
Zahlstatus negiere(Ganzzahl& ziel, const Ganzzahl& a);
/** @brief Vergleicht. @param a Links. @param b Rechts. @return -1, 0 oder 1 für kleiner, gleich, größer. */
int vergleiche(const Ganzzahl& a, const Ganzzahl& b);
/**
 * @brief Liefert den nichtnegativen Rest einer Division (Bereichsabbildung, REQ-SEM-03).
 * @param a Dividend ab 0, als vorzeichenlose 256-Bit-Zahl.
 * @param b Divisor größer als 0, als vorzeichenlose 256-Bit-Zahl.
 * @return a mod b.
 */
Ganzzahl restVon(const Ganzzahl& a, const Ganzzahl& b);

/** @brief Addiert mit Rundung zur geraden Zahl. @param ziel Ergebnis. @param a Erster Summand. @param b Zweiter Summand. @return OK oder AUSSERHALB. Beträge unter dem kleinsten normalisierten Wert (2^-262142) ergeben 0,0, auch bei negativem Vorzeichen; -0,0 entsteht nie. Maßgeblich ist der auf 237 Bits gerundete Betrag: Was knapp darunter liegt und auf 2^-262142 aufgerundet wird, ergibt 2^-262142 und nicht 0,0. */
Zahlstatus addiere(Kommazahl& ziel, const Kommazahl& a, const Kommazahl& b);
/** @brief Subtrahiert; Rundung und kleine Beträge wie beim Addieren. @param ziel Ergebnis a - b. @param a Minuend. @param b Subtrahend. @return OK oder AUSSERHALB. */
Zahlstatus subtrahiere(Kommazahl& ziel, const Kommazahl& a, const Kommazahl& b);
/** @brief Multipliziert; Rundung und kleine Beträge wie beim Addieren. @param ziel Ergebnis. @param a Erster Faktor. @param b Zweiter Faktor. @return OK oder AUSSERHALB. */
Zahlstatus multipliziere(Kommazahl& ziel, const Kommazahl& a, const Kommazahl& b);
/** @brief Dividiert; Rundung und kleine Beträge wie beim Addieren. @param ziel Ergebnis a / b. @param a Dividend. @param b Divisor. @return OK, AUSSERHALB oder DIVISION_DURCH_NULL. */
Zahlstatus dividiere(Kommazahl& ziel, const Kommazahl& a, const Kommazahl& b);
/** @brief Negiert; 0,0 bleibt 0,0. @param ziel Ergebnis -a. @param a Zahl. */
void negiere(Kommazahl& ziel, const Kommazahl& a);
/** @brief Vergleicht. @param a Links. @param b Rechts. @return -1, 0 oder 1 für kleiner, gleich, größer. */
int vergleiche(const Kommazahl& a, const Kommazahl& b);

/** @brief Wandelt eine Ganzzahl in die nächste Kommazahl um. @param a Zahl. @return Kommazahl (im Wertebereich exakt). */
Kommazahl alsKommazahl(const Ganzzahl& a);
/** @brief Rundet mathematisch zur geraden Zahl (2,5 → 2; 3,5 → 4; -2,5 → -2; REQ-SYN-02). @param ziel Ergebnis. @param a Zahl. @return OK oder AUSSERHALB. */
Zahlstatus rundeZurGeraden(Ganzzahl& ziel, const Kommazahl& a);

/**
 * @brief Schreibt eine Ganzzahl dezimal, negative mit führendem Minus.
 * @param puffer Ziel mit mindestens GANZZAHL_TEXT_MAX Bytes; ohne Nullbyte am Ende.
 * @param a Zahl.
 * @return Anzahl der geschriebenen Bytes.
 */
std::size_t schreibe(char* puffer, const Ganzzahl& a);
/**
 * @brief Schreibt eine Kommazahl in der kürzesten exakten Darstellung (REQ-SYN-18).
 *
 * Immer ohne Exponent, mit Dezimalkomma und mindestens einer Nachkommastelle
 * ("1,25", "5,0", "0,00001", "100000,0"). "Kürzeste" heißt: so wenige Ziffern,
 * dass das Zurücklesen dieselbe Zahl ergibt, aber höchstens 71 gültige Ziffern
 * (REQ-SYN-01: eine Stelle vor und 70 nach dem Komma); reichen 71 nicht, wird auf 71 gerundet.
 * Gibt es mehrere gleich kurze, gilt die, die dem genauen Wert am nächsten liegt, bei gleichem
 * Abstand die mit gerader letzter Ziffer.
 * @param puffer Ziel mit mindestens KOMMAZAHL_TEXT_MAX Bytes; ohne Nullbyte am Ende.
 * @param a Zahl.
 * @return Anzahl der geschriebenen Bytes.
 */
std::size_t schreibe(char* puffer, const Kommazahl& a);

/** @brief Art eines Texts bei der Umwandlung in eine Zahl (REQ-SYN-02). */
enum class Textart {
    GANZZAHL,        ///< Zahl-String vom Typ int, z. B. "22", "1e5", " 5 ", "+5".
    KOMMAZAHL,       ///< Zahl-String vom Typ double, z. B. "1,25", "1e-5", "1,0e0".
    NUR_LEERRAUM,    ///< Mindestens ein Zeichen, nur Leerzeichen und Tabulatoren; ergibt 0.
    TEXT             ///< Jeder andere Text, auch der leere; ergibt die UTF-8-Byte-Summe ("" ergibt 0).
};

/** @brief Zerlegung eines Texts bei der Umwandlung in eine Zahl. */
struct Textanalyse {
    Textart art;           ///< Art des Texts.
    std::size_t vorne;     ///< Anzahl führender Leerzeichen und Tabulatoren (0 bei TEXT).
    std::size_t hinten;    ///< Anzahl nachstehender Leerzeichen und Tabulatoren (0 bei TEXT und NUR_LEERRAUM).
};

/**
 * @brief Bestimmt, ob ein Text ein Zahl-String ist (REQ-SYN-02, REQ-LEX-03).
 *
 * Zahl-String: optional Leerraum, optional "+" oder "-", Ziffern, optional
 * Komma und Ziffern, optional e/E mit optionalem Vorzeichen und Ziffern,
 * optional Leerraum. Mit Exponent ist er KOMMAZAHL, wenn er mehr
 * Nachkommastellen hat, als der Exponent angibt, oder der Exponent kleiner als 0 ist. Der
 * Exponent "-0" ist 0: "1e-0" ist GANZZAHL, "1,0e-0" KOMMAZAHL.
 * @param text UTF-8-Bytes.
 * @param laenge Anzahl der Bytes.
 * @return Art und Leerraum.
 */
Textanalyse analysiere(const char* text, std::size_t laenge);
/** @brief Summiert alle Bytes vorzeichenlos. @param text Bytes. @param laenge Anzahl. @return Byte-Summe ("Anna" → 382). */
Ganzzahl byteSumme(const char* text, std::size_t laenge);
/**
 * @brief Liest eine Ganzzahl aus einem Text der Art GANZZAHL.
 *
 * Der Leerraum am Rand zählt nicht mit. Ist die Mantisse 0, ist das Ergebnis 0 und OK, auch bei
 * beliebig großem Exponenten ("0e99999999999999999999"); "-0" ergibt 0.
 * @param ziel Ergebnis. @param text Text. @param laenge Anzahl der Bytes.
 * @return OK oder AUSSERHALB (auch bei sehr großen Exponenten).
 */
Zahlstatus liesGanzzahl(Ganzzahl& ziel, const char* text, std::size_t laenge);
/**
 * @brief Liest eine Kommazahl aus einem Text der Art GANZZAHL oder KOMMAZAHL, korrekt gerundet.
 *
 * Der Leerraum am Rand zählt nicht mit. "-0,0" und jede andere Mantisse 0 ergeben bei beliebigem
 * Exponenten 0,0 ohne Vorzeichen. Für Beträge um den kleinsten normalisierten Wert gilt dasselbe
 * wie beim Addieren.
 * @param ziel Ergebnis. @param text Text. @param laenge Anzahl der Bytes.
 * @return OK oder AUSSERHALB; zu kleine Beträge ergeben 0,0.
 */
Zahlstatus liesKommazahl(Kommazahl& ziel, const char* text, std::size_t laenge);

} // namespace deu
#endif // ZAHL_HPP
