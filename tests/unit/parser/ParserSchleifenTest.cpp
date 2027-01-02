/**
 * @file ParserSchleifenTest.cpp
 * @brief Bedingungen, Verzweigungen, Schleifen, Blöcke und Inversion (EBNF Abschnitt 5).
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

namespace {

/** @brief Prüft eine Bedingung in einer Wenn-Anweisung mit leerem Block. @param bedingung Bedingung im Quelltext. @param soll Kurzform. @param zeile Zeile des Tests. */
void pruefeBedingung(const std::string& bedingung, const std::string& soll, int zeile) {
    pruefeSatz("Wenn " + bedingung + ", \"\".", "WENN " + soll + "{}", __FILE__, zeile);
}

/** @brief Prüft eine Aktion nach "dann" in umgestellter Satzstellung. @param aktion Aktion. @param soll Kurzform. @param zeile Zeile des Tests. */
void pruefeUmgestellt(const std::string& aktion, const std::string& soll, int zeile) {
    pruefeSatz("Wenn Bus 5 ist, " + aktion + ".", "WENN (Bus == 5){" + soll + "}", __FILE__, zeile);
    pruefeSatz("Wenn Bus 5 ist, dann " + aktion + ".", "WENN (Bus == 5){" + soll + "}", __FILE__, zeile);
}

} // namespace

#define BEDINGUNG(text, soll) pruefeBedingung((text), (soll), __LINE__)
#define UMGESTELLT(text, soll) pruefeUmgestellt((text), (soll), __LINE__)

TEST(Bedingung, Vergleichswoerter) {
    struct Fall { const char* wort; const char* op; const char* laenge; };
    for (const Fall f : {Fall{"größer", ">", ""}, {"älter", ">", ""}, {"schwerer", ">", ""}, {"höher", ">", ""}, {"länger", ">", "(laenge)"},
                         {"weiter", ">", ""}, {"stärker", ">", ""}, {"kleiner", "<", ""}, {"jünger", "<", ""}, {"leichter", "<", ""},
                         {"niedriger", "<", ""}, {"kürzer", "<", "(laenge)"}, {"geringer", "<", ""}, {"schwächer", "<", ""}}) {
        const std::string w = f.wort;
        const std::string op = f.op;
        const std::string l = f.laenge;
        BEDINGUNG("Anna " + w + " als Paula ist", "(Anna " + op + "(als)" + l + " Paula)");
        BEDINGUNG("Anna " + w + " 6 ist", "(Anna " + op + l + " 6)");
        BEDINGUNG("Anna " + w + " ist", "(Anna " + op + l + " -)");
        BEDINGUNG("Anna " + w + " gleich 6 ist", "(Anna " + op + "=" + l + " 6)");
        BEDINGUNG("Anna " + w + " gleich als 6 ist", "(Anna " + op + "=(als)" + l + " 6)");
    }
}

TEST(Bedingung, Gleichheit) {
    BEDINGUNG("Anna gleich Paula ist", "(Anna == Paula)");
    BEDINGUNG("Anna ungleich Paula ist", "(Anna != Paula)");
    BEDINGUNG("Anna gleich groß ist wie der Bus", "(Anna == Bus)");
    BEDINGUNG("das Auto den gleichen Wert wie der Bus hat", "(Auto == Bus)");
    BEDINGUNG("Anna und Paula gleich groß sind", "(Anna == Paula)");
    BEDINGUNG("Anna 52 ist", "(Anna == 52)");
    BEDINGUNG("Anna \"Ja\" ist", "(Anna == \"Ja\")");
}

TEST(Bedingung, Operanden) {
    BEDINGUNG("Pauls Alter größer als 5 ist", "(GEN(Pauls,Alter) >(als) 5)");
    BEDINGUNG("das Alter von Max größer als 5 ist", "(VON(Max,Alter) >(als) 5)");
    BEDINGUNG("Anna größer als <Paula + 2> ist", "(Anna >(als) (Paula + 2))");
    BEDINGUNG("<Anna> größer als fünf ist", "(<Anna> >(als) 5)");
    BEDINGUNG("Mathe.Paula kleiner als -1,5 ist", "(Mathe.Paula <(als) -1,5d)");
    BEDINGUNG("Anna größer als das Negative von Paula ist", "(Anna >(als) NEG(Paula))");
}

