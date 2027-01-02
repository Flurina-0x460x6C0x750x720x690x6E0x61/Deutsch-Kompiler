#ifndef GETEILTE_KARTE_HPP
#define GETEILTE_KARTE_HPP
/**
 * @file GeteilteKarte.hpp
 * @brief Abbildung von Nummern auf Werte, deren Kopien sich unveränderte Teile teilen.
 */
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

namespace deutsch::semantik {

/**
 * @brief Baum mit je 16 Zweigen über die Hexadezimalziffern der Nummer.
 *
 * Die Analyse kopiert ihren Zustand an jeder Verzweigung und Schleife. Eine
 * Kopie kostet hier konstant viel; erst beim Ändern wird der Weg zum Eintrag
 * kopiert, wenn ihn noch jemand teilt. Gleiche Zeiger bedeuten gleichen Inhalt,
 * deshalb überspringt der Vergleich zweier Karten alles Gemeinsame.
 *
 * Eine Referenz auf einen Eintrag darf zum Ändern nur benutzt werden, solange die Karte
 * seitdem nicht kopiert wurde. Nicht für mehrere Threads gedacht.
 */
template <typename T>
class GeteilteKarte {
public:
    /** @brief Sucht einen Eintrag. @param nummer Nummer. @return Eintrag oder nullptr. */
    const T* finde(std::uint32_t nummer) const {
        if (!passt(nummer)) {
            return nullptr;
        }
        const void* k = wurzel_.get();
        for (unsigned ebene = ebenen_; ebene > 0 && k != nullptr; --ebene) {
            k = static_cast<const Knoten*>(k)->kinder[ziffer(nummer, ebene)].get();
        }
        return static_cast<const T*>(k);
    }

    /** @brief Liefert einen vorhandenen Eintrag zum Ändern. @param nummer Nummer. @return Eintrag oder nullptr. */
    T* findeAenderbar(std::uint32_t nummer) {
        if (finde(nummer) == nullptr) {
            return nullptr;
        }
        std::shared_ptr<void>& platz = eigenerPlatz(nummer);
        if (platz.use_count() > 1) {
            platz = std::make_shared<T>(*static_cast<const T*>(platz.get()));
        }
        return static_cast<T*>(platz.get());
    }

    /** @brief Setzt einen Eintrag. @param nummer Nummer. @param wert Wert. @return Eintrag zum Ändern. */
    T& setze(std::uint32_t nummer, T wert) {
        while (!passt(nummer)) {
            hebeAn();
        }
        std::shared_ptr<void>& platz = eigenerPlatz(nummer);
        platz = std::make_shared<T>(std::move(wert));
        return *static_cast<T*>(platz.get());
    }

    /** @brief Entfernt einen Eintrag, falls vorhanden. @param nummer Nummer. */
    void loesche(std::uint32_t nummer) {
        if (finde(nummer) != nullptr) {
            eigenerPlatz(nummer).reset();
        }
    }

    /** @brief Besucht alle Einträge aufsteigend. @param f Erhält Nummer und Eintrag; darf diese Karte nicht ändern. */
    template <typename F>
    void besuche(F f) const {
        besuche(wurzel_.get(), ebenen_, 0, f);
    }

    /**
     * @brief Besucht aufsteigend alle Nummern, deren Einträge zwei Karten nicht miteinander teilen.
     * @param a Karte. @param b Karte.
     * @param f Erhält Nummer und beide Einträge (nullptr, wo einer fehlt); darf die Karten nicht ändern.
     */
    template <typename F>
    static void besucheUnterschiede(GeteilteKarte a, GeteilteKarte b, F f) {
        while (a.ebenen_ < b.ebenen_) {
            a.hebeAn();
        }
        while (b.ebenen_ < a.ebenen_) {
            b.hebeAn();
        }
        unterschiede(a.wurzel_.get(), b.wurzel_.get(), a.ebenen_, 0, f);
    }

    /**
     * @brief Ersetzt jeden Eintrag durch sein Bild und merkt sich das Ergebnis an den geteilten Teilen.
     *
     * So kostet dieselbe Umwandlung einer wenig veränderten Karte nur die veränderten Teile.
     * @param f Liefert zu einem Eintrag den neuen oder nullopt, wenn er schon passt. Für alle Karten
     *          eines Typs T muss es immer dieselbe Umwandlung sein; zweimal angewendet ändert sie nichts mehr.
     */
    template <typename F>
    void wandleAlle(F f) {
        wurzel_ = gewandelt(wurzel_, ebenen_, f);
    }

private:
    static constexpr unsigned BITS = 4;
    static constexpr unsigned MAX_EBENEN = 8;

    /** @brief Innerer Knoten; auf der untersten Ebene zeigen die Kinder auf Einträge, sonst auf Knoten. */
    struct Knoten {
        std::array<std::shared_ptr<void>, 1U << BITS> kinder;   ///< Zweige.
        std::shared_ptr<void> bild;                            ///< Gemerktes Ergebnis von wandleAlle.
        bool istBild = false;                                  ///< wandleAlle ändert hier nichts mehr.
    };

