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
    bool wiederholungGerundet = false;               ///< Die Anzahl war eine KOMMAZAHL (auch aus einem Zahl-String), auch eine glatte wie 3,0. Auch bei NEGATIVE_WIEDERHOLUNG gesetzt, wenn die Anzahl gerundet in den Wertebereich der Ganzzahlen passt; nie beim Wiederholen von Leerraum.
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
 *
 * Zahl mit Zahl: Sobald ein Operand KOMMAZAHL ist, ist es auch das Ergebnis, auch ein glattes (2 + 3,0 = 5,0).
 *
 * SUMME: Zwei Texte werden aneinandergehängt, auch zwei Zahl-Strings ("22" und "3" ergeben "223"). Nur wenn
 * beide Zahl-Strings sind und mindestens einer Leerraum am Rand hat, wird gerechnet (" 5 " und "3" ergeben 8).
 * Ist ein Operand eine Zahl, wird der Text umgewandelt ("Anna" und 2 ergeben 384).
 *
 * PRODUKT: Ein Zahl-String zählt als Zahl ("22" mal 3 ergibt 66). Jeder andere Text, auch "" und reiner
 * Leerraum, wird so oft wiederholt, wie der andere Operand angibt. Sind beide solche Texte, gibt die Zahl des
 * linken die Anzahl an, und der rechte wird wiederholt ("Anna" mal "Paul": 382-mal "Paul"). Eine KOMMAZAHL
 * wird als Anzahl zur geraden Zahl gerundet; ob sie negativ ist, entscheidet der Wert vor dem Runden (-0,3 mal ist
 * NEGATIVE_WIEDERHOLUNG, -0,0 mal ergibt "").
 *
 * Leerraum beim Ziel TEXT (v und h: Zeichen vor und hinter der Zahl, je Seite für sich; die Zeichen selbst bleiben):
 * - ein Zahl-String und eine Zahl: v und h des Zahl-Strings bleiben, auch wenn die Zahl links steht; beim PRODUKT
 *   werden sie so oft wiederholt, wie die Zahl angibt (gerundet; bei einer negativen entfallen sie ohne Fehler).
 *   Ein Text, der kein Zahl-String ist, zählt bei DIFFERENZ und QUOTIENT hier wie eine Zahl.
 * - zwei Zahl-Strings, SUMME: v und h beider, auf jeder Seite zuerst der Leerraum des linken.
 * - zwei Zahl-Strings, DIFFERENZ: links minus rechts, mindestens 0; es entfallen die Zeichen direkt an der Zahl.
 * - zwei Zahl-Strings, PRODUKT: Zur rechten Zahl kommt zuerst die Byte-Summe ihres Leerraums ("5" mal " 3 " = 5 * 67);
 *   so oft wird der Leerraum des linken wiederholt.
 * - zwei Zahl-Strings, QUOTIENT: v und h des linken.
 * Bleibt auf beiden Seiten kein Leerraum, ist das Ergebnis eine Zahl.
 *
 * Große Wiederholungen: Die verlangte Textlänge wird auf SIZE_MAX / 2 begrenzt und so an den Speichergeber
 * gegeben; er darf dann nicht zurückkehren. Eine KOMMAZAHL als Anzahl außerhalb des Wertebereichs der Ganzzahlen
 * ergibt GANZZAHL_AUSSERHALB, auch beim Wiederholen von Leerraum. "" ergibt bei jeder gültigen Anzahl "".
 *
 * Umwandlung der Operanden: Jeder Zahl-String wird unabhängig vom anderen Operanden und vom Ziel in seinen eigenen
 * Typ umgewandelt. Liegt er schon dabei außerhalb, ist das der Fehler dieses Typs ("1e99" plus 0,5 ergibt
 * GANZZAHL_AUSSERHALB). links bzw. rechts ist dann für diesen Operanden schon gesetzt; scheitert der linke, wird
 * der rechte nicht mehr umgewandelt.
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
 *
 * Bei Zahl-Strings richtet sich der Wertebereich nach dem Ziel: "1e99" ergibt als KOMMAZAHL 1e99 (text ALS_ZAHL,
 * nicht gerundet), als GANZZAHL den Fehler GANZZAHL_AUSSERHALB. "2,5" ergibt als GANZZAHL 2 mit text ALS_ZAHL und
 * gerundet, also zwei Warnungsanlässen. text und gerundet sind auch bei einem Fehler gesetzt.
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