TEST(Bedingung, Vorrang) {
    BEDINGUNG("Anna 1 ist und Bus 2 ist", "((Anna == 1) UND (Bus == 2))");
    BEDINGUNG("Anna 1 ist, oder Bus 2 ist", "((Anna == 1) ODER (Bus == 2))");
    BEDINGUNG("Anna 1 ist, und Bus 2 ist", "((Anna == 1) UND (Bus == 2))");
    BEDINGUNG("Anna 1 ist oder Bus 2 ist und Rad 3 ist", "((Anna == 1) ODER ((Bus == 2) UND (Rad == 3)))");
    BEDINGUNG("Anna 1 ist und Bus 2 ist oder Rad 3 ist", "(((Anna == 1) UND (Bus == 2)) ODER (Rad == 3))");
    BEDINGUNG("(Anna 1 ist oder Bus 2 ist) und Rad 3 ist", "(((Anna == 1) ODER (Bus == 2)) UND (Rad == 3))");
    BEDINGUNG("Anna 1 ist oder Bus 2 ist oder Rad 3 ist", "(((Anna == 1) ODER (Bus == 2)) ODER (Rad == 3))");
    BEDINGUNG("Anna und Paula gleich groß sind und Bus 5 ist", "((Anna == Paula) UND (Bus == 5))");
}

TEST(Wenn, Synonyme) {
    for (const std::string w : {"Wenn", "Falls", "Sofern", "Insofern", "Wenn nun", "Falls nun"})
        SATZ(w + " Anna 5 ist, sagt Anna ihren Wert.", "WENN (Anna == 5){AUSGABE Anna NORMAL NOMEN(Wert,pron)}");
}

TEST(Wenn, Alternativen) {
    SATZ("Wenn Anna größer als Paula ist, dann sagt Anna ihren Wert, sonst sagt Paula ihren Wert, falls Anna kleiner ist.",
         "WENN (Anna >(als) Paula){AUSGABE Anna NORMAL NOMEN(Wert,pron)} (Anna < -){AUSGABE Paula NORMAL NOMEN(Wert,pron)}");
    SATZ("Wenn Anna 1 ist, sagt Anna ihren Wert, sonst sagt Paula ihren Wert.",
         "WENN (Anna == 1){AUSGABE Anna NORMAL NOMEN(Wert,pron)} -{AUSGABE Paula NORMAL NOMEN(Wert,pron)}");
    SATZ("Wenn Anna 1 ist, \"Bus ist 1.\", sonst \"Bus ist 2.\", wenn Anna 2 ist, sonst \"Bus ist 3.\", falls Anna 3 ist, sonst \"Bus ist 4.\".",
         "WENN (Anna == 1){ZUWEISUNG Bus IST 1} (Anna == 2){ZUWEISUNG Bus IST 2} (Anna == 3){ZUWEISUNG Bus IST 3} -{ZUWEISUNG Bus IST 4}");
}

