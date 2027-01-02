/**
 * @file ParserDialogTest.cpp
 * @brief Ausgaben, Eingaben, Dialog, Platzhalter und Escape-Sequenzen (EBNF io_statement, string_literal).
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

TEST(Ausgabe, Synonyme) {
    struct Fall { const char* modus; const char* verb; };
    for (const Fall f : {Fall{"NORMAL", "sagt"}, {"NORMAL", "erzählt"}, {"NORMAL", "nennt"}, {"NORMAL", "meldet"}, {"NORMAL", "verkündet"},
                         {"NORMAL", "äußert"}, {"GROSS", "ruft"}, {"GROSS", "schreit"}, {"GROSS", "brüllt"}, {"GROSS", "grölt"},
                         {"GROSS", "kreischt"}, {"GROSS", "johlt"}, {"GROSS", "poltert"}, {"GROSS", "donnert"}, {"KLEIN", "flüstert"},
                         {"KLEIN", "tuschelt"}, {"KLEIN", "spricht leise"}, {"KLEIN", "tuscheln"}, {"KLEIN", "leise sprechen"},
                         {"KLEIN", "wispert"}, {"KLEIN", "murmelt"}, {"KLEIN", "raunt"}, {"KLEIN", "haucht"}, {"KLEIN", "nuschelt"}}) {
        SATZ("Paul " + std::string(f.verb) + " seinen Namen.", "AUSGABE Paul " + std::string(f.modus) + " NOMEN(Namen,pron)");
    }
    SATZ("Paul gibt seinen Namen aus.", "AUSGABE Paul NORMAL NOMEN(Namen,pron)");
}

TEST(Ausgabe, Plural) {
    struct Fall { const char* modus; const char* verb; };
    for (const Fall f : {Fall{"NORMAL", "sagen"}, {"NORMAL", "erzählen"}, {"NORMAL", "nennen"}, {"NORMAL", "melden"}, {"NORMAL", "verkünden"},
                         {"NORMAL", "äußern"}, {"GROSS", "rufen"}, {"GROSS", "schreien"}, {"GROSS", "brüllen"}, {"GROSS", "grölen"},
                         {"GROSS", "kreischen"}, {"GROSS", "johlen"}, {"GROSS", "poltern"}, {"GROSS", "donnern"}, {"KLEIN", "flüstern"},
                         {"KLEIN", "tuscheln"}, {"KLEIN", "sprechen leise"}, {"KLEIN", "leise sprechen"}, {"KLEIN", "wispern"},
                         {"KLEIN", "murmeln"}, {"KLEIN", "raunen"}, {"KLEIN", "hauchen"}, {"KLEIN", "nuscheln"}}) {
        SATZ("Anna und Paula " + std::string(f.verb) + " ihren Wert.", "AUSGABE Anna&Paula " + std::string(f.modus) + " NOMEN(Wert,pron)");
    }
    SATZ("Anna und Paula geben ihren Wert aus.", "AUSGABE Anna&Paula NORMAL NOMEN(Wert,pron)");
    SATZ("Die zwei sagen ihren Wert.", "AUSGABE DIE_ZWEI NORMAL NOMEN(Wert,pron)");
    SATZ("Beide sagen: \"a\".", "AUSGABE BEIDE NORMAL \"a\"");
}

TEST(Ausgabe, Wertnomen) {
    for (const std::string n : {"Alter", "Größe", "Gewicht", "Reichweite", "Zahl", "Länge", "Höhe", "Menge", "Anzahl", "Betrag", "Name",
                                "Namen", "Eingabe", "Titel", "Spruch", "Satz", "Bezeichnung", "Wortlaut", "Text", "Wert", "Ergebnis",
                                "Inhalt", "Angabe", "Information", "Stand"}) {
        SATZ("Anna sagt ihren " + n + ".", "AUSGABE Anna NORMAL NOMEN(" + n + ",pron)");
        SATZ("Anna sagt " + n + ".", "AUSGABE Anna NORMAL NOMEN(" + n + ")");
        SATZ("Anna gibt " + n + " aus.", "AUSGABE Anna NORMAL NOMEN(" + n + ")");
    }
    for (const std::string p : {"ihr", "ihren", "ihrem", "ihres", "sein", "seinen", "seinem", "seines"})
        SATZ("Anna sagt " + p + " Alter.", "AUSGABE Anna NORMAL NOMEN(Alter,pron)");
}

TEST(Ausgabe, Wert) {
    SATZ("Anna sagt 5 und das Programm endet hier.", "AUSGABE Anna NORMAL 5 | PROGRAMMENDE");
}

TEST(Ausgabe, ArrayFeld) {
    SATZ("Das Regal gibt das erste Feld aus.", "AUSGABE Regal NORMAL ARRAY(Regal,1)");
    SATZ("Das Regal gibt das Feld 3 aus.", "AUSGABE Regal NORMAL ARRAY(Regal,3)");
    SATZ("Das Spielbrett gibt das dritte Feld in der zweiten Zeile aus.", "AUSGABE Spielbrett NORMAL ARRAY(Spielbrett,3,z2)");
}

TEST(Ausgabe, NachgestellteBedingung) {
    SATZ("Flurina sagt sein Alter, wenn dies kleiner als 0 ist.", "AUSGABE Flurina NORMAL NOMEN(Alter,pron) wenn (DIES <(als) 0)");
    SATZ("Flurina gibt ihren Wert aus, wenn dies 5 ist.", "AUSGABE Flurina NORMAL NOMEN(Wert,pron) wenn (DIES == 5)");
    SATZ("Flurina ruft ihren Wert, wenn Anna größer als 5 ist.", "AUSGABE Flurina GROSS NOMEN(Wert,pron) wenn (Anna >(als) 5)");
    SATZ("Flurina flüstert ihren Wert, wenn dies größer als 5 ist.", "AUSGABE Flurina KLEIN NOMEN(Wert,pron) wenn (DIES >(als) 5)");
    SATZ("Flurina sagt: \"a\", wenn Anna 5 ist.", "AUSGABE Flurina NORMAL \"a\" wenn (Anna == 5)");
}

TEST(Text, Anfuehrungszeichen) {
    for (const std::string t : {"\"Hallo Welt.\"", "'Hallo Welt.'", "´Hallo Welt.´", "`Hallo Welt.`", "„Hallo Welt.“", "»Hallo Welt.«"}) {
        SATZ("Anna sagt: " + t + ".", "AUSGABE Anna NORMAL \"Hallo Welt.\"");
        SATZ("Anna heißt " + t + ".", "ZUWEISUNG Anna HEISST \"Hallo Welt.\"");
    }
    SATZ("Anna sagt: \"er sagt 'ja' und »nein«\".", "AUSGABE Anna NORMAL \"er sagt 'ja' und »nein«\"");
}

TEST(Text, Leer) {
    for (const std::string t : {"\"\"", "''"}) {
        const auto lauf = parse("Anna heißt " + t + ".");
        const auto& a = lauf->programm.anweisungen;
        PRUEFE_GLEICH(std::string("ZUWEISUNG Anna HEISST \"\""), beschreibe(a) + meldungen(*lauf));
        VERLANGE(a.size() == 1 && a[0]->art == AnweisungsArt::ZUWEISUNG);
        PRUEFE(als<TextAusdruck>(*als<Zuweisung>(*a[0]).wert).teile.empty());
    }
}

TEST(Text, Escapes) {
    struct Fall { const char* quelle; const char* wert; };
    for (const Fall f : {Fall{R"(\")", "\""}, {R"(\')", "'"}, {R"(\\)", "\\"}, {R"(\n)", "\n"}, {R"(\ )", " "}, {R"(\„)", "„"}, {R"(\“)", "“"},
                         {R"(\»)", "»"}, {R"(\«)", "«"}, {R"(\`)", "`"}, {R"(\´)", "´"}, {R"(\<)", "<"}, {R"(\>)", ">"}, {R"(\[)", "["},
                         {R"(\])", "]"}}) {
        SATZ("Anna sagt: \"a" + std::string(f.quelle) + "b\".", "AUSGABE Anna NORMAL \"a" + std::string(f.wert) + "b\"");
        SATZ("Anna heißt »a" + std::string(f.quelle) + "b«.", "ZUWEISUNG Anna HEISST \"a" + std::string(f.wert) + "b\"");
    }
}

TEST(Text, WoertlicheKlammernSindKeinePlatzhalter) {
    SATZ(R"(Anna sagt: "\<Emma\> und \[Emma\]".)", "AUSGABE Anna NORMAL \"<Emma> und [Emma]\"");
}

TEST(Text, MehrzeiligUndLeerraum) {
    SATZ("Anna sagt: \"eins\n  zwei\tdrei   vier\".", "AUSGABE Anna NORMAL \"eins\n  zwei\tdrei   vier\"");
}

TEST(Text, ZahlwortBleibtText) { SATZ("Anna heißt \"zwei\".", "ZUWEISUNG Anna HEISST \"zwei\""); }

TEST(Platzhalter, InTexten) {
    SATZ("Anna sagt: \"Du bist <Emma> alt\".", "AUSGABE Anna NORMAL \"Du bist {Emma} alt\"");
    SATZ("Anna sagt: \"[Emma]\".", "AUSGABE Anna NORMAL \"{Emma}\"");
    SATZ("Anna sagt: \"<Mathe.Paula>, <Emma>\".", "AUSGABE Anna NORMAL \"{Mathe.Paula}, {Emma}\"");
    SATZ("Flurina antwortet: \"Faktor <Gelgia durch Flurina>.\".", "ANTWORT Flurina \"Faktor {(Gelgia / Flurina)}.\"");
    SATZ("Anna fragt nach einer Zahl: \"Zahl für <Emma>?\".", "EINGABE Anna ZAHL Zahl \"Zahl für {Emma}?\"");
    SATZ("Emma.txt notiert sich: \"<Anna + 2>\".", "DATEISCHREIBEN Emma.txt ANHAENGEN \"{(Anna + 2)}\"");
}

TEST(Eingabe, Zahl) {
    for (const std::string v : {"fragt nach einer", "bittet um eine", "verlangt eine", "erfragt eine", "fordert eine", "erbittet eine"}) {
        SATZ("Anna " + v + " Zahl.", "EINGABE Anna ZAHL Zahl");
        SATZ("Anna " + v + " Zahl: \"Bitte?\".", "EINGABE Anna ZAHL Zahl \"Bitte?\"");
    }
    SATZ("Anna fragt nach einem Alter.", "EINGABE Anna ZAHL Alter");
    SATZ("Anna fragt nach einem Gewicht.", "EINGABE Anna ZAHL Gewicht");
}

TEST(Eingabe, Wert) {
    for (const std::string v : {"fragt nach einem", "bittet um einen", "verlangt einen", "erfragt einen", "fordert einen", "erbittet einen"})
        SATZ("Anna " + v + " Wert.", "EINGABE Anna WERT Wert");
    SATZ("Anna fragt nach einem Namen.", "EINGABE Anna WERT Namen");
    SATZ("Anna fragt nach einer Eingabe: \"Kannst du mir bitte etwas sagen?\".", "EINGABE Anna WERT Eingabe \"Kannst du mir bitte etwas sagen?\"");
    SATZ("Anna und Paula fragen nach einer Eingabe.", "EINGABE Anna&Paula WERT Eingabe");
}

TEST(Dialog, FrageSynonyme) {
    for (const std::string v : {"fragt Flurina:", "erkundigt sich bei Flurina:", "will von Flurina wissen:", "befragt Flurina:",
                                "bittet Flurina um Auskunft:"})
        SATZ("Gelgia " + v + " \"Wie alt sind wir zusammen?\".", "FRAGE Gelgia Flurina \"Wie alt sind wir zusammen?\"");
}

TEST(Dialog, AntwortSynonyme) {
    for (const std::string v : {"antwortet", "entgegnet", "erwidert", "kontert", "versetzt"})
        SATZ("Flurina " + v + ": \"Wir sind 45.\".", "ANTWORT Flurina \"Wir sind 45.\"");
    SATZ("Anna und Paula antworten: \"Ja.\".", "ANTWORT Anna&Paula \"Ja.\"");
}

TEST(Dialog, AusrechnenVorDerAntwort) {
    for (const std::string v : {"rechnet es aus", "berechnet es", "ermittelt es", "errechnet es", "rechnet es nach"}) {
        SATZ("Flurina " + v + ", und Flurina antwortet: \"Ja.\".", "ANTWORT Flurina \"Ja.\" rechner=Flurina");
        SATZ("Anna " + v + " und merkt sich das Ergebnis, und Flurina antwortet: \"<Anna>\".", "ANTWORT Flurina \"{Anna}\" rechner=Anna merkt");
    }
}

TEST(Dialog, Plural) {
    for (const std::string v : {"bitten um eine", "verlangen eine", "erfragen eine", "fordern eine", "erbitten eine"})
        SATZ("Anna und Paula " + v + " Zahl.", "EINGABE Anna&Paula ZAHL Zahl");
    for (const std::string v : {"fragen Flurina:", "erkundigen sich bei Flurina:", "wollen von Flurina wissen:", "befragen Flurina:", "bitten Flurina um Auskunft:"})
        SATZ("Anna und Paula " + v + " \"Ja?\".", "FRAGE Anna&Paula Flurina \"Ja?\"");
    for (const std::string v : {"entgegnen", "erwidern", "kontern", "versetzen"})
        SATZ("Anna und Paula " + v + ": \"Ja.\".", "ANTWORT Anna&Paula \"Ja.\"");
}
