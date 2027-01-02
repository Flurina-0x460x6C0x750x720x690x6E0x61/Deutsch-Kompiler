#ifndef WORTSCHATZ_HPP
#define WORTSCHATZ_HPP
/**
 * @file Wortschatz.hpp
 * @brief Wortklassen und reservierte Wörter aus Synonyme.md (REQ-LEX-01, REQ-LEX-08, REQ-LEX-09).
 */
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace deutsch::lexer {

/** @brief Kategorie eines Wertnomens (Synonyme.md, Abschnitt 8). */
enum class WertnomenKategorie { NUR_ZAHLEN, NUR_TEXT, JEDER_TYP };
/** @brief Wortart eines reservierten Worts (REQ-LEX-01). */
enum class Wortart { SCHLUESSELNOMEN, WERTNOMEN, PRONOMEN, ARTIKEL, SCHLUESSELWORT };
/** @brief Rechenoperation eines Frageworts (Synonyme.md, Abschnitt 9). */
enum class Frageoperation { SUMME, DIFFERENZ, PRODUKT, QUOTIENT };

/** @brief Prüft auf einen Artikel der EBNF, auch mit großem Anfang. @param wort Wort. @return true bei einem Artikel. */
bool istArtikel(std::string_view wort);
/** @brief Prüft auf ein Pronomen der EBNF, auch mit großem Anfang. @param wort Wort. @return true bei einem Pronomen. */
bool istPronomen(std::string_view wort);
/**
 * @brief Liefert die Wortart eines reservierten Worts.
 * @param wort Wort wie im Quelltext (mit großem Anfangsbuchstaben).
 * @return Wortart oder nullopt, wenn das Wort als Name erlaubt ist. Ein Wertnomen
 *         zählt immer als WERTNOMEN, auch wenn es zusätzlich in einer Phrase steht.
 */
std::optional<Wortart> reservierteWortart(std::string_view wort);
/** @brief Liefert die Kategorie eines Wertnomens. @param wort Wort. @return Kategorie oder nullopt. */
std::optional<WertnomenKategorie> wertnomenKategorie(std::string_view wort);
/** @brief Liefert die Grundform eines Wertnomens (REQ-SYN-10). @param wort Wertnomen. @return Nominativ Singular ("Namen" → "Name"), sonst das Wort selbst. */
std::string grundform(std::string_view wort);
/** @brief Liefert den Wert eines Zahlworts. @param wort "eins" bis "zwölf". @return 1 bis 12 oder nullopt. */
std::optional<int> zahlwortwert(std::string_view wort);
/**
 * @brief Liefert den Wert einer Ordinalzahl in jeder Flexionsform (REQ-LEX-09).
 * @param wort "erste" bis "zwölften" oder ab 13 Ziffern mit "te", "ten", "ter", "tes".
 * @return Ziffernfolge ("3", "13") oder nullopt.
 */
std::optional<std::string> ordinalwert(std::string_view wort);
/** @brief Prüft auf eine Währungsangabe (Synonyme.md, Abschnitt 10). @param text Symbol der Kategorie Sc oder ISO-4217-Kürzel. @return true bei einer Währung. */
bool istWaehrung(std::string_view text);
/** @brief Prüft auf ein Währungssymbol. @param zeichen Codepoint. @return true bei Unicode-Kategorie Sc (Unicode 15.0). */
bool istWaehrungssymbol(char32_t zeichen);
/** @brief Prüft auf eine Einheit (REQ-SYN-17). @param text Text. @return true bei km, m, g, kilo, Kilo, Jahr, Jahre oder einer Währung. */
bool istEinheit(std::string_view text);
/** @brief Gibt an, ob eine Einheit den Typ double festlegt (REQ-SYN-02). @param einheit Einheit. @return true außer bei Jahr und Jahre. */
bool einheitErgibtKommazahl(std::string_view einheit);
/** @brief Liefert die Operation eines Frageworts (Synonyme.md, Abschnitt 9). @param wort Wort der Frage, Groß- und Kleinschreibung des Anfangs egal. @return Operation oder nullopt. */
std::optional<Frageoperation> fragewortOperation(std::string_view wort);
/** @brief Schreibt eine Anzahl als Zahlwort. @param anzahl Anzahl ab 0. @return "zwei" bis "zwölf", sonst (auch 0 und 1) Ziffern bzw. "eins" bei 1. */
std::string anzahlAlsWort(std::size_t anzahl);

} // namespace deutsch::lexer
#endif // WORTSCHATZ_HPP