TEST(Inversion, Aktionen) {
    UMGESTELLT("gibt er ihren Wert aus", "AUSGABE PRONOMEN NORMAL NOMEN(Wert,pron)");
    UMGESTELLT("sagt sie ihren Wert", "AUSGABE PRONOMEN NORMAL NOMEN(Wert,pron)");
    UMGESTELLT("sagt Anna: \"stimmt\"", "AUSGABE Anna NORMAL \"stimmt\"");
    UMGESTELLT("sagen die zwei: \"Wir sind gleich groß.\"", "AUSGABE DIE_ZWEI NORMAL \"Wir sind gleich groß.\"");
    UMGESTELLT("sagen beide ihren Wert", "AUSGABE BEIDE NORMAL NOMEN(Wert,pron)");
    UMGESTELLT("sagen Anna und Paula ihren Wert", "AUSGABE Anna&Paula NORMAL NOMEN(Wert,pron)");
    UMGESTELLT("ist Anna 6", "ZUWEISUNG Anna IST 6");
    UMGESTELLT("heißt Anna \"a\"", "ZUWEISUNG Anna HEISST \"a\"");
    UMGESTELLT("hat Anna den Wert 6", "ZUWEISUNG Anna WERT 6");
    UMGESTELLT("sind Anna und Paula 6", "ZUWEISUNG Anna&Paula IST 6");
    UMGESTELLT("addiert Anna 2 und 3", "BERECHNUNG Anna + [2; 3]");
    UMGESTELLT("zählt Anna 2 dazu", "BERECHNUNG Anna + [2] eigener");
    UMGESTELLT("verliert Anna 2 km", "AENDERUNG Anna - 2 einheit=km");
    UMGESTELLT("wird Anna um 5 erhöht", "AENDERUNG Anna + 5");
    UMGESTELLT("befördert das Auto Emma um 2 km", "BEFOERDERUNG Auto Emma 2 einheit=km");
    UMGESTELLT("wählt der Verkäufer ein Obst aus", "AUSWAHL Verkäufer Obst");
    UMGESTELLT("fügt Anna der Liste 8 hinzu", "HINZUFUEGEN Anna 8");
    UMGESTELLT("fragt Anna nach einer Zahl", "EINGABE Anna ZAHL Zahl");
}

TEST(Inversion, NormaleStellungBleibtErlaubt) {
    SATZ("Wenn Bus 5 ist, Anna sagt ihren Wert.", "WENN (Bus == 5){AUSGABE Anna NORMAL NOMEN(Wert,pron)}");
    SATZ("Wenn Bus 5 ist, dann Anna ist 6.", "WENN (Bus == 5){ZUWEISUNG Anna IST 6}");
}

TEST(Schleife, Kopfgeprueft) {
    SATZ("Solange Anna größer als 2 ist, \"Anna verliert 2 km.\".", "SCHLEIFE KOPF (Anna >(als) 2){AENDERUNG Anna - 2 einheit=km}");
    SATZ("Solange, bis Flurina 6 ist, \"Flurina sagt ihren Wert.\".", "SCHLEIFE KOPF bis Flurina 6{AUSGABE Flurina NORMAL NOMEN(Wert,pron)}");
    SATZ("Solange, bis Flurina Anna ist, \"\".", "SCHLEIFE KOPF bis Flurina Anna{}");
    SATZ("Solange Anna kleiner 6 ist, sagt Anna ihren Wert.", "SCHLEIFE KOPF (Anna < 6){AUSGABE Anna NORMAL NOMEN(Wert,pron)}");
}

TEST(Schleife, Fussgeprueft) {
    SATZ("Flurina sagt ihren Wert solange, bis Flurina 6 ist.", "SCHLEIFE FUSS bis Flurina 6{AUSGABE Flurina NORMAL NOMEN(Wert,pron)}");
    SATZ("Flurina sagt ihren Wert solange, Flurina kleiner 6 ist.", "SCHLEIFE FUSS (Flurina < 6){AUSGABE Flurina NORMAL NOMEN(Wert,pron)}");
    SATZ("Flurina sagt ihren Wert, solange Flurina kleiner 6 ist.", "SCHLEIFE FUSS (Flurina < 6){AUSGABE Flurina NORMAL NOMEN(Wert,pron)}");
    SATZ("\"Anna ist 1. Bus ist 2.\" solange Anna größer als 50 ist.",
         "SCHLEIFE FUSS (Anna >(als) 50){ZUWEISUNG Anna IST 1 | ZUWEISUNG Bus IST 2}");
    SATZ("\"Anna sagt ihren Wert.\", solange Anna größer als 2 ist.", "SCHLEIFE FUSS (Anna >(als) 2){AUSGABE Anna NORMAL NOMEN(Wert,pron)}");
}

