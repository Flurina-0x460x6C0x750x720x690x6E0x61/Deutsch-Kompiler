/**
 * @file ParserStrukturenTest.cpp
 * @brief Strukturen und Arrays (EBNF Abschnitt 2).
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

TEST(Struktur, Definition) {
    SATZ("Eine Person besteht aus einen Namen, hat ein Alter, einen Wohnort und einen Kontostand.",
         "STRUKTURDEFINITION Person [Namen; Alter; Wohnort; Kontostand]");
    SATZ("Ein Auto besteht aus Tank und Farbe.", "STRUKTURDEFINITION Auto [Tank; Farbe]");
}

TEST(Struktur, Instanz) {
    SATZ("Paul ist eine Person, besitzt den Wohnort \"Salzburg\", sein Alter ist 25 und hat einen Kontostand von 5000€.",
         "STRUKTURINSTANZ Paul Person [Wohnort WERT \"Salzburg\"] [Alter IST 25] [Kontostand WERT 5000 einheit=€]");
    SATZ("Paul ist eine Person, besitzt das Alter Anna.", "STRUKTURINSTANZ Paul Person [Alter WERT Anna]");
    SATZ("Paul ist eine Person.", "STRUKTURINSTANZ Paul Person");
    SATZ("Paul ist eine Mathe.Person, sein Alter ist 25.", "STRUKTURINSTANZ Paul Mathe.Person [Alter IST 25]");
}

TEST(Struktur, FeldAendern) {
    for (const std::string v : {"geändert", "umgeändert", "abgeändert", "verwandelt", "umgewandelt", "korrigiert"}) {
        SATZ("Paul hat seinen Namen in \"Christian\" " + v + ".", "ZUWEISUNG Paul WERT \"Christian\" nomen=Namen feldaenderung");
        SATZ("Paul hat sein Alter in Anna " + v + ".", "ZUWEISUNG Paul WERT Anna nomen=Alter feldaenderung");
    }
}

TEST(Struktur, FeldSchreibenUndLesen) {
    SATZ("Das Feld Alter der Struktur Paul ist 5.", "ZUWEISUNG STRUKTUR(Paul,Alter) IST 5");
    SATZ("Das Feld Name der Struktur Paul heißt \"Paul\".", "ZUWEISUNG STRUKTUR(Paul,Name) HEISST \"Paul\"");
    SATZ("Das Feld Alter der Struktur Paul bekommt den Wert 5.", "ZUWEISUNG STRUKTUR(Paul,Alter) WERT 5");
    SATZ("Das Feld Alter der Struktur Paul wird nun der Wert 5 übergeben.", "ZUWEISUNG STRUKTUR(Paul,Alter) WERT 5");
    SATZ("Anna ist der Wert, der im Feld Alter der Struktur Paul steht.", "WERTLESEN Anna STRUKTUR(Paul,Alter)");
}

TEST(Array, Definition) {
    // Welche der zwei Zahlen die Zeilen angibt, steht nicht in den gelesenen Teilen der Dokumentation.
    struct Fall { const char* zusatz; const char* art; };
    for (const Fall f : {Fall{"", "UNBESTIMMT"}, {", wo Buchstaben hineingeschrieben werden können", "TEXT"},
                         {", wo Zeichenketten hineingeschrieben werden können", "TEXT"}, {", wo Text hineingeschrieben werden können", "TEXT"},
                         {", wo Zahlen hineingeschrieben werden können", "KOMMAZAHL"}, {", wo Ganzzahlen hineingeschrieben werden können", "GANZZAHL"}}) {
        SATZ("Ein Spielbrett besteht aus 3 * 3 Feldern" + std::string(f.zusatz) + ".", "ARRAYDEFINITION Spielbrett 3x3 " + std::string(f.art));
        SATZ("Eine Tafel besteht aus 5 Feldern" + std::string(f.zusatz) + ".", "ARRAYDEFINITION Tafel -x5 " + std::string(f.art));
    }
}

TEST(Array, Hineinschreiben) {
    SATZ("Im ersten Feld in der ersten Zeile vom Spielbrett wird 'a' hineingeschrieben.", "ZUWEISUNG ARRAY(Spielbrett,1,z1) WERT \"a\"");
    SATZ("Im dritten Feld in der zweiten Zeile vom Spielbrett wird 25 hineingeschrieben.", "ZUWEISUNG ARRAY(Spielbrett,3,z2) WERT 25");
    for (const std::string v : {"vom", "von dem", "von der"})
        SATZ("Im zweiten Feld " + v + " Regal wird Anna hineingeschrieben.", "ZUWEISUNG ARRAY(Regal,2) WERT Anna");
}

TEST(Array, Ordinalzahlen) {
    int wert = 0;
    for (const std::string o : {"erste", "zweite", "dritte", "vierte", "fünfte", "sechste", "siebte", "achte", "neunte", "zehnte", "elfte", "zwölfte"}) {
        const std::string n = std::to_string(++wert);
        SATZ("Das " + o + " Feld vom Regal ist 5.", "ZUWEISUNG ARRAY(Regal," + n + ") IST 5");
        SATZ("Im " + o + "n Feld vom Regal wird 5 hineingeschrieben.", "ZUWEISUNG ARRAY(Regal," + n + ") WERT 5");
    }
    SATZ("Das 13te Feld vom Regal ist 5.", "ZUWEISUNG ARRAY(Regal,13) IST 5");
    SATZ("Im 120ten Feld vom Regal wird 5 hineingeschrieben.", "ZUWEISUNG ARRAY(Regal,120) WERT 5");
}

TEST(Array, FeldformenSchreiben) {
    struct Fall { const char* form; const char* soll; };
    for (const Fall f : {Fall{"Das dritte Feld in der zweiten Zeile vom Brett", "ARRAY(Brett,3,z2)"}, {"Das Feld 3 von der zweiten Zeile vom Brett", "ARRAY(Brett,3,z2)"},
                         {"Das Feld 3 von der Zeile 2 vom Brett", "ARRAY(Brett,3,z2)"}, {"Das dritte Feld von der zweiten Zeile vom Brett", "ARRAY(Brett,3,z2)"},
                         {"Das dritte Feld von der Tafel", "ARRAY(Tafel,3)"}, {"Das Feld 3 von dem Regal", "ARRAY(Regal,3)"},
                         {"Die Position 3 des Arrays Regal", "ARRAY(Regal,3)"}, {"Die Position Anna des Arrays Regal", "ARRAY(Regal,Anna)"},
                         {"Die Position 3 in der Zeile 2 des Arrays Brett", "ARRAY(Brett,3,z2)"}}) {
        SATZ(std::string(f.form) + " ist 5.", "ZUWEISUNG " + std::string(f.soll) + " IST 5");
        SATZ(std::string(f.form) + " heißt \"a\".", "ZUWEISUNG " + std::string(f.soll) + " HEISST \"a\"");
        SATZ(std::string(f.form) + " hat den Wert 5.", "ZUWEISUNG " + std::string(f.soll) + " WERT 5");
    }
}

TEST(Array, Lesen) {
    SATZ("Anna ist der Wert, der im ersten Feld vom Regal steht.", "WERTLESEN Anna ARRAY(Regal,1)");
    SATZ("Anna ist der Wert, der im ersten Feld von der Tafel steht.", "WERTLESEN Anna ARRAY(Tafel,1)");
    SATZ("Anna ist der Wert, der im dritten Feld in der zweiten Zeile vom Brett steht.", "WERTLESEN Anna ARRAY(Brett,3,z2)");
    SATZ("Anna ist der Wert, der an der Position 3 des Arrays Regal steht.", "WERTLESEN Anna ARRAY(Regal,3)");
    SATZ("Anna ist der Wert, der an der Position 3 in der Zeile 2 des Arrays Brett steht.", "WERTLESEN Anna ARRAY(Brett,3,z2)");
}
