#ifndef SYSTEMAUFRUFE_HPP
#define SYSTEMAUFRUFE_HPP
/**
 * @file Systemaufrufe.hpp
 * @brief Direkte Systemaufrufe unter Linux x86-64, ohne libc (NFR-01).
 */
#include <cstdint>

namespace deu::laufzeit {

/** @brief Nummern der verwendeten Systemaufrufe (Linux x86-64). */
enum class Aufruf : long {
    READ = 0, WRITE = 1, OPEN = 2, CLOSE = 3, FSTAT = 5, POLL = 7, LSEEK = 8, MMAP = 9, MUNMAP = 11,
    SIGACTION = 13, IOCTL = 16, ACCESS = 21, MREMAP = 25, GETPID = 39, KILL = 62, MKDIR = 83, READLINK = 89,
    SIGALTSTACK = 131, CLOCK_GETTIME = 228, EXIT_GROUP = 231
};

// Fehlernummern des Kernels (negativ zurückgegeben).
inline constexpr long FEHLT = -2;              // ENOENT
inline constexpr long UNTERBROCHEN = -4;       // EINTR
inline constexpr long SPAETER = -11;           // EAGAIN
inline constexpr long EXISTIERT = -17;         // EEXIST
inline constexpr long KEIN_VERZEICHNIS = -20;  // ENOTDIR

/**
 * @brief Führt einen Systemaufruf aus.
 * @param nummer Aufruf. @param a Argument 1. @param b Argument 2. @param c Argument 3.
 * @param d Argument 4. @param e Argument 5. @param f Argument 6.
 * @return Ergebnis des Kernels; negative Werte sind Fehlernummern.
 */
inline long rufeSystem(Aufruf nummer, long a = 0, long b = 0, long c = 0, long d = 0, long e = 0, long f = 0) {
    long ergebnis = static_cast<long>(nummer);
    register long r10 __asm__("r10") = d;
    register long r8 __asm__("r8") = e;
    register long r9 __asm__("r9") = f;
    __asm__ volatile("syscall"
                     : "+a"(ergebnis)
                     : "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9)
                     : "rcx", "r11", "memory");
    return ergebnis;
}

/** @brief Wandelt einen Zeiger in ein Argument eines Systemaufrufs um. @param zeiger Zeiger. @return Adresse als Zahl. */
inline long alsArgument(const void* zeiger) { return static_cast<long>(reinterpret_cast<std::uintptr_t>(zeiger)); }

} // namespace deu::laufzeit
#endif // SYSTEMAUFRUFE_HPP