TEST(Schleife, Ueberspringen) {
    for (const std::string v : {"übersprungen", "abgebrochen", "ausgelassen", "beendet", "verworfen", "übergangen"})
        SATZ("\"Wenn Anna 52 ist, wird dieser Schleifendurchgang " + v + ".\" solange Anna größer als 50 ist.",
             "SCHLEIFE FUSS (Anna >(als) 50){WENN (Anna == 52){WEITER}}");
}

TEST(Schleife, Abbrechen) {
    for (const std::string v : {"abgebrochen", "übersprungen", "beendet", "verlassen", "gestoppt", "aufgegeben", "unterbrochen"})
        SATZ("\"Wenn Anna 52 ist, wird diese Schleife " + v + ".\" solange Anna größer als 50 ist.",
             "SCHLEIFE FUSS (Anna >(als) 50){WENN (Anna == 52){ABBRUCH}}");
}

TEST(Block, AlleAnfuehrungszeichen) {
    struct Fall { const char* auf; const char* zu; };
    for (const Fall f : {Fall{"\"", "\""}, {"'", "'"}, {"´", "´"}, {"`", "`"}, {"„", "“"}, {"»", "«"}}) {
        const std::string b = f.auf + std::string("Anna ist 1. Bus ist 2.") + f.zu;
        const std::string soll = "{ZUWEISUNG Anna IST 1 | ZUWEISUNG Bus IST 2}";
        SATZ("Wenn Rad 5 ist, " + b + ".", "WENN (Rad == 5)" + soll);
        SATZ("Solange Rad 5 ist, " + b + ".", "SCHLEIFE KOPF (Rad == 5)" + soll);
        SATZ(b + " solange Rad 5 ist.", "SCHLEIFE FUSS (Rad == 5)" + soll);
        SATZ("Wenn Rad 5 ist, " + std::string(f.auf) + f.zu + ".", "WENN (Rad == 5){}");
    }
}

TEST(Block, SechsEbenen) {
    SATZ("Wenn A 1 ist, \"Wenn A 2 ist, 'Wenn A 3 ist, ´Wenn A 4 ist, `Wenn A 5 ist, „Wenn A 6 ist, »A ist 7.«.“.`.´.'.\".",
         "WENN (A == 1){WENN (A == 2){WENN (A == 3){WENN (A == 4){WENN (A == 5){WENN (A == 6){ZUWEISUNG A IST 7}}}}}}");
}

TEST(Block, TextImBlock) {
    SATZ("Wenn A 1 ist, \"Anna sagt: 'Hallo. Du.'. Bus ist 2.\".", "WENN (A == 1){AUSGABE Anna NORMAL \"Hallo. Du.\" | ZUWEISUNG Bus IST 2}");
}

TEST(Block, ZeilenUndEinrueckung) {
    SATZ("Wenn A 1 ist, \"\n    Anna ist 1.\n\t  Bus ist 2.\n\".\nRad ist 3.",
         "WENN (A == 1){ZUWEISUNG Anna IST 1 | ZUWEISUNG Bus IST 2} | ZUWEISUNG Rad IST 3");
}

TEST(Block, Beispiel9) {
    SATZ("Solange, bis Flurina 6 ist, \"Flurina sagt ihr Alter. Das Auto befördert Emma um 2 km und verliert dabei immer 2 km Reichweite.\".",
         "SCHLEIFE KOPF bis Flurina 6{AUSGABE Flurina NORMAL NOMEN(Alter,pron) | "
         "BEFOERDERUNG Auto Emma 2 einheit=km verlust=2 einheit=km nomen=Reichweite immer}");
}

TEST(Block, Beispiele37Und39) {
    SATZ("Falls Anna gleich Paula ist und das Auto den gleichen Wert wie der Bus hat, dann sagt Anna: \"gleich\".",
         "WENN ((Anna == Paula) UND (Auto == Bus)){AUSGABE Anna NORMAL \"gleich\"}");
    SATZ("Wenn Anna gleich groß ist wie der Bus, oder der Bus gleich groß ist wie das Auto, dann sagt Anna: \"stimmt\".",
         "WENN ((Anna == Bus) ODER (Bus == Auto)){AUSGABE Anna NORMAL \"stimmt\"}");
}
