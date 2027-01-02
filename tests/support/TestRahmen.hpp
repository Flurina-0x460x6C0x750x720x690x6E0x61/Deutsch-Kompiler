#ifndef TESTRAHMEN_HPP
#define TESTRAHMEN_HPP
/**
 * @file TestRahmen.hpp
 * @brief Kleines, abhängigkeitsfreies Testframework.
 *
 * Aufbau eines Tests:
 * @code
 * #include "TestRahmen.hpp"
 * TEST(Gruppe, Fall) {
 *     PRUEFE(x > 0);
 *     PRUEFE_GLEICH(erwartet, ist);
 * }
 * @endcode
 * Jede Testdatei unter tests/unit/ wird ein eigenes Programm. Es führt alle
 * Fälle aus oder nur die, deren Name mit dem ersten Argument beginnt.
 */
#include <functional>
#include <sstream>
#include <string>
#include <type_traits>

namespace deutsch::test {

/** @brief Beendet einen Testfall vorzeitig. */
struct Abbruch {};

/** @brief Nimmt einen Testfall auf. @param name Name. @param funktion Testfunktion. @return true. */
bool registriere(std::string name, std::function<void()> funktion);

/** @brief Vermerkt einen Fehlschlag im laufenden Testfall und gibt ihn aus. @param datei Quelldatei. @param zeile Zeile. @param text Beschreibung. */
void fehlschlag(const char* datei, int zeile, const std::string& text);

/** @brief Stellt einen Wert für Fehlschläge dar. @param wert Wert. @return Text; Aufzählungen als Zahl, nicht darstellbare Typen als "<?>". */
template <class T> std::string zeige(const T& wert) {
    std::ostringstream aus;
    if constexpr (std::is_enum_v<T>) {
        aus << static_cast<long long>(wert);
    } else if constexpr (requires { aus << wert; }) {
        aus << std::boolalpha << wert;
    } else {
        aus << "<?>";
    }
    return aus.str();
}

/** @brief Vergleicht zwei Werte und meldet Unterschiede. @param erwartet Erwarteter Wert. @param ist Tatsächlicher Wert. @param datei Quelldatei. @param zeile Zeile. */
template <class A, class B> void pruefeGleich(const A& erwartet, const B& ist, const char* datei, int zeile) {
    bool gleich = false;
    if constexpr (std::is_integral_v<A> && std::is_integral_v<B> && !std::is_same_v<A, bool> && !std::is_same_v<B, bool>) {
        gleich = static_cast<long long>(erwartet) == static_cast<long long>(ist);
    } else {
        gleich = erwartet == ist;
    }
    if (!gleich) {
        fehlschlag(datei, zeile, "erwartet: " + zeige(erwartet) + "\n      ist:      " + zeige(ist));
    }
}

} // namespace deutsch::test

/** @brief Definiert einen Testfall. */
#define TEST(gruppe, fall)                                                                                             \
    static void test_##gruppe##_##fall();                                                                              \
    [[maybe_unused]] static const bool registriert_##gruppe##_##fall =                                                 \
        deutsch::test::registriere(#gruppe "." #fall, test_##gruppe##_##fall);                                         \
    static void test_##gruppe##_##fall()
/** @brief Prüft eine Bedingung, ohne den Testfall abzubrechen. */
#define PRUEFE(...)                                                                                                    \
    do {                                                                                                               \
        if (!(__VA_ARGS__)) deutsch::test::fehlschlag(__FILE__, __LINE__, #__VA_ARGS__);                                \
    } while (false)
/** @brief Prüft auf Gleichheit und gibt beide Werte aus. */
#define PRUEFE_GLEICH(erwartet, ...) deutsch::test::pruefeGleich((erwartet), (__VA_ARGS__), __FILE__, __LINE__)
/** @brief Prüft eine Bedingung und bricht den Testfall bei einem Fehlschlag ab. */
#define VERLANGE(...)                                                                                                  \
    do {                                                                                                               \
        if (!(__VA_ARGS__)) {                                                                                          \
            deutsch::test::fehlschlag(__FILE__, __LINE__, #__VA_ARGS__);                                                \
            throw deutsch::test::Abbruch{};                                                                            \
        }                                                                                                              \
    } while (false)
/** @brief Prüft, ob ein Text einen Teiltext enthält. */
#define PRUEFE_ENTHAELT(text, teil)                                                                                    \
    do {                                                                                                               \
        if (std::string(text).find(teil) == std::string::npos)                                                         \
            deutsch::test::fehlschlag(__FILE__, __LINE__, "\"" + std::string(text) + "\" enthält nicht \"" + (teil) + "\""); \
    } while (false)

#endif // TESTRAHMEN_HPP
