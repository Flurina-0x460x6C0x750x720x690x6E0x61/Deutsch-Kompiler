/**
 * @file ParserRechnungTest.cpp
 * @brief Rechnungen, Vorrang und Veränderungen (EBNF calculation_stmt, function_arith, placeholder_calc, movement_stmt).
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

TEST(Rechnung, NomenMitVon) {
    struct Fall { const char* nomen; const char* op; };
    for (const Fall f : {Fall{"die Summe", "+"}, {"die Differenz", "-"}, {"das Produkt", "*"}, {"den Quotienten", "/"}}) {
        const std::string soll = "BERECHNUNG Emma " + std::string(f.op) + " [Anna; 5]";
        for (const std::string v : {"berechnet", "ermittelt", "bildet"}) SATZ("Emma " + v + " " + f.nomen + " von Anna und 5.", soll);
        SATZ("Emma berechnet " + std::string(f.nomen) + " von Anna und 5 aus.", soll);
        SATZ("Emma berechnet " + std::string(f.nomen) + " von Anna und 5 aus und merkt sich das Ergebnis.", soll);
    }
}

TEST(Rechnung, Verben) {
    struct Fall { const char* satz; const char* op; };
    for (const Fall f : {Fall{"Emma addiert Anna und Bus.", "+"}, {"Emma summiert Anna und Bus.", "+"},
                         {"Emma rechnet Anna und Bus zusammen.", "+"}, {"Emma zählt Anna und Bus zusammen.", "+"},
                         {"Emma subtrahiert Anna und Bus.", "-"}, {"Emma rechnet Anna minus Bus.", "-"},
                         {"Emma multipliziert Anna und Bus.", "*"}, {"Emma rechnet Anna mal Bus.", "*"},
                         {"Emma dividiert Anna durch Bus.", "/"}, {"Emma teilt Anna durch Bus.", "/"},
                         {"Emma rechnet Anna geteilt durch Bus.", "/"}}) {
        SATZ(f.satz, "BERECHNUNG Emma " + std::string(f.op) + " [Anna; Bus]");
    }
}

TEST(Rechnung, EigenerWert) {
    SATZ("Emma zählt 5 dazu.", "BERECHNUNG Emma + [5] eigener");
    SATZ("Emma zieht Anna ab.", "BERECHNUNG Emma - [Anna] eigener");
    SATZ("Die Position 2 von der Liste Flurina zählt 5 dazu.", "BERECHNUNG LISTE(Flurina,2) + [5] eigener");
    SATZ("Das erste Feld vom Regal zieht 5 ab.", "BERECHNUNG ARRAY(Regal,1) - [5] eigener");
    SATZ("Pauls Alter zählt 5 dazu.", "BERECHNUNG GEN(Pauls,Alter) + [5] eigener");
}

TEST(Rechnung, Operanden) {
    SATZ("Emma addiert \"a\" und 5,5.", "BERECHNUNG Emma + [\"a\"; 5,5d]");
    SATZ("Emma addiert <Anna> und [Anna * 2].", "BERECHNUNG Emma + [<Anna>; (Anna * 2)]");
    SATZ("Emma addiert Mathe.Paula und drei.", "BERECHNUNG Emma + [Mathe.Paula; 3]");
    SATZ("Max rechnet Anna mal \"Ich\" und merkt sich das Ergebnis.", "BERECHNUNG Max * [Anna; \"Ich\"]");
}

TEST(Rechnung, ErgebnisSagen) {
    SATZ("Emma multipliziert Flurina und Gelgia, und sagt das Ergebnis.", "BERECHNUNG Emma * [Flurina; Gelgia] | ERGEBNISSAGEN Emma");
    SATZ("Emma berechnet das Produkt von Flurina und Gelgia, und sagt das Ergebnis.",
         "BERECHNUNG Emma * [Flurina; Gelgia] | ERGEBNISSAGEN Emma");
}

TEST(Rechnung, DurchErgebnis) {
    struct Fall { const char* verb; const char* nomen; const char* op; };
    for (const Fall f : {Fall{"addiert", "diese Summe", "+"}, {"subtrahiert", "diese Differenz", "-"}, {"multipliziert", "dieses Produkt", "*"}}) {
        SATZ("Flurina " + std::string(f.verb) + " Emma und Flurina, und dividiert Gelgia durch " + f.nomen + ".",
             "BERECHNUNG Flurina " + std::string(f.op) + " [Emma; Flurina] | DURCHERGEBNIS Flurina Gelgia " + f.op);
    }
    SATZ("Flurina dividiert Emma durch 2, und dividiert Gelgia durch diesen Quotienten.",
         "BERECHNUNG Flurina / [Emma; 2] | DURCHERGEBNIS Flurina Gelgia /");
}

TEST(Rechnung, UndVerbindetAnweisungen) {
    SATZ("Emma addiert Anna und Bus und Paula ist 5.", "BERECHNUNG Emma + [Anna; Bus] | ZUWEISUNG Paula IST 5");
}

TEST(Rechnung, Plural) {
    SATZ("Anna und Paula addieren 2 und 3.", "BERECHNUNG Anna&Paula + [2; 3]");
    SATZ("Anna und Paula subtrahieren 2 und 3.", "BERECHNUNG Anna&Paula - [2; 3]");
    SATZ("Anna und Paula multiplizieren 2 und 3.", "BERECHNUNG Anna&Paula * [2; 3]");
    SATZ("Anna und Paula dividieren 2 durch 3.", "BERECHNUNG Anna&Paula / [2; 3]");
    SATZ("Anna und Paula berechnen die Summe von 2 und 3.", "BERECHNUNG Anna&Paula + [2; 3]");
    SATZ("Anna und Paula zählen 5 dazu.", "BERECHNUNG Anna&Paula + [5] eigener");
    SATZ("Die zwei ziehen 5 ab.", "BERECHNUNG DIE_ZWEI - [5] eigener");
}

TEST(Rechnung, PluralDerSynonyme) {
    for (const std::string v : {"ermitteln", "bilden"}) SATZ("Anna und Paula " + v + " die Summe von 2 und 3.", "BERECHNUNG Anna&Paula + [2; 3]");
    SATZ("Anna und Paula summieren 2 und 3.", "BERECHNUNG Anna&Paula + [2; 3]");
    SATZ("Anna und Paula rechnen 2 und 3 zusammen.", "BERECHNUNG Anna&Paula + [2; 3]");
    SATZ("Anna und Paula rechnen 2 mal 3.", "BERECHNUNG Anna&Paula * [2; 3]");
    SATZ("Anna und Paula teilen 2 durch 3.", "BERECHNUNG Anna&Paula / [2; 3]");
}

TEST(Rechnung, MehrAlsZweiWerte) {
    KOERPER("Flurina zählt Anna, Bus und 3 zusammen.", "BERECHNUNG Flurina + [Anna; Bus; 3]");
}

TEST(Rechnung, DieseZahlen) {
    KOERPER("Flurina zählt diese zwei Zahlen zusammen.", "WERTERECHNUNG Flurina + ZAHLEN 2");
    KOERPER("Flurina addiert diese zwölf Zahlen.", "WERTERECHNUNG Flurina + ZAHLEN 12");
    KOERPER("Flurina addiert diese 2 Zahlen.", "WERTERECHNUNG Flurina + ZAHLEN 2");
    KOERPER("Flurina addiert diese 13 Zahlen.", "WERTERECHNUNG Flurina + ZAHLEN 13");
    KOERPER("Flurina addiert diese Zahlen.", "WERTERECHNUNG Flurina + ZAHLEN alle");
    KOERPER("Flurina multipliziert diese zwei Zahlen.", "WERTERECHNUNG Flurina * ZAHLEN 2");
}

TEST(Rechnung, DieseTexte) {
    KOERPER("Flurina addiert diese zwei Texte.", "WERTERECHNUNG Flurina + TEXTE 2");
    KOERPER("Flurina summiert diese zwei Texte.", "WERTERECHNUNG Flurina + TEXTE 2");
    KOERPER("Flurina zählt diese zwei Texte zusammen.", "WERTERECHNUNG Flurina + TEXTE 2");
    KOERPER("Flurina rechnet diese zwei Texte zusammen.", "WERTERECHNUNG Flurina + TEXTE 2");
    KOERPER("Flurina addiert diese Texte.", "WERTERECHNUNG Flurina + TEXTE alle");
    KOERPER("Flurina multipliziert diese 2 Texte.", "WERTERECHNUNG Flurina * TEXTE 2");
}

TEST(Rechnung, DieseZahlenMitWeiterenWerten) {
    KOERPER("Flurina zählt Anna und diese zwei Zahlen zusammen.", "WERTERECHNUNG Flurina + ZAHLEN 2 davor=[Anna]");
    KOERPER("Flurina zählt diese zwei Zahlen und 5 zusammen.", "WERTERECHNUNG Flurina + ZAHLEN 2 danach=[5]");
    KOERPER("Flurina zählt Anna, diese Zahlen und 5 zusammen.", "WERTERECHNUNG Flurina + ZAHLEN alle davor=[Anna] danach=[5]");
}

TEST(Rechnung, VorrangImPlatzhalter) {
    struct Fall { const char* rechnung; const char* soll; };
    for (const Fall f : {Fall{"A + B * C", "(A + (B * C))"}, {"A * B + C", "((A * B) + C)"}, {"A - B - C", "((A - B) - C)"},
                         {"A / B * C", "((A / B) * C)"}, {"A - B / C + 2", "((A - (B / C)) + 2)"}, {"A * B - C * 4", "((A * B) - (C * 4))"},
                         {"A plus B mal C", "(A + (B * C))"}, {"A minus B durch C", "(A - (B / C))"}, {"1 + 2", "(1 + 2)"}}) {
        const std::string r = f.rechnung;
        SATZ("Paul ist <" + r + ">.", "ZUWEISUNG Paul IST " + std::string(f.soll));
        SATZ("Paul ist [" + r + "].", "ZUWEISUNG Paul IST " + std::string(f.soll));
        SATZ("Paul sagt: \"<" + r + ">\".", "AUSGABE Paul NORMAL \"{" + std::string(f.soll) + "}\"");
        SATZ("Paul sagt: \"[" + r + "]\".", "AUSGABE Paul NORMAL \"{" + std::string(f.soll) + "}\"");
    }
}

TEST(Rechnung, OhneKlammernNachDerZuweisung) {
    for (const std::string v : {"ist", "hat den Wert", "hat den Wert von", "besitzt den Wert von"}) {
        const std::string soll = std::string("ZUWEISUNG Paul ") + (v == "ist" ? "IST" : "WERT") + " Emma";
        SATZ("Paul " + v + " Emma + 2.", soll + " [+ 2]");
        SATZ("Paul " + v + " Emma minus 2.", soll + " [- 2]");
        SATZ("Paul " + v + " Emma + 2 * 3.", soll + " [+ (2 * 3)]");
        SATZ("Paul " + v + " Emma * 2 + 3.", soll + " [* 2] [+ 3]");
        SATZ("Paul " + v + " Emma mal 2 durch 3.", soll + " [* 2] [/ 3]");
        SATZ("Paul " + v + " Emma + Anna * 3 - 4.", soll + " [+ (Anna * 3)] [- 4]");
    }
    SATZ("Paul ist 2 + 3.", "ZUWEISUNG Paul IST 2 [+ 3]");
}

TEST(Rechnung, Zufallszahl) {
    SATZ("Anna sagt eine zufällige Zahl zwischen 5 und 100.", "ZUFALLSZAHL Anna 5..100");
    SATZ("Anna sagt eine zufällige Zahl zwischen 5,0 und 100,0.", "ZUFALLSZAHL Anna 5,0d..100,0d");
    SATZ("Anna sagt eine zufällige Zahl zwischen -5 und 5.", "ZUFALLSZAHL Anna -5..5");
}

TEST(Aendern, BefoerdernSynonyme) {
    for (const std::string v : {"befördert", "bringt", "transportiert", "fährt", "trägt"}) {
        SATZ("Das Auto " + v + " Emma um 2 km.", "BEFOERDERUNG Auto Emma 2 einheit=km");
        SATZ("Das Auto " + v + " Emma um 2 km und verliert dabei 3 km Reichweite.",
             "BEFOERDERUNG Auto Emma 2 einheit=km verlust=3 einheit=km nomen=Reichweite");
    }
}

TEST(Aendern, BefoerdernMitImmer) {
    // "immer" ist nur in einer Schleife zulässig (EBNF movement_stmt).
    const std::string text = "Solange Anna 5 ist, \"Das Auto befördert Emma um 2 km und verliert dabei immer 4 km.\".";
    const auto lauf = parse(text);
    const auto& a = lauf->programm.anweisungen;
    PRUEFE_GLEICH(std::string("SCHLEIFE KOPF (Anna == 5){BEFOERDERUNG Auto Emma 2 einheit=km verlust=4 einheit=km immer}"),
                  beschreibe(a) + meldungen(*lauf));
    VERLANGE(a.size() == 1 && a[0]->art == AnweisungsArt::SCHLEIFE);
    const auto& koerper = als<Schleife>(*a[0]).koerper;
    VERLANGE(koerper.size() == 1 && koerper[0]->art == AnweisungsArt::BEFOERDERUNG);
    STELLE(stelleVon(text, "immer"), als<Befoerderung>(*koerper[0]).immerStelle);
}

TEST(Aendern, Plural) {
    struct Fall { const char* vor; const char* nach; };
    for (const Fall f : {Fall{"verlieren", ""}, {"verbrauchen", ""}, {"büßen", " ein"}, {"geben", " ab"}, {"opfern", ""}})
        SATZ("Anna und Paula " + std::string(f.vor) + " 2 km" + f.nach + ".", "AENDERUNG Anna&Paula - 2 einheit=km");
    for (const std::string v : {"befördern", "bringen", "transportieren", "fahren", "tragen"})
        SATZ("Anna und Paula " + v + " Emma um 2 km.", "BEFOERDERUNG Anna&Paula Emma 2 einheit=km");
}

TEST(Aendern, Erhoehen) {
    SATZ("Anna wird um 5 erhöht.", "AENDERUNG Anna + 5");
    SATZ("Anna wird um 5 km erhöht.", "AENDERUNG Anna + 5 einheit=km");
    SATZ("Das Auto wird um Paula erhöht.", "AENDERUNG Auto + Paula");
    SATZ("Anna und Paula werden um 5 erhöht.", "AENDERUNG Anna&Paula + 5");
}

TEST(Aendern, VermindernMitEinheit) {
    struct Fall { const char* vor; const char* nach; };
    for (const Fall f : {Fall{"verliert", ""}, {"verbraucht", ""}, {"büßt", " ein"}, {"gibt", " ab"}, {"opfert", ""}}) {
        SATZ("Das Auto " + std::string(f.vor) + " 2 km" + f.nach + ".", "AENDERUNG Auto - 2 einheit=km");
        SATZ("Das Auto " + std::string(f.vor) + " 2 km Reichweite" + f.nach + ".", "AENDERUNG Auto - 2 einheit=km nomen=Reichweite");
    }
}

TEST(Aendern, VermindernDenWert) {
    // Ob nomen hier "Wert" oder leer ist, legt die Dokumentation nicht fest.
    struct Fall { const char* satz; const char* betrag; };
    for (const Fall f : {Fall{"Anna verliert den Wert 2.", "2"}, {"Anna verliert den Wert Paula.", "Paula"},
                         {"Anna verbraucht den Wert 2.", "2"}, {"Anna büßt den Wert 2 ein.", "2"}, {"Anna gibt den Wert 2 ab.", "2"},
                         {"Anna opfert den Wert 2.", "2"}}) {
        const auto lauf = parse(f.satz);
        const auto& a = lauf->programm.anweisungen;
        PRUEFE_GLEICH(std::string(), meldungen(*lauf));
        if (a.size() != 1 || a[0]->art != AnweisungsArt::AENDERUNG) {
            test::fehlschlag(__FILE__, __LINE__, std::string(f.satz) + " ergibt " + beschreibe(a));
            continue;
        }
        const auto& x = als<Aenderung>(*a[0]);
        PRUEFE(!x.erhoehen);
        PRUEFE_GLEICH(std::string("Anna"), beschreibe(x.ziel));
        PRUEFE_GLEICH(std::string(f.betrag), beschreibe(x.betrag.get()));
        PRUEFE_GLEICH(std::string(), x.einheit);
    }
}

TEST(Aendern, Elemente) {
    struct Fall { const char* text; const char* soll; };
    for (const Fall f : {Fall{"Die Position 2 von der Liste Flurina", "LISTE(Flurina,2)"}, {"Die Stelle Anna von der Liste Flurina", "LISTE(Flurina,Anna)"},
                         {"Das erste Feld vom Regal", "ARRAY(Regal,1)"}, {"Das Feld 3 vom Regal", "ARRAY(Regal,3)"},
                         {"Das erste Feld von der Tafel", "ARRAY(Tafel,1)"},
                         {"Das erste Feld von der zweiten Zeile vom Spielbrett", "ARRAY(Spielbrett,1,z2)"},
                         {"Die Position 2 des Arrays Regal", "ARRAY(Regal,2)"},
                         {"Die Position 1 in der Zeile 2 des Arrays Spielbrett", "ARRAY(Spielbrett,1,z2)"},
                         {"Pauls Alter", "GEN(Pauls,Alter)"}, {"Das Alter von Max", "VON(Max,Alter)"},
                         {"Das Feld Alter der Struktur Paul", "STRUKTUR(Paul,Alter)"}}) {
        SATZ(std::string(f.text) + " wird um 5 erhöht.", "AENDERUNG " + std::string(f.soll) + " + 5");
        SATZ(std::string(f.text) + " verliert 2 km.", "AENDERUNG " + std::string(f.soll) + " - 2 einheit=km");
        SATZ(std::string(f.text) + " befördert Emma um 2 km.", "BEFOERDERUNG " + std::string(f.soll) + " Emma 2 einheit=km");
    }
    SATZ("Emma befördert Pauls Alter um 1 Jahr.", "BEFOERDERUNG Emma GEN(Pauls,Alter) 1 einheit=Jahr");
    SATZ("Emma befördert die Position 2 von der Liste Flurina um 1 km.", "BEFOERDERUNG Emma LISTE(Flurina,2) 1 einheit=km");
}
