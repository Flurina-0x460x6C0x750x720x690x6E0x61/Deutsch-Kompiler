/**
 * @file ParserFunktionenTest.cpp
 * @brief Funktionen, Parameter, Rückgaben, Aufrufe und Module (EBNF Abschnitt 6).
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

TEST(Funktion, DefinitionSynonyme) {
    for (const std::string v : {"merkt sich folgende Schritte:", "merkt sich:", "lernt folgende Schritte:", "speichert folgende Schritte:",
                                "behält folgende Schritte im Kopf:", "kennt folgende Schritte:"}) {
        SATZ("Anna " + v + " 'Anna ist 1.\nBus ist 2.'.", "FUNKTION Anna{ZUWEISUNG Anna IST 1 | ZUWEISUNG Bus IST 2}");
        SATZ("Anna " + v + " ''.", "FUNKTION Anna{}");
    }
}

TEST(Funktion, BloeckeUndTexteImKoerper) {
    KOERPER("Wenn Anna 5 ist, \"Anna sagt: „ja“.\", sonst »Anna sagt: `nein`.«. Flurina gibt Anna zurück.",
            "WENN (Anna == 5){AUSGABE Anna NORMAL \"ja\"} -{AUSGABE Anna NORMAL \"nein\"} | RUECKGABE Anna");
}

TEST(Funktion, ParameterArtenUndAnzahl) {
    struct Fall { const char* phrase; const char* soll; };
    for (const Fall f : {Fall{"zwei Zahlen", "ZAHL: ZAHL:"}, {"2 Zahlen", "ZAHL: ZAHL:"}, {"eine Zahl", "ZAHL:"}, {"einen Text", "TEXT:"},
                         {"drei Texte", "TEXT: TEXT: TEXT:"}, {"eine Variable", "VARIABLE:"}, {"zwei Variablen", "VARIABLE: VARIABLE:"},
                         {"zwei Parameter", "VARIABLE: VARIABLE:"}}) {
        KOERPER("Flurina nimmt " + std::string(f.phrase) + ".", "PARAMETER " + std::string(f.soll));
        KOERPER("Flurina übernimmt " + std::string(f.phrase) + ".", "PARAMETER " + std::string(f.soll));
        KOERPER("Flurina nimmt " + std::string(f.phrase) + " entgegen.", "PARAMETER " + std::string(f.soll));
    }
}

TEST(Funktion, ParameterNamen) {
    KOERPER("Flurina nimmt zwei Zahlen, wobei die erste Zahl \"Emma\" und die zweite Zahl \"Gelgia\" heißen.", "PARAMETER ZAHL:Emma ZAHL:Gelgia");
    KOERPER("Flurina übernimmt vier Texte, wobei der erste \"Paul\" und der dritte \"Anna\" heißen.", "PARAMETER TEXT:Paul TEXT: TEXT:Anna TEXT:");
    KOERPER("Flurina übernimmt einen Text, welcher \"Anna\" heißt.", "PARAMETER TEXT:Anna");
    KOERPER("Flurina nimmt eine Zahl, welche \"Anna\" heißt.", "PARAMETER ZAHL:Anna");
    KOERPER("Flurina übernimmt eine Zahl, wobei diese \"Anna\" heißt.", "PARAMETER ZAHL:Anna");
    KOERPER("Flurina nimmt zwei Zahlen, wobei die erste \"Anna\" heißt, und die zweite \"Emma\" heißt.", "PARAMETER ZAHL:Anna ZAHL:Emma");
}

TEST(Funktion, ParameterEigenschaften) {
    KOERPER("Flurina nimmt eine Variable, wobei diese \"Anna\" heißt und eine Referenz ist.", "PARAMETER VARIABLE:Anna&");
    KOERPER("Flurina nimmt eine Variable, wobei diese eine Gleitkommazahl ist.", "PARAMETER GLEITKOMMAZAHL:");
    KOERPER("Flurina nimmt eine Variable, wobei diese eine Person ist.", "PARAMETER STRUKTUR(Person):");
    KOERPER("Flurina nimmt eine Variable, wobei diese eine Mathe.Person ist.", "PARAMETER STRUKTUR(Mathe.Person):");
    KOERPER("Flurina nimmt drei Variablen, wobei die erste \"Anna\" heißt und eine Zahl ist, und die zweite ein Text ist.",
            "PARAMETER ZAHL:Anna TEXT: VARIABLE:");
}

TEST(Funktion, ParameterStelleImmerGesetzt) {
    const std::string text = "Flurina merkt sich: '\nFlurina nimmt zwei Zahlen, wobei die zweite \"Emma\" heißt.\n'.";
    const auto lauf = parse(text);
    PRUEFE_GLEICH(std::string("FUNKTION Flurina{PARAMETER ZAHL: ZAHL:Emma}"), beschreibe(lauf->programm.anweisungen) + meldungen(*lauf));
    VERLANGE(lauf->programm.anweisungen.size() == 1 && lauf->programm.anweisungen[0]->art == AnweisungsArt::FUNKTIONSDEFINITION);
    const auto& koerper = als<Funktionsdefinition>(*lauf->programm.anweisungen[0]).koerper;
    VERLANGE(koerper.size() == 1 && koerper[0]->art == AnweisungsArt::PARAMETER_DEKLARATION);
    for (const auto& p : als<ParameterDeklaration>(*koerper[0]).parameter) PRUEFE_GLEICH(2, p.name.stelle.zeile);
}

TEST(Funktion, Rueckgabe) {
    struct Fall { const char* wert; const char* soll; };
    for (const Fall f : {Fall{"das Ergebnis", "ERGEBNIS"}, {"das Produkt", "ERGEBNIS(*)"}, {"die Summe", "ERGEBNIS(+)"},
                         {"die Differenz", "ERGEBNIS(-)"}, {"den Quotienten", "ERGEBNIS(/)"}, {"Anna", "Anna"}, {"5", "5"}, {"\"a\"", "\"a\""}}) {
        for (const std::string v : {"gibt", "liefert", "reicht", "meldet"})
            KOERPER("Flurina " + v + " " + f.wert + " zurück.", "RUECKGABE " + std::string(f.soll));
    }
}

TEST(Funktion, EndeSynonyme) {
    for (const std::string v : {"endet hier", "ist hier zu Ende", "hört hier auf", "wird hier beendet", "stoppt hier", "endet an dieser Stelle"}) {
        KOERPER("Anna ist 5. Die Funktion " + v + ".", "ZUWEISUNG Anna IST 5 | FUNKTIONSENDE");
        KOERPER("Anna ist 5 und die Funktion " + v + ".", "ZUWEISUNG Anna IST 5 | FUNKTIONSENDE");
    }
}

TEST(Aufruf, MitArgumenten) {
    for (const std::string v : {"gegeben", "übergeben", "gereicht", "überreicht", "geliefert", "zugespielt", "mitgegeben"})
        SATZ("Flurina werden die Zahlen 2 und 3 " + v + ".", "AUFRUF Flurina [2; 3]");
    SATZ("Rad wird die Zahl 2 gegeben.", "AUFRUF Rad [2]");
    SATZ("Seilbahn werden die Texte \"a\" und \"b\" gegeben.", "AUFRUF Seilbahn [\"a\"; \"b\"]");
    SATZ("Flurina werden 2, Anna und <Bus + 1> gegeben.", "AUFRUF Flurina [2; Anna; (Bus + 1)]");
    SATZ("Mathe.Flurina werden die Zahlen 2 und 3 gegeben.", "AUFRUF Mathe.Flurina [2; 3]");
    SATZ("Zug werden 2 für Zug.Bus und 3 gegeben.", "AUFRUF Zug [2 fuer=Zug.Bus; 3]");
    SATZ("Rad wird \"<Emma>\" gegeben.", "AUFRUF Rad [\"{Emma}\"]");
}

TEST(Aufruf, MitErgebnisUndArgumenten) {
    SATZ("Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl, welches Flurina zurückgibt.",
         "AUFRUF Flurina [2; 3] ziel=Paul nomen=Zahl von=Paul welches=Flurina");
    SATZ("Emma übergibt Mathe.Flurina die Zahlen 2 und 3 und merkt sich das Ergebnis, welches Mathe.Flurina zurückgibt.",
         "AUFRUF Mathe.Flurina [2; 3] ziel=Emma nomen=Ergebnis von=Emma welches=Mathe.Flurina");
}

TEST(Aufruf, Uebergabe) {
    SATZ("Emma übergibt Flurina \"Emma\".", "AUFRUF Flurina [\"Emma\"] uebergabe von=Emma");
    SATZ("Emma übergibt Flurina \"<Emma>\".", "AUFRUF Flurina [\"{Emma}\"] uebergabe von=Emma");
    SATZ("Emma übergibt Flurina <Emma>.", "AUFRUF Flurina [<Emma>] uebergabe von=Emma");
    SATZ("Emma übergibt Mathe.Flurina 5.", "AUFRUF Mathe.Flurina [5] uebergabe von=Emma");
}

TEST(Aufruf, OhneErgebnis) {
    for (const std::string v : {"wird ausgeführt", "läuft ab", "startet", "wird gestartet", "wird angestoßen", "wird durchgeführt"}) {
        SATZ("Flurina " + v + ".", "AUFRUF Flurina []");
        SATZ("Mathe.Flurina " + v + ".", "AUFRUF Mathe.Flurina []");
    }
}

TEST(Aufruf, MitErgebnisOhneArgumente) {
    // Ob nomen hier "Ergebnis" oder leer ist, legt die Dokumentation nicht fest.
    for (const std::string satz : {"Flurina wird von Anna ausgeführt und merkt sich das Ergebnis.", "Anna führt Flurina aus und speichert das Ergebnis ab.",
                                   "Flurina wird für Anna ausgeführt und erinnert sich an das Ergebnis.",
                                   "Anna lässt Flurina laufen und merkt sich das Ergebnis.", "Anna startet Flurina und merkt sich das Ergebnis.",
                                   "Flurina liefert an Anna."}) {
        const auto lauf = parse(satz);
        const auto& a = lauf->programm.anweisungen;
        PRUEFE_GLEICH(std::string(), meldungen(*lauf));
        if (a.size() != 1 || a[0]->art != AnweisungsArt::AUFRUF) {
            test::fehlschlag(__FILE__, __LINE__, satz + " ergibt " + beschreibe(a));
            continue;
        }
        const auto& x = als<Aufruf>(*a[0]);
        PRUEFE_GLEICH(std::string("Flurina"), x.funktion.text);
        PRUEFE(x.argumente.empty());
        PRUEFE(!x.istUebergabe);
        PRUEFE_GLEICH(std::string("Anna"), x.ziel ? beschreibe(*x.ziel) : "(kein Ziel)");
    }
}

TEST(Modul, Einbinden) {
    for (const std::string v : {"eingebunden", "aufgerufen", "eingefügt", "geladen", "importiert", "verwendet", "hinzugezogen"})
        SATZ("Das Modul Multiplikation wird " + v + ".", "MODUL Multiplikation");
    SATZ("Das Modul Liste wird eingebunden.", "MODUL Liste");
}

TEST(Modul, Einstiegspunkt) {
    SATZ("Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.", "EINSTIEGSPUNKT");
}
