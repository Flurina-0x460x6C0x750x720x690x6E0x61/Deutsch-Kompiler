/**
 * @file ParserFehlerTest.cpp
 * @brief Ungültige Sätze, Endpunkte, Anmerkungen und Stellen (REQ-LEX-01a bis REQ-LEX-07, REQ-SEM-07).
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

namespace {

/**
 * @brief Prüft, dass genau eine Meldung mit der Vorlage an der Stelle erscheint.
 * @param text Programmtext.
 * @param vorlage Vorlage.
 * @param zeile Erwartete Zeile.
 * @param spalte Erwartete Spalte.
 * @param testzeile Zeile des Tests.
 */
void pruefeEineMeldung(const std::string& text, std::string_view vorlage, unsigned zeile, unsigned spalte, int testzeile) {
    const auto lauf = parse(text);
    const auto& alle = lauf->sammler.alle();
    if (alle.size() != 1 || alle[0].vorlage != vorlage || !alle[0].stelle) {
        test::fehlschlag(__FILE__, testzeile, "Satz:     " + text + "\n      erwartet: nur " + std::string(vorlage) + "\n      ist:" + meldungen(*lauf));
        return;
    }
    vergleiche(text, std::to_string(zeile) + ":" + std::to_string(spalte),
               std::to_string(alle[0].stelle->zeile) + ":" + std::to_string(alle[0].stelle->spalte), __FILE__, testzeile);
}

} // namespace

#define EINE_MELDUNG(text, vorlage, zeile, spalte) pruefeEineMeldung((text), (vorlage), (zeile), (spalte), __LINE__)

TEST(Leer, Datei) {
    for (const std::string t : {"", "\n", "\n\n"}) {
        const auto lauf = parse(t);
        PRUEFE(lauf->programm.anweisungen.empty());
        PRUEFE(!lauf->programm.hatEndpunkt);
        PRUEFE_GLEICH(std::string(), meldungen(*lauf));
    }
}

TEST(Endpunkt, Synonyme) {
    for (const std::string v : {"endet hier", "ist hier zu Ende", "hört hier auf", "wird hier beendet", "stoppt hier", "endet an dieser Stelle"}) {
        const auto lauf = parse("Anna ist 5. Das Programm " + v + ".");
        PRUEFE_GLEICH(std::string("ZUWEISUNG Anna IST 5 | PROGRAMMENDE"), beschreibe(lauf->programm.anweisungen) + meldungen(*lauf));
        PRUEFE(lauf->programm.hatEndpunkt);
        SATZ("Anna ist 5 und das Programm " + v + ".", "ZUWEISUNG Anna IST 5 | PROGRAMMENDE");
    }
}

TEST(Endpunkt, TextDahinterWirdIgnoriert) {
    for (const std::string rest : {" Blabla quatsch.", "\nAnna  ist\t5", "\n\"offen", "\nAnna sagt: \"\\x\".", "\n§ ? !", " Das Programm endet hier."}) {
        const auto lauf = parse("Das Programm endet hier." + rest);
        PRUEFE_GLEICH(std::string("PROGRAMMENDE"), beschreibe(lauf->programm.anweisungen) + meldungen(*lauf));
        PRUEFE(lauf->programm.hatEndpunkt);
    }
    SATZ("Das Programm endet hier und Anna sagt 5.", "PROGRAMMENDE");
}

TEST(Endpunkt, FehltOhneMeldung) {
    const auto lauf = parse("Anna ist 5.");
    PRUEFE(!lauf->programm.hatEndpunkt);
    PRUEFE_GLEICH(std::string(), meldungen(*lauf));
}

TEST(Endpunkt, ImBlock) {
    const auto lauf = parse("Wenn Anna 5 ist, \"Das Programm endet hier. Blabla 'x  y' quatsch.\". Bus ist 7.");
    PRUEFE_GLEICH(std::string("WENN (Anna == 5){PROGRAMMENDE} | ZUWEISUNG Bus IST 7"), beschreibe(lauf->programm.anweisungen) + meldungen(*lauf));
    PRUEFE(!lauf->programm.hatEndpunkt);
}

