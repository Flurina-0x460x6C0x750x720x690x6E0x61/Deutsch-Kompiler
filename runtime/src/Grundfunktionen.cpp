/**
 * @file Grundfunktionen.cpp
 * @brief Speicherfunktionen, die der C++-Compiler auch ohne libc voraussetzt.
 *
 * Nur für erzeugte Programme; die Testfassung verwendet die der libc. Die
 * Umsetzung mit Zeichenkettenbefehlen verhindert, dass der Compiler die
 * Schleifen wieder durch Aufrufe derselben Funktionen ersetzt.
 */
#include <cstddef>

extern "C" {

// Ohne diese Vorausdeklarationen fehlten bei -Wmissing-declarations die Prototypen.
void* memcpy(void* ziel, const void* quelle, std::size_t anzahl);
void* memmove(void* ziel, const void* quelle, std::size_t anzahl);
void* memset(void* ziel, int wert, std::size_t anzahl);
int memcmp(const void* a, const void* b, std::size_t anzahl);

/** @brief Kopiert Bytes. @param ziel Ziel. @param quelle Quelle, darf nicht überlappen. @param anzahl Anzahl. @return ziel. */
void* memcpy(void* ziel, const void* quelle, std::size_t anzahl) {
    void* d = ziel;
    __asm__ volatile("rep movsb" : "+D"(d), "+S"(quelle), "+c"(anzahl) : : "memory");
    return ziel;
}

/** @brief Kopiert Bytes, auch bei Überlappung. @param ziel Ziel. @param quelle Quelle. @param anzahl Anzahl. @return ziel. */
void* memmove(void* ziel, const void* quelle, std::size_t anzahl) {
    auto* d = static_cast<char*>(ziel);
    const auto* q = static_cast<const char*>(quelle);
    if (d <= q || d >= q + anzahl) {
        return memcpy(ziel, quelle, anzahl);
    }
    d += anzahl - 1;
    q += anzahl - 1;
    __asm__ volatile("std\n\trep movsb\n\tcld" : "+D"(d), "+S"(q), "+c"(anzahl) : : "memory", "cc");
    return ziel;
}

/** @brief Füllt Speicher. @param ziel Ziel. @param wert Byte. @param anzahl Anzahl. @return ziel. */
void* memset(void* ziel, int wert, std::size_t anzahl) {
    void* d = ziel;
    __asm__ volatile("rep stosb" : "+D"(d), "+c"(anzahl) : "a"(wert) : "memory");
    return ziel;
}

/** @brief Vergleicht Bytes vorzeichenlos. @param a Erster Bereich. @param b Zweiter Bereich. @param anzahl Anzahl. @return Negativ, 0 oder positiv. */
int memcmp(const void* a, const void* b, std::size_t anzahl) {
    const auto* x = static_cast<const unsigned char*>(a);
    const auto* y = static_cast<const unsigned char*>(b);
    for (std::size_t i = 0; i < anzahl; ++i) {
        if (x[i] != y[i]) {
            return x[i] < y[i] ? -1 : 1;
        }
    }
    return 0;
}

} // extern "C"
