/**
 * @file Konstantenfaltung.cpp
 * @brief Rechnen mit Werten, die beim Kompilieren feststehen.
 */
#include "Konstantenfaltung.hpp"

#include <algorithm>
#include <array>
#include <memory>
#include <utility>
#include <vector>

namespace deutsch::semantik {
namespace {

/** @brief Besitzt die Texte, die während einer Rechnung entstehen. */
class Textspeicher {
public:
    /** @brief Liefert den Speichergeber für die Rechenfunktionen. @return Speichergeber; gültig, solange das Objekt lebt. */
    deu::Speichergeber geber() { return {&Textspeicher::hole, this}; }

private:
    /** @brief Liefert Speicher; die Größe ist durch wirdZuLang schon begrenzt. @param kontext Textspeicher. @param bytes Anzahl. @return Speicher, nie nullptr. */
    static char* hole(void* kontext, std::size_t bytes) {
        auto* selbst = static_cast<Textspeicher*>(kontext);
        selbst->stuecke_.push_back(std::make_unique<char[]>(bytes + 1));
        return selbst->stuecke_.back().get();
    }
    std::vector<std::unique_ptr<char[]>> stuecke_;
};

/** @brief Übersetzt in die Darstellung der Laufzeit. @param k Konstante; muss länger leben als das Ergebnis. @return Wert. */
deu::Wert alsWert(const Konst& k) {
    deu::Wert w;
    w.art = k.art;
    w.ganz = k.ganz;
    w.komma = k.komma;
    w.text = k.text.data();
    w.laenge = k.text.size();
    return w;
}

/** @brief Übersetzt aus der Darstellung der Laufzeit und kopiert Texte. @param w Wert. @return Konstante. */
Konst ausWert(const deu::Wert& w) {
    Konst k;
    k.art = w.art;
    if (w.art == Wertart::GANZZAHL) {
        k.ganz = w.ganz;
    } else if (w.art == Wertart::KOMMAZAHL) {
        k.komma = w.komma;
    } else if (w.laenge > 0) {
        k.text.assign(w.text, w.laenge);
    }
    return k;
}

/** @brief Stellt eine Zahl dar. @param zahl Ganzzahl. @return Text. */
std::string zahltext(const deu::Ganzzahl& zahl) {
    std::array<char, deu::GANZZAHL_TEXT_MAX> puffer{};
    return {puffer.data(), deu::schreibe(puffer.data(), zahl)};
}

/** @brief Stellt eine Zahl dar. @param zahl Kommazahl. @return Text. */
std::string zahltext(const deu::Kommazahl& zahl) {
    std::vector<char> puffer(deu::KOMMAZAHL_TEXT_MAX);
    return {puffer.data(), deu::schreibe(puffer.data(), zahl)};
}

/** @brief Übersetzt das Ergebnis einer Umwandlung. @param u Ergebnis der Laufzeitfunktion. @return Ergebnis mit eigenen Texten. */
Konstantenumwandlung ausUmwandlung(const deu::Umwandlungsergebnis& u) {
    Konstantenumwandlung e;
    e.fehler = u.fehler;
    e.text = u.text;
    if (u.fehler != deu::Rechenfehler::KEINER) {
        return e;
    }
    e.wert = ausWert(u.wert);
    e.gerundet = u.gerundet;
    if (u.gerundet) {
        e.vorher = zahltext(u.vorher);
    }
    return e;
}

/** @brief Prüft auf einen Text, der kein Zahl-String ist. @param k Konstante. @return true auch bei "" und reinem Leerraum. */
bool istReinerText(const Konst& k) {
    return k.art == Wertart::TEXT && !istZahlString(k.text);
}

/** @brief Liefert einen Operanden als Zahl. @param k Konstante. @return Umwandlung; bei Zahlen unverändert. */
Konstantenumwandlung zahlVon(const Konst& k) {
    if (k.art == Wertart::TEXT) {
        return zahlAusText(k);
    }
    Konstantenumwandlung u;
    u.wert = k;
    return u;
}

/**
 * @brief Prüft vor dem Rechnen, ob ein Produkt einen Text über MAX_TEXTLAENGE ergäbe.
 *
 * Nur Multiplikationen können beliebig lange Texte erzeugen: durch das
 * Wiederholen eines Texts oder des Leerraums eines Zahl-Strings (REQ-SYN-14).
 * @param a Linker Operand. @param b Rechter Operand. @param ziel Art des Speicherziels.
 * @return true, wenn das Ergebnis erst zur Laufzeit entstehen soll; false auch bei Fehlern, die rechne selbst meldet.
 */
bool wirdZuLang(const Konst& a, const Konst& b, deu::Zielart ziel) {
    std::size_t laenge = 0;
    std::size_t zusatz = 0;
    const Konst* anzahl = nullptr;
    if (istReinerText(b)) {
        laenge = b.text.size();
        anzahl = &a;
    } else if (istReinerText(a)) {
        laenge = a.text.size();
        anzahl = &b;
    } else if (ziel == deu::Zielart::TEXT && (a.art == Wertart::TEXT || b.art == Wertart::TEXT)) {
        const bool linksText = a.art == Wertart::TEXT;
        const Konst& traeger = linksText ? a : b;
        const deu::Textanalyse analyse = deu::analysiere(traeger.text.data(), traeger.text.size());
        laenge = analyse.vorne + analyse.hinten;
        anzahl = linksText ? &b : &a;
        // Bei zwei Zahl-Strings erhöhen die Bytes des Leerraums (höchstens 32 je Byte) die Anzahl.
        zusatz = linksText && b.art == Wertart::TEXT ? b.text.size() * 32 : 0;
    }
    if (laenge == 0) {
        return false;
    }
    Konstantenumwandlung n = zahlVon(*anzahl);
    if (n.fehler == deu::Rechenfehler::KEINER) {
        n = wandleKonst(n.wert, Wertart::GANZZAHL);
    }
    if (n.fehler != deu::Rechenfehler::KEINER) {
        return false;
    }
    const bool positiv = deu::vergleiche(n.wert.ganz, deu::Ganzzahl{}) > 0;
    std::int64_t klein = 0;
    if (!deu::alsMaschinenzahl(n.wert.ganz, klein)) {
        return positiv;
    }
    const std::size_t male = (positiv ? static_cast<std::size_t>(klein) : 0) + zusatz;
    return male > MAX_TEXTLAENGE / laenge;
}

/**
 * @brief Bestimmt die Warnungsanlässe eines Produkts, das nicht berechnet wird.
 * @param a Linker Operand. @param b Rechter Operand.
 * @return Anlässe wie bei rechne, ohne wert.
 */
Konstantenrechnung nurAnlaesse(const Konst& a, const Konst& b) {
    Konstantenrechnung e;
    e.textIstRechts = istReinerText(b);
    e.textWiederholt = e.textIstRechts || istReinerText(a);
    if (!e.textWiederholt) {
        e.links = zahlVon(a).text;
        e.rechts = zahlVon(b).text;
        return e;
    }
    const Konstantenumwandlung anzahl = zahlVon(e.textIstRechts ? a : b);
    (e.textIstRechts ? e.links : e.rechts) = anzahl.text;
    if (anzahl.wert.art == Wertart::KOMMAZAHL) {
        e.gerundet = true;
        e.vorher = alsText(anzahl.wert);
        e.nachher = alsText(wandleKonst(anzahl.wert, Wertart::GANZZAHL).wert);
    }
    return e;
}

/** @brief Dezimalzahl: ziffern * 10^exponent. */
struct Dezimalzahl {
    std::string ziffern;     ///< Ziffern ohne Vorzeichen.
    long exponent = 0;       ///< Exponent zur Basis 10.
    bool negativ = false;    ///< Vorzeichen.
};

/** @brief Zerlegt ein Zahl-Literal. @param literal Gültiges Zahl-Literal. @return Dezimalzahl. */
Dezimalzahl zerlege(std::string_view literal) {
    Dezimalzahl d;
    bool nachKomma = false;
    for (std::size_t i = 0; i < literal.size(); ++i) {
        const char c = literal[i];
        if (c == '-') {
            d.negativ = true;
        } else if (c == ',') {
            nachKomma = true;
        } else if (c == 'e' || c == 'E') {
            std::size_t j = i + 1;
            const bool minus = j < literal.size() && literal[j] == '-';
            if (j < literal.size() && (literal[j] == '-' || literal[j] == '+')) {
                ++j;
            }
            long wert = 0;
            for (; j < literal.size() && wert < 1000000; ++j) {
                wert = wert * 10 + (literal[j] - '0');
            }
            d.exponent += minus ? -wert : wert;
            break;
        } else if (c >= '0' && c <= '9') {
            d.ziffern += c;
            if (nachKomma) {
                --d.exponent;
            }
        }
    }
    return d;
}

/** @brief Bringt eine Dezimalzahl auf einen kleineren Exponenten. @param d Zahl. @param exponent Neuer Exponent. */
void skaliere(Dezimalzahl& d, long exponent) {
    d.ziffern.append(static_cast<std::size_t>(d.exponent - exponent), '0');
    d.exponent = exponent;
}

/** @brief Vergleicht Beträge gleich skalierter Zahlen. @param a Ziffern. @param b Ziffern. @return Negativ, 0 oder positiv. */
int vergleicheBetrag(const std::string& a, const std::string& b) {
    return a.size() != b.size() ? (a.size() < b.size() ? -1 : 1) : a.compare(b);
}

/** @brief Addiert Beträge gleicher Länge. @param a Ziffern. @param b Ziffern. @return Summe. */
std::string addiereBetrag(const std::string& a, const std::string& b) {
    std::string summe(a.size() + 1, '0');
    int uebertrag = 0;
    for (std::size_t i = a.size(); i-- > 0;) {
        const int z = (a[i] - '0') + (b[i] - '0') + uebertrag;
        summe[i + 1] = static_cast<char>('0' + z % 10);
        uebertrag = z / 10;
    }
    summe[0] = static_cast<char>('0' + uebertrag);
    return summe;
}

/** @brief Subtrahiert Beträge gleicher Länge. @param a Größerer Betrag. @param b Kleinerer Betrag. @return a - b. */
std::string subtrahiereBetrag(const std::string& a, const std::string& b) {
    std::string differenz(a.size(), '0');
    int leihe = 0;
    for (std::size_t i = a.size(); i-- > 0;) {
        int z = (a[i] - '0') - (b[i] - '0') - leihe;
        leihe = z < 0 ? 1 : 0;
        z += leihe * 10;
        differenz[i] = static_cast<char>('0' + z);
    }
    return differenz;
}

} // namespace

/** @brief Erzeugt eine Ganzzahl. @param wert Zahl. @return Konstante. */
Konst konstAus(std::int64_t wert) {
    Konst k;
    k.ganz = deu::ganzzahlAus(wert);
    return k;
}

/** @brief Erzeugt einen Text. @param text Inhalt. @return Konstante. */
Konst konstAus(std::string text) {
    Konst k;
    k.art = Wertart::TEXT;
    k.text = std::move(text);
    return k;
}

/** @brief Liefert den Standardwert einer Art (REQ-SYN-01). @param art Art. @return 0, 0,0 oder "". */
Konst standardwert(Wertart art) {
    Konst k;
    k.art = art;
    return k;
}

/** @brief Prüft auf gleiche Art und gleichen Wert. @param a Wert. @param b Wert. @return true bei Gleichheit. */
bool gleich(const Konst& a, const Konst& b) {
    if (a.art != b.art) {
        return false;
    }
    switch (a.art) {
    case Wertart::GANZZAHL: return deu::vergleiche(a.ganz, b.ganz) == 0;
    case Wertart::KOMMAZAHL: return deu::vergleiche(a.komma, b.komma) == 0;
    case Wertart::TEXT: break;
    }
    return a.text == b.text;
}

/** @brief Stellt einen Wert dezimal bzw. als Text dar. @param wert Wert. @return Text wie bei einer Ausgabe. */
std::string alsText(const Konst& wert) {
    switch (wert.art) {
    case Wertart::GANZZAHL: return zahltext(wert.ganz);
    case Wertart::KOMMAZAHL: return zahltext(wert.komma);
    case Wertart::TEXT: break;
    }
    return wert.text;
}

/**
 * @brief Rechnet zwei Konstanten nach REQ-SYN-14.
 * @param op Operation. @param a Linker Operand. @param b Rechter Operand.
 * @param ziel Art des Speicherziels; das Ergebnis wird nicht in sie umgewandelt.
 * @return Ergebnis mit allen Anlässen für Warnungen.
 */
Konstantenrechnung rechneKonst(deu::Rechenart op, const Konst& a, const Konst& b, deu::Zielart ziel) {
    if (op == deu::Rechenart::PRODUKT && wirdZuLang(a, b, ziel)) {
        return nurAnlaesse(a, b);
    }
    Konstantenrechnung e;
    Textspeicher speicher;
    const deu::Rechenergebnis r = deu::rechne(op, alsWert(a), alsWert(b), ziel, speicher.geber());
    e.fehler = r.fehler;
    e.links = r.links;
    e.rechts = r.rechts;
    e.textWiederholt = r.textWiederholt;
    e.textIstRechts = r.textIstRechts;
    e.gerundet = r.wiederholungGerundet;
    if (e.gerundet) {
        e.vorher = zahltext(r.anzahlVorher);
        e.nachher = zahltext(r.anzahlNachher);
    }
    // Aneinandergehängte Texte sind höchstens so lang wie beide Operanden zusammen;
    // hier genügt es, ein zu langes Ergebnis zu verwerfen.
    if (r.fehler == deu::Rechenfehler::KEINER && (r.wert.art != Wertart::TEXT || r.wert.laenge <= MAX_TEXTLAENGE)) {
        e.wert = ausWert(r.wert);
    }
    return e;
}

/** @brief Wandelt eine Konstante um (REQ-SYN-02). @param wert Wert. @param ziel Zielart. @return Ergebnis mit Warnungsanlässen. */
Konstantenumwandlung wandleKonst(const Konst& wert, Wertart ziel) {
    Textspeicher speicher;
    return ausUmwandlung(deu::wandleUm(alsWert(wert), ziel, speicher.geber()));
}

/** @brief Wandelt einen Text in seine Zahl um (REQ-SYN-02). @param text Konstante der Art TEXT. @return Ganzzahl oder Kommazahl. */
Konstantenumwandlung zahlAusText(const Konst& text) {
    Textspeicher speicher;
    return ausUmwandlung(deu::alsZahl(alsWert(text), speicher.geber()));
}

/** @brief Prüft auf einen Zahl-String (REQ-SYN-02). @param text Text. @return true bei einem Zahl-String. */
bool istZahlString(std::string_view text) {
    const deu::Textart art = deu::analysiere(text.data(), text.size()).art;
    return art == deu::Textart::GANZZAHL || art == deu::Textart::KOMMAZAHL;
}

/** @brief Vergleicht zwei Zahlen. @param a Zahl. @param b Zahl. @return -1, 0 oder 1. */
int vergleicheZahlen(const Konst& a, const Konst& b) {
    if (a.art == Wertart::GANZZAHL && b.art == Wertart::GANZZAHL) {
        return deu::vergleiche(a.ganz, b.ganz);
    }
    return deu::vergleiche(a.art == Wertart::GANZZAHL ? deu::alsKommazahl(a.ganz) : a.komma,
                           b.art == Wertart::GANZZAHL ? deu::alsKommazahl(b.ganz) : b.komma);
}

/** @brief Liest eine Position. @param wert Konstante. @return Zahl, wenn sie eine Ganzzahl in 64 Bit ist. */
std::optional<std::int64_t> alsIndex(const Konst& wert) {
    std::int64_t zahl = 0;
    if (wert.art != Wertart::GANZZAHL || !deu::alsMaschinenzahl(wert.ganz, zahl)) {
        return std::nullopt;
    }
    return zahl;
}

/**
 * @brief Prüft exakt dezimal, ob zwei Zahl-Literale mindestens 0,2 auseinanderliegen (REQ-SEM-03).
 * @param von Literal der Untergrenze. @param bis Literal der Obergrenze.
 * @return true, wenn bis - von >= 0,2.
 */
bool istBreitGenug(std::string_view von, std::string_view bis) {
    Dezimalzahl a = zerlege(von);
    Dezimalzahl b = zerlege(bis);
    Dezimalzahl breite{"2", -1, false};
    const long exponent = std::min({a.exponent, b.exponent, breite.exponent});
    for (Dezimalzahl* d : {&a, &b, &breite}) {
        skaliere(*d, exponent);
    }
    const std::size_t laenge = std::max({a.ziffern.size(), b.ziffern.size(), breite.ziffern.size()}) + 1;
    for (Dezimalzahl* d : {&a, &b, &breite}) {
        d->ziffern.insert(0, laenge - d->ziffern.size(), '0');
    }
    // b - a >= 0,2 ist gleichbedeutend mit b >= a + 0,2.
    std::string summe;
    bool negativ = false;
    if (!a.negativ) {
        summe = addiereBetrag(a.ziffern, breite.ziffern);
    } else if (vergleicheBetrag(a.ziffern, breite.ziffern) > 0) {
        summe = "0" + subtrahiereBetrag(a.ziffern, breite.ziffern);
        negativ = true;
    } else {
        summe = "0" + subtrahiereBetrag(breite.ziffern, a.ziffern);
    }
    const std::string rechts = "0" + b.ziffern;
    const bool bNegativ = b.negativ && rechts.find_first_not_of('0') != std::string::npos;
    if (bNegativ != negativ) {
        return negativ;
    }
    const int vergleich = vergleicheBetrag(rechts, summe);
    return negativ ? vergleich <= 0 : vergleich >= 0;
}

} // namespace deutsch::semantik