TEST(Endpunkt, Funktionsende) {
    SATZ("Flurina merkt sich: 'Anna ist 5. Die Funktion endet hier. Blabla \"x  y\" quatsch.'. Bus ist 7.",
         "FUNKTION Flurina{ZUWEISUNG Anna IST 5 | FUNKTIONSENDE} | ZUWEISUNG Bus IST 7");
    KOERPER("Wenn Anna 5 ist, \"Die Funktion endet hier. Blabla quatsch.\". Anna ist 6.", "WENN (Anna == 5){FUNKTIONSENDE} | ZUWEISUNG Anna IST 6");
    KOERPER("Die Funktion endet hier und Blabla quatsch.", "FUNKTIONSENDE");
}

TEST(Anmerkung, ErzeugtKeineAnweisung) {
    SATZ("Anmerkung: Das ist egal. Blabla\nAnna ist 5.", "ZUWEISUNG Anna IST 5");
    SATZ("Anmerkung:\nAnna ist 5.", "ZUWEISUNG Anna IST 5");
    struct Fall { const char* auf; const char* zu; };
    for (const Fall f : {Fall{"\"", "\""}, {"'", "'"}, {"´", "´"}, {"`", "`"}, {"„", "“"}, {"»", "«"}})
        SATZ("Anmerkung: " + std::string(f.auf) + "Zeile eins\nBlabla zwei." + f.zu + ".\nAnna ist 5.", "ZUWEISUNG Anna IST 5");
}

TEST(Stelle, Saetze) {
    const std::string text = "Änne heißt \"ä\". Paula ist 2.\nDas Auto ist 3.";
    const auto lauf = parse(text);
    const auto& a = lauf->programm.anweisungen;
    VERLANGE(a.size() == 3 && a[2]->art == AnweisungsArt::ZUWEISUNG);
    STELLE(stelleVon(text, "Änne"), a[0]->stelle);
    STELLE(stelleVon(text, "Paula"), a[1]->stelle);
    STELLE(stelleVon(text, "Das Auto"), a[2]->stelle);
    const auto& z = als<Zuweisung>(*a[2]);
    VERLANGE(z.ziel.namen.size() == 1 && z.wert);
    STELLE(stelleVon(text, "Auto"), z.ziel.namen[0].stelle);
    STELLE(stelleVon(text, "3"), z.wert->stelle);
}

TEST(Stelle, InBloecken) {
    const std::string text = "Ärger ist 1. Wenn Ärger 1 ist, \"Übel ist 2. Wenn Übel 2 ist, '\n    Paula ist 3.\n    Bus heißt Ärmel.\n'.\".";
    const auto lauf = parse(text);
    const auto& a = lauf->programm.anweisungen;
    PRUEFE_GLEICH(std::string("ZUWEISUNG Ärger IST 1 | WENN (Ärger == 1){ZUWEISUNG Übel IST 2 | WENN (Übel == 2){ZUWEISUNG Paula IST 3 | "
                              "ZUWEISUNG Bus HEISST Ärmel}}"),
                  beschreibe(a) + meldungen(*lauf));
    VERLANGE(a.size() == 2 && a[1]->art == AnweisungsArt::WENN);
    const auto& aussen = als<Wenn>(*a[1]).zweige.at(0).koerper;
    VERLANGE(aussen.size() == 2 && aussen[1]->art == AnweisungsArt::WENN);
    STELLE(stelleVon(text, "Übel ist"), aussen[0]->stelle);
    STELLE(stelleVon(text, "Wenn Übel"), aussen[1]->stelle);
    const auto& innen = als<Wenn>(*aussen[1]).zweige.at(0).koerper;
    VERLANGE(innen.size() == 2 && innen[1]->art == AnweisungsArt::ZUWEISUNG);
    STELLE(stelleVon(text, "Paula"), innen[0]->stelle);
    STELLE(stelleVon(text, "Bus"), innen[1]->stelle);
    STELLE(stelleVon(text, "Ärmel"), als<Zuweisung>(*innen[1]).wert->stelle);
}

TEST(Stelle, NameImPlatzhalter) {
    const std::string text = "Anna sagt: \"Größe <Emma>\".";
    const auto lauf = parse(text);
    const auto& a = lauf->programm.anweisungen;
    VERLANGE(a.size() == 1 && a[0]->art == AnweisungsArt::AUSGABE);
    const auto& teile = als<TextAusdruck>(*als<Ausgabe>(*a[0]).inhalt).teile;
    VERLANGE(!teile.empty() && teile.back().ausdruck && teile.back().ausdruck->art == AusdrucksArt::NAME);
    STELLE(stelleVon(text, "Emma"), als<NameAusdruck>(*teile.back().ausdruck).name.stelle);
}

