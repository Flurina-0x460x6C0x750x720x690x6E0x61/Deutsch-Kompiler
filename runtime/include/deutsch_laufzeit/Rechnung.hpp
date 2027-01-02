#ifndef RECHNUNG_HPP
#define RECHNUNG_HPP
/**
 * @file Rechnung.hpp
 * @brief Rechnen und Umwandeln beliebiger Werte nach REQ-SYN-02 und REQ-SYN-14.
 *
 * Wie Zahl.hpp gemeinsam von Kompiler und Laufzeit verwendet; ohne libc,
 * ohne C++-Standardbibliothek. Texte entstehen über einen Speichergeber.
 */
#include "deutsch_laufzeit/Zahl.hpp"

namespace deu {

/** @brief Art eines Werts; die Zahlenwerte sind Teil der Laufzeit-ABI. */
enum class Wertart : std::int64_t { GANZZAHL = 0, KOMMAZAHL = 1, TEXT = 2 };
/** @brief Rechenoperation; die Zahlenwerte sind Teil der Laufzeit-ABI. */
enum class Rechenart : std::int64_t { SUMME = 0, DIFFERENZ = 1, PRODUKT = 2, QUOTIENT = 3 };

/** @brief Ein Wert; gültig ist das zur Art gehörende Feld. */
struct Wert {
    Wertart art = Wertart::GANZZAHL;   ///< Art des Werts.
    Ganzzahl ganz{};                   ///< Bei GANZZAHL.
    Kommazahl komma{};                 ///< Bei KOMMAZAHL.
    const char* text = nullptr;        ///< Bei TEXT: UTF-8-Bytes ohne Nullbyte.
    std::size_t laenge = 0;            ///< Bei TEXT: Anzahl der Bytes.
};

/** @brief Liefert Speicher für entstehende Texte. */
struct Speichergeber {
    char* (*hole)(void* kontext, std::size_t bytes);   ///< Liefert mindestens die verlangten Bytes, nie nullptr.
    void* kontext;                                     ///< Wird unverändert an hole übergeben.
};

/** @brief Was bei der Umwandlung eines Texts in eine Zahl geschah (bestimmt die Warnung aus REQ-SYN-02). */
enum class Textumwandlung {
    KEINE,        ///< Es wurde kein Text in eine Zahl umgewandelt.
    ALS_ZAHL,     ///< Zahl-String oder Text nur aus Leerraum: "String wird implizit in eine Zahl konvertiert."
    BYTE_SUMME    ///< "String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe)."
};

/** @brief Ausgang einer Rechnung oder Umwandlung. */
enum class Rechenfehler {
    KEINER,                  ///< Ergebnis gültig.
    GANZZAHL_AUSSERHALB,     ///< Ergebnis der Ganzzahlrechnung außerhalb des Wertebereichs.
    KOMMAZAHL_AUSSERHALB,    ///< Ergebnis der Kommazahlrechnung außerhalb des Wertebereichs.
    DIVISION_DURCH_NULL,     ///< Divisor ist 0.
    NEGATIVE_WIEDERHOLUNG    ///< Text sollte weniger als null mal wiederholt werden.
};

/** @brief Ergebnis und Begleitumstände einer Rechnung. */
struct Rechenergebnis {
    Rechenfehler fehler = Rechenfehler::KEINER;      ///< Bei einem Fehler ist wert ungültig.
    Wert wert;                                       ///< Ergebnis in seiner natürlichen Art bzw. in der Zielart.
    Textumwandlung links = Textumwandlung::KEINE;    ///< Umwandlung des linken Operanden.
    Textumwandlung rechts = Textumwandlung::KEINE;   ///< Umwandlung des rechten Operanden.
    bool textWiederholt = false;                     ///< "Es wird mit Texten multipliziert."
    bool wiederholungGerundet = false;               ///< Eine Kommazahl wurde als Anzahl gerundet.
    Kommazahl anzahlVorher{};                        ///< Bei wiederholungGerundet: geschriebene Anzahl.
    Ganzzahl anzahlNachher{};                        ///< Bei wiederholungGerundet: gerundete Anzahl.
    bool textIstRechts = false;                      ///< Bei textWiederholt: der wiederholte Text war der rechte Operand.
};

/** @brief Gewünschte Art des Ergebnisses. */
enum class Zielart : std::int64_t {
    GANZZAHL = 0,     ///< Ergebnis wird in einer Ganzzahl gespeichert.
    KOMMAZAHL = 1,    ///< Ergebnis wird in einer Kommazahl gespeichert.
    TEXT = 2,         ///< Ergebnis wird in einem Text gespeichert.
    NATUERLICH = 3    ///< Das Ziel hat noch keinen Typ; das Ergebnis behält seine natürliche Art.
};

/**
 * @brief Rechnet zwei Werte nach allen Regeln von REQ-SYN-14.
 *
 * Umgesetzt sind: Zahl mit Zahl (Quotient immer KOMMAZAHL), Aneinanderhängen
 * bei lauter Texten samt Ausnahme für Zahl-Strings mit Leerraum, Umwandeln von
 * Texten bei Subtraktion und Division, Wiederholen von Texten beim
 * Multiplizieren und das Mitrechnen von Leerraum, wenn das Ziel TEXT ist.
 * Das Ergebnis wird NICHT in die Zielart umgewandelt, wenn es eine Zahl ist;
 * die Zielart steuert nur, ob Leerraum mitgerechnet wird (bei TEXT ist das
 * Ergebnis dann ein Text mit Leerraum). Ohne Leerraum bleibt eine Zahl eine Zahl.
 * @param art Operation. @param links Linker Operand. @param rechts Rechter Operand.
 * @param ziel Art des Speicherziels. @param speicher Speicher für Textergebnisse.
 * @return Ergebnis, Warnungsanlässe und Fehler.
 */
Rechenergebnis rechne(Rechenart art, const Wert& links, const Wert& rechts, Zielart ziel, Speichergeber speicher);

/** @brief Ergebnis einer Umwandlung. */
struct Umwandlungsergebnis {
    Rechenfehler fehler = Rechenfehler::KEINER;     ///< GANZZAHL_AUSSERHALB oder KOMMAZAHL_AUSSERHALB oder KEINER.
    Wert wert;                                      ///< Wert in der Zielart.
    Textumwandlung text = Textumwandlung::KEINE;    ///< Anlass der Warnung String → Zahl.
    bool gerundet = false;                          ///< Kommazahl → Ganzzahl; Warnung auch bei glatten Werten.
    Kommazahl vorher{};                             ///< Bei gerundet: Wert vor der Rundung.
};

/**
 * @brief Wandelt einen Wert nach REQ-SYN-02 in eine andere Art um.
 * @param wert Ausgangswert. @param ziel Gewünschte Art. @param speicher Speicher für Textergebnisse.
 * @return Umgewandelter Wert und Warnungsanlässe; bei gleicher Art unverändert und ohne Anlass.
 */
Umwandlungsergebnis wandleUm(const Wert& wert, Wertart ziel, Speichergeber speicher);

/**
 * @brief Liefert die natürliche Zahl eines Texts: GANZZAHL oder KOMMAZAHL (REQ-SYN-02).
 * @param text Wert der Art TEXT. @param speicher Wird nur durchgereicht.
 * @return Zahl-Strings in ihrem Typ, Leerraum als 0, sonst die Byte-Summe als GANZZAHL.
 */
Umwandlungsergebnis alsZahl(const Wert& text, Speichergeber speicher);

} // namespace deu
#endif // RECHNUNG_HPP