    /** @brief Liefert die Ziffer einer Nummer auf einer Ebene. @param nummer Nummer. @param ebene Ebene ab 1 (unten). @return 0 bis 15. */
    static std::size_t ziffer(std::uint32_t nummer, unsigned ebene) {
        return (nummer >> ((ebene - 1) * BITS)) & ((1U << BITS) - 1U);
    }

    /** @brief Prüft, ob der Baum hoch genug ist. @param nummer Nummer. @return true, wenn sie Platz hat. */
    bool passt(std::uint32_t nummer) const {
        return ebenen_ == MAX_EBENEN || (ebenen_ > 0 && (nummer >> (ebenen_ * BITS)) == 0);
    }

    /** @brief Setzt eine weitere Ebene auf den Baum. */
    void hebeAn() {
        if (wurzel_ && ebenen_ > 0) {
            auto neu = std::make_shared<Knoten>();
            neu->kinder[0] = std::move(wurzel_);
            wurzel_ = std::move(neu);
        }
        ++ebenen_;
    }

    /** @brief Macht den Weg zu einer Nummer zum alleinigen Besitz dieser Karte. @param nummer Nummer, die Platz hat. @return Platz des Eintrags. */
    std::shared_ptr<void>& eigenerPlatz(std::uint32_t nummer) {
        std::shared_ptr<void>* platz = &wurzel_;
        for (unsigned ebene = ebenen_; ebene > 0; --ebene) {
            if (!*platz) {
                *platz = std::make_shared<Knoten>();
            } else if (platz->use_count() > 1) {
                *platz = std::make_shared<Knoten>(*static_cast<const Knoten*>(platz->get()));
            }
            auto& k = *static_cast<Knoten*>(platz->get());
            k.bild.reset();   // Gilt nach der Änderung nicht mehr.
            k.istBild = false;
            platz = &k.kinder[ziffer(nummer, ebene)];
        }
        return *platz;
    }

    /** @brief Besucht einen Teilbaum. @param k Knoten, Eintrag oder nullptr. @param ebene Ebene; 0 bei einem Eintrag. @param nummer Bisherige Ziffern. @param f Aufruf je Eintrag. */
    template <typename F>
    static void besuche(const void* k, unsigned ebene, std::uint32_t nummer, F& f) {
        if (k == nullptr) {
            return;
        }
        if (ebene == 0) {
            f(nummer, *static_cast<const T*>(k));
            return;
        }
        std::uint32_t i = 0;
        for (const std::shared_ptr<void>& kind : static_cast<const Knoten*>(k)->kinder) {
            besuche(kind.get(), ebene - 1, (nummer << BITS) | i++, f);
        }
    }

    /** @brief Besucht die Unterschiede zweier Teilbäume gleicher Höhe. @param a Teilbaum. @param b Teilbaum. @param ebene Ebene. @param nummer Bisherige Ziffern. @param f Aufruf je Unterschied. */
    template <typename F>
    static void unterschiede(const void* a, const void* b, unsigned ebene, std::uint32_t nummer, F& f) {
        if (a == b) {
            return;
        }
        if (ebene == 0) {
            f(nummer, static_cast<const T*>(a), static_cast<const T*>(b));
            return;
        }
        for (std::uint32_t i = 0; i < (1U << BITS); ++i) {
            const void* x = a != nullptr ? static_cast<const Knoten*>(a)->kinder[i].get() : nullptr;
            const void* y = b != nullptr ? static_cast<const Knoten*>(b)->kinder[i].get() : nullptr;
            unterschiede(x, y, ebene - 1, (nummer << BITS) | i, f);
        }
    }

    /** @brief Wandelt einen Teilbaum um. @param k Teilbaum. @param ebene Ebene. @param f Umwandlung. @return Umgewandelter Teilbaum; derselbe, wenn sich nichts ändert. */
    template <typename F>
    static std::shared_ptr<void> gewandelt(const std::shared_ptr<void>& k, unsigned ebene, F& f) {
        if (!k) {
            return k;
        }
        if (ebene == 0) {
            std::optional<T> neu = f(*static_cast<const T*>(k.get()));
            return neu ? std::make_shared<T>(std::move(*neu)) : k;
        }
        auto& alt = *static_cast<Knoten*>(k.get());
        if (alt.istBild || alt.bild) {
            return alt.istBild ? k : alt.bild;
        }
        auto neu = std::make_shared<Knoten>();
        std::transform(alt.kinder.begin(), alt.kinder.end(), neu->kinder.begin(),
                       [ebene, &f](const std::shared_ptr<void>& kind) { return gewandelt(kind, ebene - 1, f); });
        if (neu->kinder == alt.kinder) {
            alt.istBild = true;
            return k;
        }
        neu->istBild = true;
        alt.bild = neu;
        return neu;
    }

    std::shared_ptr<void> wurzel_;   ///< Oberster Knoten oder nullptr.
    unsigned ebenen_ = 0;            ///< Anzahl der Ebenen innerer Knoten.
};

} // namespace deutsch::semantik
#endif // GETEILTE_KARTE_HPP