TEST(Stelle, FehlerImBlock) {
    EINE_MELDUNG("Wenn Anna 5 ist, \"\n  Bus ist 1.\n  paula ist 2.\n\".", FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN, 3, 3);
}

TEST(Ungueltig, Syntaxfehler) {
    for (const std::string s : {"Flurina quatscht Anna.", "Flurina berechnet den Qutienten von Anna und Emma.", "Anna sagt \"Hallo\".",
                                "Anna sagt:\"Hallo\".", "Emma berechnet das Produkt Anna und Flurina.", "Emma dividiert Anna und Flurina.",
                                "Emma berechnet die Summe zwischen Anna und Flurina aus.", "Emma addiert Anna und Flurina zusammen.",
                                "Emma subtrahiert Anna und Flurina zusammen.", "Emma multipliziert Anna und Flurina zusammen."})
        UNGUELTIG(s, FEHLER_SYNTAX);
}

TEST(Ungueltig, SyntaxfehlerInFunktionen) {
    for (const std::string s : {"Flurina subtrahiert diese zwei Zahlen.", "Flurina dividiert diese zwei Zahlen.", "Flurina addiert diese zwei Zahlen zusammen.",
                                "Flurina multipliziert diese zwei Zahlen zusammen."})
        UNGUELTIG_IM_KOERPER(s, FEHLER_SYNTAX);
}

TEST(Ungueltig, KeinSatzende) {
    for (const std::string s : {"Anna ist 5!", "Anna ist 5?"}) {
        const auto lauf = parse(s);
        PRUEFE(lauf->sammler.anzahl(FEHLER_SYNTAX) >= 1);
    }
}

TEST(Ungueltig, ZuweisungOhneWert) { UNGUELTIG("Anna ist.", FEHLER_ZUWEISUNG_OHNE_WERT); }

TEST(Ungueltig, KleinerSatzanfang) {
    EINE_MELDUNG("anna ist 5.", FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN, 1, 1);
    EINE_MELDUNG("Bus ist 1. anna ist 5.", FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN, 1, 12);
    for (const std::string s : {"das Auto ist 5.", "wenn Auto 5 ist, sagt Auto seinen Wert."}) {
        const auto lauf = parse(s);
        PRUEFE_GLEICH(1, lauf->sammler.anzahl(WARNUNG_SATZANFANG_KLEIN));
        PRUEFE(!lauf->sammler.hatFehler());
        VERLANGE(lauf->programm.anweisungen.size() == 1);
        PRUEFE(lauf->programm.anweisungen[0]->art != AnweisungsArt::FEHLER);
    }
}

TEST(Ungueltig, FehlenderPunkt) {
    const auto datei = parse("Bus ist 7. Anna ist 5");
    PRUEFE_GLEICH(1, datei->sammler.alle().size());
    PRUEFE_GLEICH(1, datei->sammler.anzahl(FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT));
    for (const std::string s : {"Wenn Anna 5 ist, \"Bus ist 7\". Rad ist 1.", "Flurina merkt sich: 'Bus ist 7'. Rad ist 1."}) {
        const auto lauf = parse(s);
        PRUEFE_GLEICH(1, lauf->sammler.alle().size());
        PRUEFE_GLEICH(1, lauf->sammler.anzahl(FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT));
        VERLANGE(!lauf->programm.anweisungen.empty());
        PRUEFE_GLEICH(std::string("ZUWEISUNG Rad IST 1"), beschreibe(*lauf->programm.anweisungen.back()));
    }
}

TEST(Ungueltig, Zeilenumbruch) {
    EINE_MELDUNG("Bus ist 1. Anna ist\n5.", FEHLER_ZEILENUMBRUCH_IM_SATZ, 1, 12);
    EINE_MELDUNG("Wenn Anna 5 ist,\n\"Bus ist 1.\".", FEHLER_ZEILENUMBRUCH_IM_SATZ, 1, 1);
    EINE_MELDUNG("Wenn Anna 5 ist, \"\n  Bus\n  ist 1.\".", FEHLER_ZEILENUMBRUCH_IM_SATZ, 2, 3);
}

