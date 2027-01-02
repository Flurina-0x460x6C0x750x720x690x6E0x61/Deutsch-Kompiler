/**
 * @file Rechnung.cpp
 * @brief Umsetzung der Rechen- und Umwandlungsregeln (REQ-SYN-02, REQ-SYN-14).
 *
 * Freistehend wie Zahl.cpp. Annahmen zu Fällen, die REQ-SYN-14 nicht nennt,
 * stehen an der jeweiligen Stelle.
 */
#include "deutsch_laufzeit/Rechnung.hpp"

namespace deu {
namespace {

/** @brief Operand, dessen Text schon in eine Zahl umgewandelt ist. */
struct Operand {
    Wert zahl;                                       ///< GANZZAHL oder KOMMAZAHL.
    Textumwandlung umwandlung = Textumwandlung::KEINE;
    bool istZahlString = false;
    const char* text = nullptr;                      ///< Ursprünglicher Text, nur bei Zahl-Strings.
    std::size_t laenge = 0;
    std::size_t vorne = 0;                           ///< Führender Leerraum eines Zahl-Strings.
    std::size_t hinten = 0;                          ///< Nachstehender Leerraum eines Zahl-Strings.
};

/** @brief Zeichenfolge, die mehrmals hintereinander geschrieben wird. */
struct Abschnitt {
    const char* text = nullptr;
    std::size_t laenge = 0;
    std::size_t anzahl = 1;
};

/** @brief Größte verlangte Speichermenge; größere Texte kann kein Speichergeber liefern. */
constexpr std::size_t SPEICHER_MAX = SIZE_MAX / 2;

/** @brief Erzeugt einen Ganzzahlwert. @param a Zahl. @return Wert. */
Wert ausGanz(const Ganzzahl& a) {
    Wert w;
    w.art = Wertart::GANZZAHL;
    w.ganz = a;
    return w;
}

/** @brief Erzeugt einen Kommazahlwert. @param a Zahl. @return Wert. */
Wert ausKomma(const Kommazahl& a) {
    Wert w;
    w.art = Wertart::KOMMAZAHL;
    w.komma = a;
    return w;
}

/** @brief Erzeugt einen Textwert. @param text Bytes. @param laenge Anzahl. @return Wert. */
Wert ausText(const char* text, std::size_t laenge) {
    Wert w;
    w.art = Wertart::TEXT;
    w.text = text;
    w.laenge = laenge;
    return w;
}

/** @brief Liefert eine Zahl als Kommazahl. @param zahl GANZZAHL oder KOMMAZAHL. @return Kommazahl. */
Kommazahl kommaVon(const Wert& zahl) {
    return zahl.art == Wertart::KOMMAZAHL ? zahl.komma : alsKommazahl(zahl.ganz);
}

/**
 * @brief Addiert die Länge eines Abschnitts und begrenzt auf SPEICHER_MAX.
 * @param summe Bisherige Länge. @param a Abschnitt.
 * @return Neue Länge, höchstens SPEICHER_MAX.
 */
std::size_t mitLaenge(std::size_t summe, const Abschnitt& a) {
    if (a.laenge != 0 && a.anzahl > (SPEICHER_MAX - summe) / a.laenge) {
        return SPEICHER_MAX;
    }
    return summe + a.laenge * a.anzahl;
}

/**
 * @brief Fügt Abschnitte zu einem neuen Text zusammen.
 * @param teile Abschnitte. @param anzahl Anzahl der Abschnitte. @param speicher Speichergeber.
 * @return Textwert. Der Speichergeber wird nur bei einem nicht leeren Text gerufen.
 */
Wert fuegeZusammen(const Abschnitt* teile, std::size_t anzahl, Speichergeber speicher) {
    std::size_t laenge = 0;
    for (std::size_t i = 0; i < anzahl; ++i) {
        laenge = mitLaenge(laenge, teile[i]);
    }
    if (laenge == 0) {
        return ausText("", 0);
    }
    char* const ziel = speicher.hole(speicher.kontext, laenge);
    char* p = ziel;
    for (std::size_t i = 0; i < anzahl; ++i) {
        for (std::size_t n = teile[i].laenge != 0 ? teile[i].anzahl : 0; n > 0; --n) {
            for (std::size_t k = 0; k < teile[i].laenge; ++k) {
                *p++ = teile[i].text[k];
            }
        }
    }
    return ausText(ziel, laenge);
}

/**
 * @brief Schreibt eine Zahl und setzt Abschnitte davor und dahinter.
 * @tparam N Größe des Zwischenpuffers, ausreichend für die Zahl.
 * @param zahl GANZZAHL oder KOMMAZAHL.
 * @param vorne Zwei Abschnitte davor. @param hinten Zwei Abschnitte dahinter.
 * @param speicher Speichergeber.
 * @return Textwert.
 */
template <std::size_t N>
__attribute__((noinline)) Wert schreibeMit(const Wert& zahl, const Abschnitt (&vorne)[2], const Abschnitt (&hinten)[2],
                                           Speichergeber speicher) {
    char puffer[N];
    const std::size_t laenge =
        zahl.art == Wertart::GANZZAHL ? schreibe(puffer, zahl.ganz) : schreibe(puffer, zahl.komma);
    const Abschnitt teile[5] = {vorne[0], vorne[1], Abschnitt{puffer, laenge, 1}, hinten[0], hinten[1]};
    return fuegeZusammen(teile, 5, speicher);
}

/**
 * @brief Wandelt eine Zahl in einen Text um, auf Wunsch mit Leerraum.
 * @param zahl GANZZAHL oder KOMMAZAHL.
 * @param vorne Zwei Abschnitte davor. @param hinten Zwei Abschnitte dahinter.
 * @param speicher Speichergeber.
 * @return Textwert.
 */
Wert zahlAlsText(const Wert& zahl, const Abschnitt (&vorne)[2], const Abschnitt (&hinten)[2], Speichergeber speicher) {
    // Übliche Beträge (2^-1000 bis 2^1000) brauchen keinen großen Puffer.
    const std::uint64_t exponent = (zahl.komma.w[3] << 1) >> 45;
    if (zahl.art == Wertart::GANZZAHL || exponent == 0 || (exponent > 261143 && exponent < 263143)) {
        return schreibeMit<512>(zahl, vorne, hinten, speicher);
    }
    return schreibeMit<KOMMAZAHL_TEXT_MAX>(zahl, vorne, hinten, speicher);
}

/** @brief Ordnet den Fehler einer Zahlenrechnung zu. @param status Status. @param art Art der Rechnung. @return Fehler. */
Rechenfehler fehlerAus(Zahlstatus status, Wertart art) {
    switch (status) {
    case Zahlstatus::OK:
        return Rechenfehler::KEINER;
    case Zahlstatus::DIVISION_DURCH_NULL:
        return Rechenfehler::DIVISION_DURCH_NULL;
    case Zahlstatus::AUSSERHALB:
        break;
    }
    return art == Wertart::GANZZAHL ? Rechenfehler::GANZZAHL_AUSSERHALB : Rechenfehler::KOMMAZAHL_AUSSERHALB;
}

/**
 * @brief Wandelt einen Text in die Zahl seiner natürlichen Art um.
 * @param ziel Ergebnis. @param w Wert der Art TEXT.
 * @return Fehler, wenn die Zahl außerhalb des Wertebereichs liegt.
 */
Rechenfehler liesText(Operand& ziel, const Wert& w) {
    const Textanalyse analyse = analysiere(w.text, w.laenge);
    Zahlstatus status = Zahlstatus::OK;
    ziel.umwandlung = Textumwandlung::ALS_ZAHL;
    ziel.zahl = ausGanz(Ganzzahl{});
    switch (analyse.art) {
    case Textart::TEXT:
        ziel.umwandlung = Textumwandlung::BYTE_SUMME;
        ziel.zahl.ganz = byteSumme(w.text, w.laenge);
        return Rechenfehler::KEINER;
    case Textart::NUR_LEERRAUM:
        return Rechenfehler::KEINER;
    case Textart::GANZZAHL:
        status = liesGanzzahl(ziel.zahl.ganz, w.text, w.laenge);
        break;
    case Textart::KOMMAZAHL:
        ziel.zahl.art = Wertart::KOMMAZAHL;
        status = liesKommazahl(ziel.zahl.komma, w.text, w.laenge);
        break;
    }
    ziel.istZahlString = true;
    ziel.text = w.text;
    ziel.laenge = w.laenge;
    ziel.vorne = analyse.vorne;
    ziel.hinten = analyse.hinten;
    return fehlerAus(status, ziel.zahl.art);
}

/** @brief Bereitet einen Operanden vor. @param ziel Ergebnis. @param w Beliebiger Wert. @return Fehler wie bei liesText. */
Rechenfehler liesOperand(Operand& ziel, const Wert& w) {
    if (w.art == Wertart::TEXT) {
        return liesText(ziel, w);
    }
    ziel.zahl = w;
    return Rechenfehler::KEINER;
}

/** @brief Prüft, ob ein Wert ein Text, aber kein Zahl-String ist. @param w Wert. @return true auch bei "" und reinem Leerraum. */
bool istReinerText(const Wert& w) {
    if (w.art != Wertart::TEXT) {
        return false;
    }
    const Textart art = analysiere(w.text, w.laenge).art;
    return art == Textart::TEXT || art == Textart::NUR_LEERRAUM;
}

/** @brief Prüft, ob ein Zahl-String Leerraum am Rand hat. @param w Wert der Art TEXT. @return true bei einem Zahl-String mit Leerraum. */
bool istZahlStringMitLeerraum(const Wert& w) {
    const Textanalyse a = analysiere(w.text, w.laenge);
    return a.vorne + a.hinten > 0 && a.art != Textart::NUR_LEERRAUM;
}

/**
 * @brief Verrechnet zwei Zahlen.
 * @param ziel Ergebnis. @param art Operation. @param a Links. @param b Rechts.
 * @return Fehler. Zwei Ganzzahlen ergeben außer beim Quotienten eine Ganzzahl.
 */
Rechenfehler rechneZahlen(Wert& ziel, Rechenart art, const Wert& a, const Wert& b) {
    Zahlstatus status = Zahlstatus::OK;
    if (art != Rechenart::QUOTIENT && a.art == Wertart::GANZZAHL && b.art == Wertart::GANZZAHL) {
        ziel = ausGanz(Ganzzahl{});
        if (art == Rechenart::SUMME) {
            status = addiere(ziel.ganz, a.ganz, b.ganz);
        } else if (art == Rechenart::DIFFERENZ) {
            status = subtrahiere(ziel.ganz, a.ganz, b.ganz);
        } else {
            status = multipliziere(ziel.ganz, a.ganz, b.ganz);
        }
        return fehlerAus(status, Wertart::GANZZAHL);
    }
    const Kommazahl x = kommaVon(a);
    const Kommazahl y = kommaVon(b);
    ziel = ausKomma(Kommazahl{});
    switch (art) {
    case Rechenart::SUMME:
        status = addiere(ziel.komma, x, y);
        break;
    case Rechenart::DIFFERENZ:
        status = subtrahiere(ziel.komma, x, y);
        break;
    case Rechenart::PRODUKT:
        status = multipliziere(ziel.komma, x, y);
        break;
    case Rechenart::QUOTIENT:
        status = dividiere(ziel.komma, x, y);
        break;
    }
    return fehlerAus(status, Wertart::KOMMAZAHL);
}

/**
 * @brief Rundet eine Zahl zu einer Anzahl von Wiederholungen.
 * @param ziel Ergebnis. @param zahl GANZZAHL oder KOMMAZAHL.
 * @return Fehler, wenn die gerundete Zahl außerhalb des Wertebereichs der Ganzzahlen liegt.
 */
Rechenfehler alsAnzahl(Ganzzahl& ziel, const Wert& zahl) {
    if (zahl.art == Wertart::GANZZAHL) {
        ziel = zahl.ganz;
        return Rechenfehler::KEINER;
    }
    return fehlerAus(rundeZurGeraden(ziel, zahl.komma), Wertart::GANZZAHL);
}

/** @brief Wandelt eine Anzahl für Abschnitte um. @param n Anzahl. @return Anzahl, 0 bei negativen, SPEICHER_MAX bei zu großen. */
std::size_t begrenzt(const Ganzzahl& n) {
    std::int64_t klein = 0;
    if (vergleiche(n, Ganzzahl{}) <= 0) {
        return 0;
    }
    return alsMaschinenzahl(n, klein) ? static_cast<std::size_t>(klein) : SPEICHER_MAX;
}

/**
 * @brief Wiederholt einen Text, der kein Zahl-String ist (REQ-SYN-14, Multiplikation).
 * @param e Ergebnis; die Umwandlung der Anzahl ist schon eingetragen.
 * @param text Zu wiederholender Text. @param anzahl Anzahl als Zahl. @param speicher Speichergeber.
 */
void wiederhole(Rechenergebnis& e, const Wert& text, const Wert& anzahl, Speichergeber speicher) {
    e.textWiederholt = true;
    // Das Vorzeichen zählt vor dem Runden: Auch -0,3 mal ist weniger als null mal (REQ-SYN-14); -0,0 ist 0.
    const bool negativ = anzahl.art == Wertart::KOMMAZAHL ? vergleiche(anzahl.komma, Kommazahl{}) < 0
                                                          : vergleiche(anzahl.ganz, Ganzzahl{}) < 0;
    Ganzzahl n{};
    e.fehler = alsAnzahl(n, anzahl);
    if (e.fehler != Rechenfehler::KEINER) {
        e.fehler = negativ ? Rechenfehler::NEGATIVE_WIEDERHOLUNG : e.fehler;
        return;
    }
    if (anzahl.art == Wertart::KOMMAZAHL) {
        e.wiederholungGerundet = true;
        e.anzahlVorher = anzahl.komma;
        e.anzahlNachher = n;
    }
    if (negativ) {
        e.fehler = Rechenfehler::NEGATIVE_WIEDERHOLUNG;
        return;
    }
    const Abschnitt teil{text.text, text.laenge, begrenzt(n)};
    e.wert = fuegeZusammen(&teil, 1, speicher);
}

/** @brief Liefert den führenden Leerraum eines Zahl-Strings. @param o Operand. @return Abschnitt, leer bei Zahlen. */
Abschnitt leerraumVorne(const Operand& o) {
    return Abschnitt{o.text, o.vorne, 1};
}

/** @brief Liefert den nachstehenden Leerraum eines Zahl-Strings. @param o Operand. @return Abschnitt, leer bei Zahlen. */
Abschnitt leerraumHinten(const Operand& o) {
    return Abschnitt{o.hinten != 0 ? o.text + (o.laenge - o.hinten) : nullptr, o.hinten, 1};
}

/**
 * @brief Zählt die Bytes des Leerraums eines Zahl-Strings zu seiner Zahl (REQ-SYN-14, zwei Zahl-Strings multiplizieren).
 * @param o Operand mit Leerraum; seine Zahl wird ersetzt.
 * @return Fehler bei einem Überlauf.
 */
Rechenfehler zaehleLeerraumMit(Operand& o) {
    const Abschnitt vorne = leerraumVorne(o);
    const Abschnitt hinten = leerraumHinten(o);
    Ganzzahl bytes = byteSumme(vorne.text, vorne.laenge);
    bytes.w[0] += byteSumme(hinten.text, hinten.laenge).w[0];
    const Wert alt = o.zahl;
    return rechneZahlen(o.zahl, Rechenart::SUMME, alt, ausGanz(bytes));
}

/**
 * @brief Bestimmt den Leerraum eines Textergebnisses (REQ-SYN-14, „Leerraum von Zahl-Strings“).
 *
 * Annahmen: Ein Text, der kein Zahl-String ist, zählt hier wie eine Zahl.
 * Beim Addieren steht auf jeder Seite zuerst der Leerraum des linken Operanden.
 * @param art Operation. @param a Links. @param b Rechts; mindestens einer ist ein Zahl-String.
 * @param vorne Abschnitte vor der Zahl. @param hinten Abschnitte hinter der Zahl.
 * @return Fehler, wenn die Anzahl der Wiederholungen außerhalb des Wertebereichs liegt.
 */
Rechenfehler bestimmeLeerraum(Rechenart art, const Operand& a, const Operand& b, Abschnitt (&vorne)[2],
                              Abschnitt (&hinten)[2]) {
    const bool zwei = a.istZahlString && b.istZahlString;
    const Operand& traeger = a.istZahlString ? a : b;
    vorne[0] = leerraumVorne(traeger);
    hinten[0] = leerraumHinten(traeger);
    switch (art) {
    case Rechenart::SUMME:
        if (zwei) {
            vorne[1] = leerraumVorne(b);
            hinten[1] = leerraumHinten(b);
        }
        break;
    case Rechenart::DIFFERENZ:
        if (zwei) {   // Es entfallen die Zeichen, die der Zahl am nächsten stehen.
            vorne[0].laenge = a.vorne > b.vorne ? a.vorne - b.vorne : 0;
            const std::size_t weg = a.hinten < b.hinten ? a.hinten : b.hinten;
            hinten[0].laenge = a.hinten - weg;
            if (hinten[0].laenge != 0) {
                hinten[0].text += weg;
            }
        }
        break;
    case Rechenart::PRODUKT: {
        if (vorne[0].laenge + hinten[0].laenge == 0) {
            break;
        }
        // Annahme: Eine Kommazahl wird für den Leerraum wie bei Texten gerundet, ohne eigene
        // Warnung, da die Zahl selbst ungerundet verrechnet wird. Bei einer negativen Zahl bleibt
        // kein Leerraum; das ist kein Fehler, da das Ergebnis eine gültige Zahl ist.
        Ganzzahl n{};
        const Rechenfehler fehler = alsAnzahl(n, a.istZahlString ? b.zahl : a.zahl);
        if (fehler != Rechenfehler::KEINER) {
            return fehler;
        }
        vorne[0].anzahl = begrenzt(n);
        hinten[0].anzahl = vorne[0].anzahl;
        break;
    }
    case Rechenart::QUOTIENT:
        break;
    }
    return Rechenfehler::KEINER;
}

} // namespace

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
Rechenergebnis rechne(Rechenart art, const Wert& links, const Wert& rechts, Zielart ziel, Speichergeber speicher) {
    Rechenergebnis e;
    const bool zweiTexte = links.art == Wertart::TEXT && rechts.art == Wertart::TEXT;
    if (art == Rechenart::SUMME && zweiTexte) {
        const bool rechnen = !istReinerText(links) && !istReinerText(rechts) &&
                             (istZahlStringMitLeerraum(links) || istZahlStringMitLeerraum(rechts));
        if (!rechnen) {
            const Abschnitt teile[2] = {{links.text, links.laenge, 1}, {rechts.text, rechts.laenge, 1}};
            e.wert = fuegeZusammen(teile, 2, speicher);
            return e;
        }
    }
    const bool rechtsWiederholt = art == Rechenart::PRODUKT && istReinerText(rechts);
    const bool linksWiederholt = art == Rechenart::PRODUKT && !rechtsWiederholt && istReinerText(links);

    Operand a;
    Operand b;
    if (!linksWiederholt) {
        e.fehler = liesOperand(a, links);
        e.links = a.umwandlung;
    }
    if (!rechtsWiederholt && e.fehler == Rechenfehler::KEINER) {
        e.fehler = liesOperand(b, rechts);
        e.rechts = b.umwandlung;
    }
    if (e.fehler != Rechenfehler::KEINER) {
        return e;
    }
    if (linksWiederholt || rechtsWiederholt) {
        // Annahme: Leerraum eines Zahl-Strings, der die Anzahl angibt, zählt nicht mit.
        e.textIstRechts = rechtsWiederholt;
        wiederhole(e, rechtsWiederholt ? rechts : links, rechtsWiederholt ? a.zahl : b.zahl, speicher);
        return e;
    }

    const bool mitLeerraum = ziel == Zielart::TEXT && a.vorne + a.hinten + b.vorne + b.hinten > 0;
    if (mitLeerraum && art == Rechenart::PRODUKT && a.istZahlString && b.vorne + b.hinten > 0) {
        e.fehler = zaehleLeerraumMit(b);
        if (e.fehler != Rechenfehler::KEINER) {
            return e;
        }
    }
    e.fehler = rechneZahlen(e.wert, art, a.zahl, b.zahl);
    if (e.fehler != Rechenfehler::KEINER || !mitLeerraum) {
        return e;
    }
    Abschnitt vorne[2];
    Abschnitt hinten[2];
    e.fehler = bestimmeLeerraum(art, a, b, vorne, hinten);
    if (e.fehler != Rechenfehler::KEINER) {
        return e;
    }
    const auto bytes = [](const Abschnitt(&s)[2]) { return mitLaenge(mitLaenge(0, s[0]), s[1]); };
    if (bytes(vorne) != 0 || bytes(hinten) != 0) {
        const Wert zahl = e.wert;
        e.wert = zahlAlsText(zahl, vorne, hinten, speicher);
    }
    return e;
}

/**
 * @brief Wandelt einen Wert nach REQ-SYN-02 in eine andere Art um.
 *
 * Bei Zahl-Strings richtet sich der Wertebereich nach dem Ziel: "1e99" ergibt als KOMMAZAHL 1e99 (text ALS_ZAHL,
 * nicht gerundet), als GANZZAHL den Fehler GANZZAHL_AUSSERHALB. "2,5" ergibt als GANZZAHL 2 mit text ALS_ZAHL und
 * gerundet, also zwei Warnungsanlässen. text und gerundet sind auch bei einem Fehler gesetzt.
 * @param wert Ausgangswert. @param ziel Gewünschte Art. @param speicher Speicher für Textergebnisse.
 * @return Umgewandelter Wert und Warnungsanlässe; bei gleicher Art unverändert und ohne Anlass.
 */
Umwandlungsergebnis wandleUm(const Wert& wert, Wertart ziel, Speichergeber speicher) {
    Umwandlungsergebnis e;
    e.wert = wert;
    if (wert.art == ziel) {
        return e;
    }
    if (ziel == Wertart::TEXT) {
        const Abschnitt nichts[2] = {};
        e.wert = zahlAlsText(wert, nichts, nichts, speicher);
        return e;
    }
    if (wert.art == Wertart::TEXT) {
        const Textart art = analysiere(wert.text, wert.laenge).art;
        if (ziel == Wertart::KOMMAZAHL && (art == Textart::GANZZAHL || art == Textart::KOMMAZAHL)) {
            // Direkt gelesen: Der Wertebereich richtet sich nach dem Ziel ("1e80" ist gültig, REQ-SYN-01).
            e.text = Textumwandlung::ALS_ZAHL;
            e.wert = ausKomma(Kommazahl{});
            e.fehler = fehlerAus(liesKommazahl(e.wert.komma, wert.text, wert.laenge), Wertart::KOMMAZAHL);
            return e;
        }
        e = alsZahl(wert, speicher);
        if (e.fehler != Rechenfehler::KEINER || e.wert.art == ziel) {
            return e;
        }
    }
    if (ziel == Wertart::KOMMAZAHL) {
        e.wert = ausKomma(alsKommazahl(e.wert.ganz));
        return e;
    }
    e.gerundet = true;
    e.vorher = e.wert.komma;
    e.wert = ausGanz(Ganzzahl{});
    e.fehler = fehlerAus(rundeZurGeraden(e.wert.ganz, e.vorher), Wertart::GANZZAHL);
    return e;
}

/**
 * @brief Liefert die natürliche Zahl eines Texts: GANZZAHL oder KOMMAZAHL (REQ-SYN-02).
 * @param text Wert der Art TEXT. @param speicher Wird nur durchgereicht.
 * @return Zahl-Strings in ihrem Typ, Leerraum als 0, sonst die Byte-Summe als GANZZAHL.
 */
Umwandlungsergebnis alsZahl(const Wert& text, Speichergeber /*speicher*/) {
    Umwandlungsergebnis e;
    Operand o;
    e.fehler = liesText(o, text);
    e.wert = o.zahl;
    e.text = o.umwandlung;
    return e;
}

} // namespace deu
