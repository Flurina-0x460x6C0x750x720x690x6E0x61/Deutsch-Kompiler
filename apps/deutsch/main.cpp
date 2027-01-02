/**
 * @file main.cpp
 * @brief Einstiegspunkt des Kommandozeilenprogramms `deutsch`.
 */
#include <csignal>
#include <cstddef>
#include <iostream>
#include <pthread.h>
#include <string>
#include <vector>

#include "deutsch/treiber/Treiber.hpp"

namespace {

/** @brief Auftrag für den Kompiler-Thread. */
struct Auftrag {
    std::vector<std::string> argumente;  ///< Argumente ohne den Programmnamen.
    sigset_t signale{};                  ///< Signalmaske, mit der das Programm gestartet wurde.
    int exitcode = 1;                    ///< Ergebnis.
};

/**
 * @brief Führt den Kompiler in einem eigenen Thread aus.
 * @param zeiger Auftrag; nimmt den Exit-Code auf.
 * @return Immer nullptr.
 */
void* arbeite(void* zeiger) {
    Auftrag& auftrag = *static_cast<Auftrag*>(zeiger);
    ::pthread_sigmask(SIG_SETMASK, &auftrag.signale, nullptr);
    auftrag.exitcode = deutsch::treiber::fuehreAus(auftrag.argumente, std::cout, std::cerr,
                                                   deutsch::treiber::findeTabellenordner());
    return nullptr;
}

/**
 * @brief Startet den Kompiler mit einem großen Stapel.
 *
 * Lange Rechnungen und Ketten (`… oder … oder …`) werden rekursiv
 * verarbeitet und brauchen mehr als die üblichen 8 MB. Belegt wird der
 * Speicher erst, wenn er benutzt wird.
 * @param auftrag Auftrag; nimmt den Exit-Code auf.
 * @return false, wenn kein Thread angelegt werden konnte; dann wurde nichts ausgeführt.
 */
bool arbeiteMitGrossemStapel(Auftrag& auftrag) {
    pthread_attr_t eigenschaften;
    if (::pthread_attr_init(&eigenschaften) != 0) {
        return false;
    }
    bool gestartet = false;
    pthread_t thread{};
    for (std::size_t megabyte = 1024; megabyte >= 64 && !gestartet; megabyte /= 2) {
        gestartet = ::pthread_attr_setstacksize(&eigenschaften, megabyte * 1024 * 1024) == 0 &&
                    ::pthread_create(&thread, &eigenschaften, arbeite, &auftrag) == 0;
    }
    ::pthread_attr_destroy(&eigenschaften);
    return gestartet && ::pthread_join(thread, nullptr) == 0;
}

} // namespace

/**
 * @brief Startet den Kompiler.
 * @param argc Anzahl der Argumente einschließlich des Programmnamens.
 * @param argv Argumente.
 * @return Exit-Code nach NFR-04.
 */
int main(int argc, char** argv) {
    // Ist die erlaubte Dateigröße erreicht, soll das Schreiben scheitern statt das Programm abzubrechen.
    ::signal(SIGXFSZ, SIG_IGN);
    Auftrag auftrag;
    for (int i = 1; i < argc; ++i) {
        auftrag.argumente.emplace_back(argv[i]);
    }
    // Signale bearbeitet nur der Kompiler-Thread, damit er sie beim Schreiben aufhalten kann.
    sigset_t alle;
    sigfillset(&alle);
    ::pthread_sigmask(SIG_SETMASK, &alle, &auftrag.signale);
    if (!arbeiteMitGrossemStapel(auftrag)) {
        arbeite(&auftrag);
    }
    return auftrag.exitcode;
}