TEST(Ungueltig, Leerraum) {
    EINE_MELDUNG("Anna  ist 5.", FEHLER_ZU_VIELE_LEERZEICHEN, 1, 6);
    EINE_MELDUNG("Anna ist 5.   Bus ist 1.", FEHLER_ZU_VIELE_LEERZEICHEN, 1, 13);
    EINE_MELDUNG("Anna\tist 5.", FEHLER_TABULATOR, 1, 5);
    EINE_MELDUNG("Anna ist 5.\tBus ist 1.", FEHLER_TABULATOR, 1, 12);
    EINE_MELDUNG("Anna \tist 5.", FEHLER_TABULATOR, 1, 6);
    EINE_MELDUNG("Anna  \tist 5.", FEHLER_ZU_VIELE_LEERZEICHEN, 1, 6);
    EINE_MELDUNG("Wenn Anna 5 ist, \"\n  Bus  ist 1.\".", FEHLER_ZU_VIELE_LEERZEICHEN, 2, 7);
    SATZ("Anna ist 5.  \t\nBus ist 1. ", "ZUWEISUNG Anna IST 5 | ZUWEISUNG Bus IST 1");
}

TEST(Ungueltig, EscapeSequenz) {
    const auto lauf = parse("Anna sagt: \"a\\xb\". Bus ist 7.");
    PRUEFE_GLEICH(1, lauf->sammler.alle().size());
    PRUEFE_GLEICH(1, lauf->sammler.anzahl(FEHLER_UNBEKANNTE_ESCAPE_SEQUENZ));
    VERLANGE(!lauf->programm.anweisungen.empty());
    PRUEFE_GLEICH(std::string("ZUWEISUNG Bus IST 7"), beschreibe(*lauf->programm.anweisungen.back()));
}

TEST(Ungueltig, OffenesAnfuehrungszeichen) {
    EINE_MELDUNG("Bus ist 1. Anna sagt: \"Hallo.", FEHLER_ANFUEHRUNGSZEICHEN_NICHT_GESCHLOSSEN, 1, 23);
    EINE_MELDUNG("Wenn Anna 5 ist, »Bus ist 1.", FEHLER_ANFUEHRUNGSZEICHEN_NICHT_GESCHLOSSEN, 1, 18);
}

TEST(Ungueltig, OffeneKlammer) {
    const auto lauf = parse("Wenn (Anna 5 ist oder Bus 6 ist, \"\". Rad ist 1.");
    PRUEFE(lauf->sammler.anzahl(FEHLER_KLAMMER_NICHT_GESCHLOSSEN) == 1);
    VERLANGE(!lauf->programm.anweisungen.empty());
    PRUEFE_GLEICH(std::string("ZUWEISUNG Rad IST 1"), beschreibe(*lauf->programm.anweisungen.back()));
}

TEST(Ungueltig, InversionAmBlockanfang) {
    const auto lauf = parse("Wenn Anna 5 ist, \"sagt Anna ihren Wert.\".");
    PRUEFE(lauf->sammler.hatFehler());
}

TEST(Fortsetzung, JederFehlerWirdGemeldet) {
    const auto lauf = parse("Anna quatscht Bus.\nAnna ist 5.\nEmma dividiert Anna und Bus.\nBus ist 7.");
    PRUEFE_GLEICH(std::string("FEHLER | ZUWEISUNG Anna IST 5 | FEHLER | ZUWEISUNG Bus IST 7"), beschreibe(lauf->programm.anweisungen));
    const auto& alle = lauf->sammler.alle();
    VERLANGE(alle.size() == 2 && alle[0].stelle && alle[1].stelle);
    PRUEFE_GLEICH(1, alle[0].stelle->zeile);
    PRUEFE_GLEICH(3, alle[1].stelle->zeile);
}

TEST(Fortsetzung, ImBlock) {
    const auto lauf = parse("Wenn Anna 5 ist, \"Anna quatscht Bus. Bus ist 7.\". Rad ist 1.");
    PRUEFE_GLEICH(std::string("WENN (Anna == 5){FEHLER | ZUWEISUNG Bus IST 7} | ZUWEISUNG Rad IST 1"), beschreibe(lauf->programm.anweisungen));
    PRUEFE_GLEICH(1, lauf->sammler.alle().size());
}
