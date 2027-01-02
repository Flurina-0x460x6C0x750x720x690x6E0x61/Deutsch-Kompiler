/**
 * @file Zahl.cpp
 * @brief Umsetzung der 256-Bit-Ganzzahlen und der binary256-Arithmetik (REQ-SYN-01).
 *
 * Freistehend: keine libc, keine Standardbibliothek, kein dynamischer
 * Speicher und keine 128-Bit-Division (sie würde __udivti3 benötigen).
 */
#include "deutsch_laufzeit/Zahl.hpp"

namespace deu {
namespace {

using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i64 = std::int64_t;
__extension__ typedef unsigned __int128 u128;

// --- binary256 ---------------------------------------------------------------
constexpr int MANTISSENBITS = 237;              // einschließlich der führenden 1
constexpr i64 EXPONENT_NULLPUNKT = 262143;      // Bias des gespeicherten Exponenten
constexpr i64 EXPONENT_MAX = 262143;            // größter Exponent einer endlichen Zahl
constexpr i64 EXPONENT_MIN = -262142;           // kleinster Exponent einer normalisierten Zahl
constexpr u64 VORZEICHENBIT = u64{1} << 63;
constexpr u64 OBERE_MANTISSE = (u64{1} << 44) - 1;
constexpr u64 FUEHRENDE_EINS = u64{1} << 44;    // Bit 236 im obersten Wort

// Höchstens so viele gültige Ziffern werden ausgegeben (REQ-SYN-01: eine Stelle
// vor und 70 Stellen nach dem Komma).
constexpr int AUSGABEZIFFERN = 71;

// Die Mitte zwischen zwei benachbarten binary256-Zahlen hat höchstens rund
// 183500 gültige Dezimalziffern. Was dahinter steht, entscheidet nur noch, ob
// die Zahl genau auf der Mitte liegt.
constexpr i64 LESEZIFFERN = 183600;

// Exponenten werden beim Einlesen auf diesen Betrag begrenzt; weit darunter
// liegen schon Überlauf und Unterlauf, und Additionen laufen nicht über.
constexpr i64 EXPONENT_GRENZE = i64{1} << 58;

/** @brief Zahl der Form (-1)^negativ * m * 2^exponent; m hat genau 237 Bits oder ist 0. */
struct Zerlegt {
    bool negativ;
    i64 exponent;
    u64 m[4];
};

/**
 * @brief Liefert die Anzahl der Bits ohne führende Nullen.
 * @param w Wörter, niederwertiges zuerst.
 * @param n Anzahl der Wörter.
 * @return Bitlänge; 0 bei der Zahl 0.
 */
i64 bitlaenge(const u64* w, int n) {
    for (int i = n - 1; i >= 0; --i) {
        if (w[i] != 0) {
            return i64{64} * i + 64 - __builtin_clzll(w[i]);
        }
    }
    return 0;
}

/**
 * @brief Vergleicht zwei vorzeichenlose Zahlen gleicher Länge.
 * @param a Links. @param b Rechts. @param n Anzahl der Wörter.
 * @return -1, 0 oder 1.
 */
int vergleicheWorte(const u64* a, const u64* b, int n) {
    for (int i = n - 1; i >= 0; --i) {
        if (a[i] != b[i]) {
            return a[i] < b[i] ? -1 : 1;
        }
    }
    return 0;
}

/**
 * @brief Addiert b zu a.
 * @param a Summand und Ergebnis. @param b Summand. @param n Anzahl der Wörter.
 * @return Übertrag (0 oder 1).
 */
u64 addiereWorte(u64* a, const u64* b, int n) {
    u64 uebertrag = 0;
    for (int i = 0; i < n; ++i) {
        const u128 s = u128{a[i]} + b[i] + uebertrag;
        a[i] = static_cast<u64>(s);
        uebertrag = static_cast<u64>(s >> 64);
    }
    return uebertrag;
}

/**
 * @brief Zieht b von a ab.
 * @param a Minuend und Ergebnis. @param b Subtrahend. @param n Anzahl der Wörter.
 * @return Geliehener Übertrag (0 oder 1).
 */
u64 subtrahiereWorte(u64* a, const u64* b, int n) {
    u64 geliehen = 0;
    for (int i = 0; i < n; ++i) {
        const u128 d = u128{a[i]} - b[i] - geliehen;
        a[i] = static_cast<u64>(d);
        geliehen = static_cast<u64>(d >> 64) & 1;
    }
    return geliehen;
}

/**
 * @brief Erhöht eine Zahl um 1.
 * @param a Zahl und Ergebnis. @param n Anzahl der Wörter.
 */
void erhoeheWorte(u64* a, int n) {
    for (int i = 0; i < n; ++i) {
        if (++a[i] != 0) {
            return;
        }
    }
}

/**
 * @brief Liest ein Wort ab einer beliebigen Bitposition.
 * @param w Wörter. @param n Anzahl der Wörter. @param bit Position des niedrigsten Bits, auch negativ.
 * @return 64 Bits; Bits außerhalb der Zahl sind 0.
 */
u64 wortAb(const u64* w, int n, i64 bit) {
    const i64 wort = bit >> 6;
    const int rest = static_cast<int>(bit & 63);
    const u64 unten = wort >= 0 && wort < n ? w[wort] : 0;
    const u64 oben = wort + 1 >= 0 && wort + 1 < n ? w[wort + 1] : 0;
    return rest == 0 ? unten : (unten >> rest) | (oben << (64 - rest));
}

/**
 * @brief Prüft, ob unterhalb einer Bitposition ein Bit gesetzt ist.
 * @param w Wörter. @param n Anzahl der Wörter. @param bit Erste nicht mehr geprüfte Position.
 * @return true, wenn eines der Bits 0 bis bit - 1 gesetzt ist.
 */
bool bitsDarunter(const u64* w, int n, i64 bit) {
    for (int i = 0; i < n && i64{64} * i < bit; ++i) {
        const i64 anzahl = bit - i64{64} * i;
        const u64 maske = anzahl >= 64 ? ~u64{0} : (u64{1} << anzahl) - 1;
        if ((w[i] & maske) != 0) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Multipliziert zwei 256-Bit-Zahlen exakt.
 * @param ziel Acht Wörter Ergebnis. @param a Faktor. @param b Faktor.
 */
void multipliziereWorte(u64 (&ziel)[8], const u64* a, const u64* b) {
    for (u64& w : ziel) {
        w = 0;
    }
    for (int i = 0; i < 4; ++i) {
        u64 uebertrag = 0;
        for (int j = 0; j < 4; ++j) {
            const u128 p = u128{a[i]} * b[j] + ziel[i + j] + uebertrag;
            ziel[i + j] = static_cast<u64>(p);
            uebertrag = static_cast<u64>(p >> 64);
        }
        ziel[i + 4] = uebertrag;
    }
}

/** @brief Prüft auf eine negative Ganzzahl. @param a Zahl. @return true bei a < 0. */
bool istNegativ(const Ganzzahl& a) {
    return (a.w[3] & VORZEICHENBIT) != 0;
}

/** @brief Negiert im Zweierkomplement ohne Bereichsprüfung. @param a Zahl. @return -a modulo 2^256. */
Ganzzahl komplement(const Ganzzahl& a) {
    Ganzzahl e{{~a.w[0], ~a.w[1], ~a.w[2], ~a.w[3]}};
    erhoeheWorte(e.w, 4);
    return e;
}

/** @brief Liefert den Betrag als vorzeichenlose 256-Bit-Zahl. @param a Zahl. @return Betrag, auch bei -2^255. */
Ganzzahl betrag(const Ganzzahl& a) {
    return istNegativ(a) ? komplement(a) : a;
}

/**
 * @brief Bildet eine Ganzzahl aus Vorzeichen und Betrag und prüft den Wertebereich.
 * @param ziel Ergebnis; bei einem Fehler unverändert.
 * @param negativ Vorzeichen.
 * @param w Betrag.
 * @param n Anzahl der Wörter, mindestens 4.
 * @return OK oder AUSSERHALB.
 */
Zahlstatus ausBetrag(Ganzzahl& ziel, bool negativ, const u64* w, int n) {
    if (bitlaenge(w, n) > 129) {
        return Zahlstatus::AUSSERHALB;
    }
    const Ganzzahl b{{w[0], w[1], w[2], 0}};
    const Ganzzahl e = negativ ? komplement(b) : b;
    if (!imWertebereich(e)) {
        return Zahlstatus::AUSSERHALB;
    }
    ziel = e;
    return Zahlstatus::OK;
}

/** @brief Prüft auf 0,0. @param a Zahl. @return true bei 0,0 und -0,0. */
bool istNull(const Kommazahl& a) {
    return (a.w[0] | a.w[1] | a.w[2] | (a.w[3] & ~VORZEICHENBIT)) == 0;
}

/**
 * @brief Zerlegt eine Kommazahl.
 * @param a Endliche Zahl. Nicht normalisierte Beträge gelten als 0 (REQ-SYN-01).
 * @return Bestandteile.
 */
Zerlegt zerlege(const Kommazahl& a) {
    const i64 gespeichert = static_cast<i64>((a.w[3] & ~VORZEICHENBIT) >> 44);
    if (gespeichert == 0) {
        return Zerlegt{false, 0, {0, 0, 0, 0}};
    }
    return Zerlegt{(a.w[3] & VORZEICHENBIT) != 0,
                   gespeichert - EXPONENT_NULLPUNKT - (MANTISSENBITS - 1),
                   {a.w[0], a.w[1], a.w[2], (a.w[3] & OBERE_MANTISSE) | FUEHRENDE_EINS}};
}

/**
 * @brief Rundet (-1)^negativ * (w + Rest) * 2^exponent zur nächsten Kommazahl, bei Gleichstand zur geraden.
 *
 * Der Wertebereich wird nach dem Runden geprüft. Annahme: Auch "unter dem
 * kleinsten normalisierten Wert" gilt für den gerundeten Betrag.
 * @param ziel Ergebnis; bei einem Fehler unverändert.
 * @param negativ Vorzeichen.
 * @param w Betrag; ist rest gesetzt, muss er mindestens 238 Bits haben.
 * @param n Anzahl der Wörter.
 * @param exponent Zweierexponent.
 * @param rest true, wenn ein Rest größer als 0 und kleiner als 1 fehlt.
 * @return OK oder AUSSERHALB.
 */
Zahlstatus runde(Kommazahl& ziel, bool negativ, const u64* w, int n, i64 exponent, bool rest) {
    const i64 bits = bitlaenge(w, n);
    if (bits == 0) {
        ziel = Kommazahl{};
        return Zahlstatus::OK;
    }
    const i64 weg = bits - MANTISSENBITS;   // wegfallende Bits, negativ beim Auffüllen
    u64 m[4];
    for (int i = 0; i < 4; ++i) {
        m[i] = wortAb(w, n, weg + i64{64} * i);
    }
    i64 e = exponent + weg + (MANTISSENBITS - 1);
    if (weg > 0) {
        const bool haelfte = (wortAb(w, n, weg - 1) & 1) != 0;
        if (haelfte && (rest || (m[0] & 1) != 0 || bitsDarunter(w, n, weg - 1))) {
            erhoeheWorte(m, 4);
            if ((m[3] >> 45) != 0) {   // 2^237: Die unteren Bits sind alle 0.
                m[3] = FUEHRENDE_EINS;
                ++e;
            }
        }
    }
    if (e > EXPONENT_MAX) {
        return Zahlstatus::AUSSERHALB;
    }
    if (e < EXPONENT_MIN) {
        ziel = Kommazahl{};
        return Zahlstatus::OK;
    }
    ziel.w[0] = m[0];
    ziel.w[1] = m[1];
    ziel.w[2] = m[2];
    ziel.w[3] = (m[3] & OBERE_MANTISSE) | (static_cast<u64>(e + EXPONENT_NULLPUNKT) << 44) |
                (negativ ? VORZEICHENBIT : 0);
    return Zahlstatus::OK;
}

// --- Große natürliche Zahlen für die Dezimalumwandlung -----------------------

/** @brief Natürliche Zahl mit höchstens W Wörtern; w[n - 1] ist nicht 0, n ist 0 bei der Zahl 0. */
template <int W> struct Gross {
    int n;
    u64 w[static_cast<std::size_t>(W)];

    /** @brief Setzt den Wert. @param v Wert. */
    void setze(u64 v) {
        n = v != 0 ? 1 : 0;
        w[0] = v;
    }

    /** @brief Setzt den Wert aus vier Wörtern. @param v Wert. */
    void setze(const u64 (&v)[4]) {
        n = 0;
        for (int i = 0; i < 4; ++i) {
            w[i] = v[i];
            if (v[i] != 0) {
                n = i + 1;
            }
        }
    }

    /** @brief Berechnet wert * faktor + summand. @param faktor Faktor, nicht 0. @param summand Summand. */
    void malPlus(u64 faktor, u64 summand) {
        u64 uebertrag = summand;
        for (int i = 0; i < n; ++i) {
            const u128 p = u128{w[i]} * faktor + uebertrag;
            w[i] = static_cast<u64>(p);
            uebertrag = static_cast<u64>(p >> 64);
        }
        if (uebertrag != 0) {
            w[n++] = uebertrag;
        }
    }

    /** @brief Multipliziert mit 5^hoch. @param hoch Exponent ab 0. */
    void malFuenfHoch(i64 hoch) {
        constexpr u64 FUENF_HOCH_27 = 7450580596923828125U;
        for (; hoch >= 27; hoch -= 27) {
            malPlus(FUENF_HOCH_27, 0);
        }
        u64 rest = 1;
        for (; hoch > 0; --hoch) {
            rest *= 5;
        }
        malPlus(rest, 0);
    }

    /** @brief Verschiebt nach links. @param bits Anzahl ab 0. */
    void schiebe(i64 bits) {
        if (n == 0 || bits == 0) {
            return;
        }
        const int worte = static_cast<int>(bits >> 6);
        const int rest = static_cast<int>(bits & 63);
        const u64 oben = rest == 0 ? 0 : w[n - 1] >> (64 - rest);
        for (int i = n - 1; i >= 0; --i) {
            const u64 unten = rest == 0 || i == 0 ? 0 : w[i - 1] >> (64 - rest);
            w[i + worte] = (w[i] << rest) | unten;
        }
        for (int i = 0; i < worte; ++i) {
            w[i] = 0;
        }
        n += worte;
        if (oben != 0) {
            w[n++] = oben;
        }
    }

    /** @brief Addiert. @param b Summand. */
    void plus(const Gross& b) {
        while (n < b.n) {
            w[n++] = 0;
        }
        u64 uebertrag = addiereWorte(w, b.w, b.n);
        for (int i = b.n; uebertrag != 0 && i < n; ++i) {
            uebertrag = ++w[i] == 0 ? 1 : 0;
        }
        if (uebertrag != 0) {
            w[n++] = 1;
        }
    }

    /** @brief Subtrahiert. @param b Subtrahend, höchstens so groß wie dieser Wert. */
    void minus(const Gross& b) {
        u64 geliehen = subtrahiereWorte(w, b.w, b.n);
        for (int i = b.n; geliehen != 0 && i < n; ++i) {
            geliehen = w[i]-- == 0 ? 1 : 0;
        }
        while (n > 0 && w[n - 1] == 0) {
            --n;
        }
    }

    /** @brief Vergleicht. @param b Andere Zahl. @return -1, 0 oder 1. */
    int vergleiche(const Gross& b) const {
        if (n != b.n) {
            return n < b.n ? -1 : 1;
        }
        return vergleicheWorte(w, b.w, n);
    }
};

/** @brief Gültige Ziffern einer Zahl: 0,z1z2z3… * 10^stelle. */
struct Ziffern {
    int anzahl;
    i64 stelle;
    char z[AUSGABEZIFFERN + 1];
};

/**
 * @brief Erhöht die letzte Ziffer um 1 samt Übertrag und entfernt dabei entstehende Nullen am Ende.
 * @param d Ziffern, mindestens eine.
 */
void rundeAuf(Ziffern& d) {
    while (d.anzahl > 0 && d.z[d.anzahl - 1] == 9) {
        --d.anzahl;
    }
    if (d.anzahl == 0) {
        d.z[d.anzahl++] = 1;
        ++d.stelle;
        return;
    }
    ++d.z[d.anzahl - 1];
}

/**
 * @brief Bestimmt die kürzeste Ziffernfolge, die beim Zurücklesen dieselbe Zahl ergibt.
 *
 * Exaktes Verfahren nach Steele und White: wert = r / s, oben und unten sind
 * die halben Abstände zu den Nachbarzahlen in derselben Skala.
 * @tparam W Wörter je Zwischenwert.
 * @param d Ergebnis ohne Nullen am Ende.
 * @param a Betrag, nicht 0.
 */
template <int W> __attribute__((noinline)) void bestimmeZiffern(Ziffern& d, const Zerlegt& a) {
    Gross<W> r;
    Gross<W> s;
    Gross<W> oben;
    Gross<W> unten;
    r.setze(a.m);
    s.setze(1);
    oben.setze(1);
    unten.setze(1);
    // Schätzung der Anzahl der Stellen vor dem Komma aus dem führenden Bit: höchstens um 1 zu klein.
    constexpr i64 LOG10_VON_2 = 5295775688670LL;   // log10(2) * 2^44
    const i64 fuehrend = a.exponent + MANTISSENBITS - 1;
    i64 stelle = ((fuehrend * LOG10_VON_2) >> 44) + 1;
    // Skaliert mit 2 (halbe Abstände) und 10^stelle; die Zweierpotenzen werden zusammengefasst.
    i64 zweierR = 1;
    i64 zweierS = 1;
    i64 zweierAbstand = 0;
    if (a.exponent >= 0) {
        zweierR += a.exponent;
        zweierAbstand += a.exponent;
    } else {
        zweierS -= a.exponent;
    }
    if (stelle >= 0) {
        s.malFuenfHoch(stelle);
        zweierS += stelle;
    } else {
        r.malFuenfHoch(-stelle);
        oben.malFuenfHoch(-stelle);
        unten.malFuenfHoch(-stelle);
        zweierR -= stelle;
        zweierAbstand -= stelle;
    }
    // Bei einer Zweierpotenz liegt die nächstkleinere Zahl nur halb so weit entfernt.
    i64 zweierOben = zweierAbstand;
    if ((a.m[0] | a.m[1] | a.m[2]) == 0 && a.m[3] == FUEHRENDE_EINS) {
        ++zweierR;
        ++zweierS;
        ++zweierOben;
    }
    i64 gemeinsam = zweierR < zweierS ? zweierR : zweierS;
    gemeinsam = zweierAbstand < gemeinsam ? zweierAbstand : gemeinsam;
    r.schiebe(zweierR - gemeinsam);
    s.schiebe(zweierS - gemeinsam);
    oben.schiebe(zweierOben - gemeinsam);
    unten.schiebe(zweierAbstand - gemeinsam);

    // Gerade Mantisse: Auch die Mitte zur Nachbarzahl wird zu dieser Zahl gerundet.
    const bool gerade = (a.m[0] & 1) == 0;
    Gross<W> summe = r;
    summe.plus(oben);
    const int grenze = summe.vergleiche(s);
    if (grenze > 0 || (grenze == 0 && gerade)) {
        ++stelle;
    } else {
        r.malPlus(10, 0);
        oben.malPlus(10, 0);
        unten.malPlus(10, 0);
    }
    d.anzahl = 0;
    d.stelle = stelle;
    for (;;) {
        char ziffer = 0;
        while (r.vergleiche(s) >= 0) {
            r.minus(s);
            ++ziffer;
        }
        d.z[d.anzahl++] = ziffer;
        const int vergleichUnten = r.vergleiche(unten);
        const bool abrunden = vergleichUnten < 0 || (vergleichUnten == 0 && gerade);
        summe = r;
        summe.plus(oben);
        const int vergleichOben = summe.vergleiche(s);
        const bool aufrunden = vergleichOben > 0 || (vergleichOben == 0 && gerade);
        if (abrunden || aufrunden || d.anzahl == AUSGABEZIFFERN) {
            bool auf = aufrunden;
            if (abrunden == aufrunden) {   // Beides möglich oder Ziffern aufgebraucht: näher liegender Wert.
                r.malPlus(2, 0);
                const int mitte = r.vergleiche(s);
                auf = mitte > 0 || (mitte == 0 && (ziffer & 1) != 0);
            }
            if (auf) {
                rundeAuf(d);
            }
            break;
        }
        r.malPlus(10, 0);
        oben.malPlus(10, 0);
        unten.malPlus(10, 0);
    }
    while (d.anzahl > 1 && d.z[d.anzahl - 1] == 0) {
        --d.anzahl;
    }
}

// --- Zahlen in Texten --------------------------------------------------------

/** @brief Bestandteile eines Zahl-Strings; die Mantisse enthält höchstens ein Komma. */
struct Literal {
    bool negativ;
    const char* anfang;       ///< Erste Ziffer der Mantisse.
    const char* ende;         ///< Hinter der letzten Ziffer der Mantisse.
    i64 nachkommastellen;     ///< Geschriebene Nachkommastellen.
    i64 exponent;             ///< Geschriebener Exponent, im Betrag begrenzt.
};

/** @brief Prüft auf eine Dezimalziffer. @param c Zeichen. @return true bei 0 bis 9. */
bool istZiffer(char c) {
    return c >= '0' && c <= '9';
}

/** @brief Prüft auf Leerraum eines Zahl-Strings. @param c Zeichen. @return true bei Leerzeichen und Tabulator. */
bool istLeerraum(char c) {
    return c == ' ' || c == '\t';
}

/**
 * @brief Zerlegt einen Zahl-String ohne Leerraum am Rand.
 * @param l Ergebnis.
 * @param p Anfang.
 * @param ende Ende.
 * @return false, wenn der Text keine Zahl ist.
 */
bool zerlegeLiteral(Literal& l, const char* p, const char* ende) {
    l = Literal{false, nullptr, nullptr, 0, 0};
    if (p != ende && (*p == '+' || *p == '-')) {
        l.negativ = *p == '-';
        ++p;
    }
    l.anfang = p;
    while (p != ende && istZiffer(*p)) {
        ++p;
    }
    if (p == l.anfang) {
        return false;
    }
    if (p != ende && *p == ',') {
        const char* const komma = p++;
        while (p != ende && istZiffer(*p)) {
            ++p;
        }
        l.nachkommastellen = p - komma - 1;
        if (l.nachkommastellen == 0) {
            return false;
        }
    }
    l.ende = p;
    if (p != ende && (*p == 'e' || *p == 'E')) {
        ++p;
        bool minus = false;
        if (p != ende && (*p == '+' || *p == '-')) {
            minus = *p == '-';
            ++p;
        }
        if (p == ende) {
            return false;
        }
        while (p != ende && istZiffer(*p)) {
            l.exponent = l.exponent * 10 + (*p - '0');
            if (l.exponent > EXPONENT_GRENZE) {
                l.exponent = EXPONENT_GRENZE;
            }
            ++p;
        }
        if (minus) {
            l.exponent = -l.exponent;
        }
    }
    return p == ende;
}

/**
 * @brief Entfernt den Leerraum am Rand und zerlegt einen Zahl-String.
 * @param l Ergebnis; bei einem Text, der keine Zahl ist, die Zahl 0.
 * @param text Text. @param laenge Anzahl der Bytes.
 */
void zerlegeText(Literal& l, const char* text, std::size_t laenge) {
    const char* p = text;
    const char* ende = text + laenge;
    while (p != ende && istLeerraum(*p)) {
        ++p;
    }
    while (p != ende && istLeerraum(ende[-1])) {
        --ende;
    }
    if (!zerlegeLiteral(l, p, ende)) {
        l = Literal{false, "0", nullptr, 0, 0};
        l.ende = l.anfang + 1;
    }
}

/** @brief Zusammenhängende gültige Ziffern eines Literals: z * 10^exponent. */
struct Zifferfolge {
    const char* anfang;   ///< Erste Ziffer, die nicht 0 ist.
    const char* ende;     ///< Hinter der letzten Ziffer, die nicht 0 ist; gleich anfang bei der Zahl 0.
    i64 anzahl;           ///< Ziffern ohne Komma.
    i64 exponent;         ///< Zehnerexponent der letzten Ziffer.
};

/** @brief Entfernt Nullen am Anfang und am Ende der Mantisse. @param l Literal. @return Gültige Ziffern. */
Zifferfolge gueltigeZiffern(const Literal& l) {
    Zifferfolge f{l.anfang, l.ende, 0, l.exponent - l.nachkommastellen};
    while (f.anfang != f.ende && (*f.anfang == '0' || *f.anfang == ',')) {
        ++f.anfang;
    }
    while (f.anfang != f.ende && (f.ende[-1] == '0' || f.ende[-1] == ',')) {
        if (f.ende[-1] == '0') {
            ++f.exponent;
        }
        --f.ende;
    }
    for (const char* p = f.anfang; p != f.ende; ++p) {
        f.anzahl += *p != ',' ? 1 : 0;
    }
    return f;
}

/**
 * @brief Wandelt gültige Ziffern exakt in eine korrekt gerundete Kommazahl um.
 * @tparam W Wörter je Zwischenwert.
 * @param ziel Ergebnis. @param negativ Vorzeichen. @param f Ziffern, mindestens eine.
 * @return OK oder AUSSERHALB.
 */
template <int W> __attribute__((noinline)) Zahlstatus liesExakt(Kommazahl& ziel, bool negativ, const Zifferfolge& f) {
    constexpr int ZIFFERN_JE_SCHRITT = 19;
    Gross<W> z;
    z.setze(0);
    i64 uebrig = f.anzahl < LESEZIFFERN ? f.anzahl : LESEZIFFERN;
    i64 exponent = f.exponent + (f.anzahl - uebrig);
    u64 teil = 0;
    u64 faktor = 1;
    int ziffern = 0;
    const char* p = f.anfang;
    for (; uebrig > 0; ++p) {
        if (*p == ',') {
            continue;
        }
        teil = teil * 10 + static_cast<u64>(*p - '0');
        faktor *= 10;
        --uebrig;
        if (++ziffern == ZIFFERN_JE_SCHRITT || uebrig == 0) {
            z.malPlus(faktor, teil);
            teil = 0;
            faktor = 1;
            ziffern = 0;
        }
    }
    if (f.anzahl > LESEZIFFERN) {
        // Die letzte Ziffer der Folge ist nicht 0, der abgeschnittene Teil also auch nicht.
        z.malPlus(10, 1);
        --exponent;
    }
    if (exponent >= 0) {
        z.malFuenfHoch(exponent);
        return runde(ziel, negativ, z.w, z.n, exponent, false);
    }
    // z / 5^k: beide auf gleiche Bitlänge bringen, dann 256 Bits des Quotienten bestimmen.
    Gross<W> nenner;
    nenner.setze(1);
    nenner.malFuenfHoch(-exponent);
    const i64 unterschied = bitlaenge(z.w, z.n) - bitlaenge(nenner.w, nenner.n);
    if (unterschied > 0) {
        nenner.schiebe(unterschied);
    } else {
        z.schiebe(-unterschied);
    }
    u64 quotient[4] = {0, 0, 0, 0};
    for (int i = 255; i >= 0; --i) {
        if (z.vergleiche(nenner) >= 0) {
            z.minus(nenner);
            quotient[i >> 6] |= u64{1} << (i & 63);
        }
        z.schiebe(1);
    }
    return runde(ziel, negativ, quotient, 4, exponent + unterschied - 255, z.n != 0);
}

/**
 * @brief Addiert zwei zerlegte Kommazahlen.
 * @param ziel Ergebnis. @param a Erster Summand. @param b Zweiter Summand.
 * @return OK oder AUSSERHALB.
 */
Zahlstatus addiereZerlegt(Kommazahl& ziel, const Zerlegt& a, const Zerlegt& b) {
    // Platz unter der Mantisse: Weiter entfernte Bits beeinflussen nur noch den Rest.
    constexpr i64 PLATZ = 250;
    const bool nullA = bitlaenge(a.m, 4) == 0;
    const bool nullB = bitlaenge(b.m, 4) == 0;
    if (nullA || nullB) {
        const Zerlegt& c = nullA ? b : a;
        return runde(ziel, c.negativ, c.m, 4, c.exponent, false);
    }
    const bool tausche = a.exponent < b.exponent || (a.exponent == b.exponent && vergleicheWorte(a.m, b.m, 4) < 0);
    const Zerlegt& g = tausche ? b : a;   // größerer Betrag
    const Zerlegt& k = tausche ? a : b;
    const i64 abstand = g.exponent - k.exponent;
    u64 x[8];
    u64 y[8];
    for (int i = 0; i < 8; ++i) {
        x[i] = wortAb(g.m, 4, i64{64} * i - PLATZ);
        y[i] = abstand > 600 ? 0 : wortAb(k.m, 4, i64{64} * i - PLATZ + abstand);
    }
    const bool rest = abstand > PLATZ && bitsDarunter(k.m, 4, abstand - PLATZ);
    if (g.negativ == k.negativ) {
        addiereWorte(x, y, 8);
    } else {
        // Mit Rest ist das Ergebnis x - y - rest, also (x - y - 1) + (1 - rest).
        if (rest) {
            erhoeheWorte(y, 8);
        }
        subtrahiereWorte(x, y, 8);
    }
    return runde(ziel, g.negativ, x, 8, g.exponent - PLATZ, rest);
}

} // namespace

// --- Ganzzahlen --------------------------------------------------------------

/** @brief Wandelt eine Maschinenzahl um. @param wert Zahl. @return Ganzzahl mit gleichem Wert. */
Ganzzahl ganzzahlAus(std::int64_t wert) {
    const u64 fuellung = wert < 0 ? ~u64{0} : 0;
    return Ganzzahl{{static_cast<u64>(wert), fuellung, fuellung, fuellung}};
}

// Einzige Stelle, an der der Wertebereich festliegt. Annahme (Annahmen.md): Es
// gelten die in REQ-SYN-01 genannten Grenzen -2^128 und 2^128 - 1, obwohl in
// 256 Bit gespeichert wird. ausBetrag setzt nur voraus, dass der Betrag in 129 Bit passt.
/** @brief Prüft den Wertebereich -2^128 bis 2^128 - 1. @param a Zahl. @return true, wenn a im Wertebereich liegt. */
bool imWertebereich(const Ganzzahl& a) {
    const u64 fuellung = istNegativ(a) ? ~u64{0} : 0;
    return a.w[2] == fuellung && a.w[3] == fuellung;
}

/** @brief Wandelt in eine Maschinenzahl um. @param a Zahl. @param ziel Ergebnis. @return false, wenn a nicht in 64 Bit passt (Ziel unverändert). */
bool alsMaschinenzahl(const Ganzzahl& a, std::int64_t& ziel) {
    const u64 fuellung = (a.w[0] & VORZEICHENBIT) != 0 ? ~u64{0} : 0;
    if (a.w[1] != fuellung || a.w[2] != fuellung || a.w[3] != fuellung) {
        return false;
    }
    ziel = static_cast<i64>(a.w[0]);
    return true;
}

/** @brief Addiert. @param ziel Ergebnis. @param a Erster Summand. @param b Zweiter Summand. @return OK oder AUSSERHALB. */
Zahlstatus addiere(Ganzzahl& ziel, const Ganzzahl& a, const Ganzzahl& b) {
    const bool negativA = istNegativ(a);
    const bool negativB = istNegativ(b);
    Ganzzahl x = betrag(a);
    Ganzzahl y = betrag(b);
    if (negativA == negativB) {
        u64 summe[5] = {x.w[0], x.w[1], x.w[2], x.w[3], 0};
        summe[4] = addiereWorte(summe, y.w, 4);
        return ausBetrag(ziel, negativA, summe, 5);
    }
    if (vergleicheWorte(x.w, y.w, 4) >= 0) {
        subtrahiereWorte(x.w, y.w, 4);
        return ausBetrag(ziel, negativA, x.w, 4);
    }
    subtrahiereWorte(y.w, x.w, 4);
    return ausBetrag(ziel, negativB, y.w, 4);
}

/** @brief Subtrahiert. @param ziel Ergebnis a - b. @param a Minuend. @param b Subtrahend. @return OK oder AUSSERHALB. */
Zahlstatus subtrahiere(Ganzzahl& ziel, const Ganzzahl& a, const Ganzzahl& b) {
    // Ein Wort mehr als nötig, damit auch das Vorzeichen der Differenz stimmt.
    u64 d[5] = {a.w[0], a.w[1], a.w[2], a.w[3], istNegativ(a) ? ~u64{0} : 0};
    const u64 s[5] = {b.w[0], b.w[1], b.w[2], b.w[3], istNegativ(b) ? ~u64{0} : 0};
    subtrahiereWorte(d, s, 5);
    const bool negativ = (d[4] & VORZEICHENBIT) != 0;
    if (negativ) {
        for (u64& w : d) {
            w = ~w;
        }
        erhoeheWorte(d, 5);
    }
    return ausBetrag(ziel, negativ, d, 5);
}

/** @brief Multipliziert. @param ziel Ergebnis. @param a Erster Faktor. @param b Zweiter Faktor. @return OK oder AUSSERHALB. */
Zahlstatus multipliziere(Ganzzahl& ziel, const Ganzzahl& a, const Ganzzahl& b) {
    const Ganzzahl x = betrag(a);
    const Ganzzahl y = betrag(b);
    u64 produkt[8];
    multipliziereWorte(produkt, x.w, y.w);
    return ausBetrag(ziel, istNegativ(a) != istNegativ(b), produkt, 8);
}

/** @brief Negiert. @param ziel Ergebnis -a. @param a Zahl. @return OK oder AUSSERHALB (bei -2^128). */
Zahlstatus negiere(Ganzzahl& ziel, const Ganzzahl& a) {
    const Ganzzahl b = betrag(a);
    return ausBetrag(ziel, !istNegativ(a), b.w, 4);
}

/** @brief Vergleicht. @param a Links. @param b Rechts. @return -1, 0 oder 1 für kleiner, gleich, größer. */
int vergleiche(const Ganzzahl& a, const Ganzzahl& b) {
    if (istNegativ(a) != istNegativ(b)) {
        return istNegativ(a) ? -1 : 1;
    }
    return vergleicheWorte(a.w, b.w, 4);
}

/**
 * @brief Liefert den nichtnegativen Rest einer Division (Bereichsabbildung, REQ-SEM-03).
 * @param a Dividend ab 0, als vorzeichenlose 256-Bit-Zahl.
 * @param b Divisor größer als 0, als vorzeichenlose 256-Bit-Zahl.
 * @return a mod b.
 */
Ganzzahl restVon(const Ganzzahl& a, const Ganzzahl& b) {
    Ganzzahl rest{};
    for (i64 i = bitlaenge(a.w, 4) - 1; i >= 0; --i) {
        const bool uebertrag = istNegativ(rest);
        addiereWorte(rest.w, rest.w, 4);
        rest.w[0] |= (a.w[i >> 6] >> (i & 63)) & 1;
        if (uebertrag || vergleicheWorte(rest.w, b.w, 4) >= 0) {
            subtrahiereWorte(rest.w, b.w, 4);
        }
    }
    return rest;
}

// --- Kommazahlen -------------------------------------------------------------

/** @brief Addiert mit Rundung zur geraden Zahl. @param ziel Ergebnis. @param a Erster Summand. @param b Zweiter Summand. @return OK oder AUSSERHALB. Beträge unter dem kleinsten normalisierten Wert (2^-262142) ergeben 0,0, auch bei negativem Vorzeichen; -0,0 entsteht nie. Maßgeblich ist der auf 237 Bits gerundete Betrag: Was knapp darunter liegt und auf 2^-262142 aufgerundet wird, ergibt 2^-262142 und nicht 0,0. */
Zahlstatus addiere(Kommazahl& ziel, const Kommazahl& a, const Kommazahl& b) {
    return addiereZerlegt(ziel, zerlege(a), zerlege(b));
}

/** @brief Subtrahiert; Rundung und kleine Beträge wie beim Addieren. @param ziel Ergebnis a - b. @param a Minuend. @param b Subtrahend. @return OK oder AUSSERHALB. */
Zahlstatus subtrahiere(Kommazahl& ziel, const Kommazahl& a, const Kommazahl& b) {
    Zerlegt y = zerlege(b);
    y.negativ = !y.negativ;
    return addiereZerlegt(ziel, zerlege(a), y);
}

/** @brief Multipliziert; Rundung und kleine Beträge wie beim Addieren. @param ziel Ergebnis. @param a Erster Faktor. @param b Zweiter Faktor. @return OK oder AUSSERHALB. */
Zahlstatus multipliziere(Kommazahl& ziel, const Kommazahl& a, const Kommazahl& b) {
    const Zerlegt x = zerlege(a);
    const Zerlegt y = zerlege(b);
    u64 produkt[8];
    multipliziereWorte(produkt, x.m, y.m);
    return runde(ziel, x.negativ != y.negativ, produkt, 8, x.exponent + y.exponent, false);
}

/** @brief Dividiert; Rundung und kleine Beträge wie beim Addieren. @param ziel Ergebnis a / b. @param a Dividend. @param b Divisor. @return OK, AUSSERHALB oder DIVISION_DURCH_NULL. */
Zahlstatus dividiere(Kommazahl& ziel, const Kommazahl& a, const Kommazahl& b) {
    Zerlegt x = zerlege(a);
    const Zerlegt y = zerlege(b);
    if (bitlaenge(y.m, 4) == 0) {
        return Zahlstatus::DIVISION_DURCH_NULL;
    }
    if (bitlaenge(x.m, 4) == 0) {
        ziel = Kommazahl{};
        return Zahlstatus::OK;
    }
    u64 quotient[4] = {0, 0, 0, 0};
    for (int i = 255; i >= 0; --i) {
        if (vergleicheWorte(x.m, y.m, 4) >= 0) {
            subtrahiereWorte(x.m, y.m, 4);
            quotient[i >> 6] |= u64{1} << (i & 63);
        }
        addiereWorte(x.m, x.m, 4);
    }
    return runde(ziel, x.negativ != y.negativ, quotient, 4, x.exponent - y.exponent - 255, bitlaenge(x.m, 4) != 0);
}

/** @brief Negiert; 0,0 bleibt 0,0. @param ziel Ergebnis -a. @param a Zahl. */
void negiere(Kommazahl& ziel, const Kommazahl& a) {
    if (istNull(a)) {
        ziel = Kommazahl{};
        return;
    }
    ziel = a;
    ziel.w[3] ^= VORZEICHENBIT;
}

/** @brief Vergleicht. @param a Links. @param b Rechts. @return -1, 0 oder 1 für kleiner, gleich, größer. */
int vergleiche(const Kommazahl& a, const Kommazahl& b) {
    const int vorzeichenA = istNull(a) ? 0 : (a.w[3] & VORZEICHENBIT) != 0 ? -1 : 1;
    const int vorzeichenB = istNull(b) ? 0 : (b.w[3] & VORZEICHENBIT) != 0 ? -1 : 1;
    if (vorzeichenA != vorzeichenB) {
        return vorzeichenA < vorzeichenB ? -1 : 1;
    }
    return vorzeichenA * vergleicheWorte(a.w, b.w, 4);
}

/** @brief Wandelt eine Ganzzahl in die nächste Kommazahl um. @param a Zahl. @return Kommazahl (im Wertebereich exakt). */
Kommazahl alsKommazahl(const Ganzzahl& a) {
    const Ganzzahl b = betrag(a);
    Kommazahl ergebnis{};
    runde(ergebnis, istNegativ(a), b.w, 4, 0, false);   // Jede 256-Bit-Zahl liegt im Wertebereich.
    return ergebnis;
}

/** @brief Rundet mathematisch zur geraden Zahl (2,5 → 2; 3,5 → 4; -2,5 → -2; REQ-SYN-02). @param ziel Ergebnis. @param a Zahl. @return OK oder AUSSERHALB. */
Zahlstatus rundeZurGeraden(Ganzzahl& ziel, const Kommazahl& a) {
    const Zerlegt x = zerlege(a);
    if (bitlaenge(x.m, 4) == 0 || x.exponent < -(MANTISSENBITS + 1)) {   // Betrag kleiner als 0,5
        ziel = Ganzzahl{};
        return Zahlstatus::OK;
    }
    if (x.exponent >= 0) {   // Betrag mindestens 2^236
        return Zahlstatus::AUSSERHALB;
    }
    const i64 weg = -x.exponent;
    u64 w[4];
    for (int i = 0; i < 4; ++i) {
        w[i] = wortAb(x.m, 4, weg + i64{64} * i);
    }
    const bool haelfte = (wortAb(x.m, 4, weg - 1) & 1) != 0;
    if (haelfte && ((w[0] & 1) != 0 || bitsDarunter(x.m, 4, weg - 1))) {
        erhoeheWorte(w, 4);
    }
    return ausBetrag(ziel, x.negativ, w, 4);
}

// --- Ausgabe -----------------------------------------------------------------

/**
 * @brief Schreibt eine Ganzzahl dezimal, negative mit führendem Minus.
 * @param puffer Ziel mit mindestens GANZZAHL_TEXT_MAX Bytes; ohne Nullbyte am Ende.
 * @param a Zahl.
 * @return Anzahl der geschriebenen Bytes.
 */
std::size_t schreibe(char* puffer, const Ganzzahl& a) {
    // Teilt in 32-Bit-Schritten, damit keine 128-Bit-Division nötig ist.
    constexpr u64 TEILER = 1000000000;
    Ganzzahl b = betrag(a);
    char rueckwaerts[GANZZAHL_TEXT_MAX + 10];
    std::size_t n = 0;
    do {
        u64 rest = 0;
        for (int i = 3; i >= 0; --i) {
            const u64 oben = (rest << 32) | (b.w[i] >> 32);
            const u64 unten = ((oben % TEILER) << 32) | (b.w[i] & 0xFFFFFFFFU);
            b.w[i] = ((oben / TEILER) << 32) | (unten / TEILER);
            rest = unten % TEILER;
        }
        for (int i = 0; i < 9; ++i) {
            rueckwaerts[n++] = static_cast<char>('0' + rest % 10);
            rest /= 10;
        }
    } while (bitlaenge(b.w, 4) != 0);
    while (n > 1 && rueckwaerts[n - 1] == '0') {
        --n;
    }
    std::size_t laenge = 0;
    if (istNegativ(a)) {
        puffer[laenge++] = '-';
    }
    while (n > 0) {
        puffer[laenge++] = rueckwaerts[--n];
    }
    return laenge;
}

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
std::size_t schreibe(char* puffer, const Kommazahl& a) {
    const Zerlegt x = zerlege(a);
    char* p = puffer;
    if (bitlaenge(x.m, 4) == 0) {
        *p++ = '0';
        *p++ = ',';
        *p++ = '0';
        return 3;
    }
    Ziffern d;
    if (x.exponent > -700 && x.exponent < 300) {
        bestimmeZiffern<24>(d, x);
    } else {
        bestimmeZiffern<4120>(d, x);
    }
    if (x.negativ) {
        *p++ = '-';
    }
    if (d.stelle <= 0) {
        *p++ = '0';
    }
    for (i64 i = 0; i < d.stelle; ++i) {
        *p++ = static_cast<char>('0' + (i < d.anzahl ? d.z[i] : 0));
    }
    *p++ = ',';
    for (i64 i = d.stelle; i < 0; ++i) {
        *p++ = '0';
    }
    i64 i = d.stelle > 0 ? d.stelle : 0;
    if (i >= d.anzahl) {
        *p++ = '0';
    }
    for (; i < d.anzahl; ++i) {
        *p++ = static_cast<char>('0' + d.z[i]);
    }
    return static_cast<std::size_t>(p - puffer);
}

// --- Texte -------------------------------------------------------------------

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
Textanalyse analysiere(const char* text, std::size_t laenge) {
    std::size_t vorne = 0;
    while (vorne < laenge && istLeerraum(text[vorne])) {
        ++vorne;
    }
    if (vorne == laenge) {
        return laenge == 0 ? Textanalyse{Textart::TEXT, 0, 0} : Textanalyse{Textart::NUR_LEERRAUM, vorne, 0};
    }
    std::size_t hinten = 0;
    while (istLeerraum(text[laenge - 1 - hinten])) {
        ++hinten;
    }
    Literal l;
    if (!zerlegeLiteral(l, text + vorne, text + (laenge - hinten))) {
        return Textanalyse{Textart::TEXT, 0, 0};
    }
    const bool komma = l.exponent < 0 || l.nachkommastellen > l.exponent;
    return Textanalyse{komma ? Textart::KOMMAZAHL : Textart::GANZZAHL, vorne, hinten};
}

/** @brief Summiert alle Bytes vorzeichenlos. @param text Bytes. @param laenge Anzahl. @return Byte-Summe ("Anna" → 382). */
Ganzzahl byteSumme(const char* text, std::size_t laenge) {
    u64 summe = 0;
    for (std::size_t i = 0; i < laenge; ++i) {
        summe += static_cast<unsigned char>(text[i]);
    }
    return Ganzzahl{{summe, 0, 0, 0}};
}

/**
 * @brief Liest eine Ganzzahl aus einem Text der Art GANZZAHL.
 *
 * Der Leerraum am Rand zählt nicht mit. Ist die Mantisse 0, ist das Ergebnis 0 und OK, auch bei
 * beliebig großem Exponenten ("0e99999999999999999999"); "-0" ergibt 0.
 * @param ziel Ergebnis. @param text Text. @param laenge Anzahl der Bytes.
 * @return OK oder AUSSERHALB (auch bei sehr großen Exponenten).
 */
Zahlstatus liesGanzzahl(Ganzzahl& ziel, const char* text, std::size_t laenge) {
    Literal l;
    zerlegeText(l, text, laenge);
    const Zifferfolge f = gueltigeZiffern(l);
    if (f.anzahl == 0) {
        ziel = Ganzzahl{};
        return Zahlstatus::OK;
    }
    if (f.anzahl + f.exponent > 76) {   // 10^76 passt in 256 Bit, liegt aber weit außerhalb des Wertebereichs.
        return Zahlstatus::AUSSERHALB;
    }
    Gross<5> z;
    z.setze(0);
    for (const char* p = f.anfang; p != f.ende; ++p) {
        if (*p != ',') {
            z.malPlus(10, static_cast<u64>(*p - '0'));
        }
    }
    for (i64 i = 0; i < f.exponent; ++i) {
        z.malPlus(10, 0);
    }
    while (z.n < 5) {
        z.w[z.n++] = 0;
    }
    return ausBetrag(ziel, l.negativ, z.w, 5);
}

/**
 * @brief Liest eine Kommazahl aus einem Text der Art GANZZAHL oder KOMMAZAHL, korrekt gerundet.
 *
 * Der Leerraum am Rand zählt nicht mit. "-0,0" und jede andere Mantisse 0 ergeben bei beliebigem
 * Exponenten 0,0 ohne Vorzeichen. Für Beträge um den kleinsten normalisierten Wert gilt dasselbe
 * wie beim Addieren.
 * @param ziel Ergebnis. @param text Text. @param laenge Anzahl der Bytes.
 * @return OK oder AUSSERHALB; zu kleine Beträge ergeben 0,0.
 */
Zahlstatus liesKommazahl(Kommazahl& ziel, const char* text, std::size_t laenge) {
    Literal l;
    zerlegeText(l, text, laenge);
    const Zifferfolge f = gueltigeZiffern(l);
    const i64 stelle = f.anzahl + f.exponent;   // Wert liegt in [10^(stelle-1), 10^stelle).
    if (f.anzahl == 0 || stelle < -78920) {
        ziel = Kommazahl{};
        return Zahlstatus::OK;
    }
    if (stelle > 78920) {
        return Zahlstatus::AUSSERHALB;
    }
    if (f.anzahl < 300 && f.exponent > -400 && f.exponent < 300) {
        return liesExakt<40>(ziel, l.negativ, f);
    }
    return liesExakt<9600>(ziel, l.negativ, f);
}

} // namespace deu
