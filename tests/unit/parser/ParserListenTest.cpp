/**
 * @file ParserListenTest.cpp
 * @brief Listen (EBNF list_operation, list_write, value_read, list_literal).
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

TEST(Liste, Bilden) {
    SATZ("\"Äpfel\", \"Bananen\" und \"Trauben\" sind Obst.", "LISTENBILDUNG Obst [\"Äpfel\"; \"Bananen\"; \"Trauben\"]");
    SATZ("Anna und Paula sind Obst.", "LISTENBILDUNG Obst [Anna; Paula]");
    SATZ("1, 2,5 und Anna sind Obst.", "LISTENBILDUNG Obst [1; 2,5d; Anna]");
}

TEST(Liste, Anlegen) {
    SATZ("Flurina ist eine Liste.", "LISTEANLEGEN Flurina");
    SATZ("Die Tafel ist eine Liste.", "LISTEANLEGEN Tafel");
}

TEST(Liste, Uebergeben) {
    for (const std::string v : {"übergibt", "kopiert", "schenkt", "überreicht", "vermacht", "überlässt", "vererbt"}) {
        SATZ("Lisa " + v + " Flurina eine Liste, auf dieser stehen die Zahlen 1, 2, 3, 55, 55,8 und 4.",
             "LISTEUEBERGEBEN Lisa Flurina [1; 2; 3; 55; 55,8d; 4]");
        SATZ("Lisa " + v + " Flurina eine Liste, auf der die Zahlen 1, Anna und 4 stehen.", "LISTEUEBERGEBEN Lisa Flurina [1; Anna; 4]");
    }
}

TEST(Liste, Weitergeben) {
    struct Fall { const char* verb; const char* leeren; };
    for (const Fall f : {Fall{"übergibt", ""}, {"kopiert", ""}, {"schenkt", " leeren"}, {"überreicht", ""}, {"vermacht", " leeren"},
                         {"überlässt", ""}, {"vererbt", " leeren"}}) {
        SATZ("Anna " + std::string(f.verb) + " Emma ihre Liste.", "LISTEWEITERGEBEN Anna Emma" + std::string(f.leeren));
        SATZ("Anna " + std::string(f.verb) + " Emma seine Liste.", "LISTEWEITERGEBEN Anna Emma" + std::string(f.leeren));
    }
}

TEST(Liste, Zeigen) {
    for (const std::string v : {"zeigt", "verweist auf", "zeigt auf", "präsentiert"})
        SATZ("Flurina " + v + " Emma diese Liste.", "LISTEZEIGEN Flurina Emma");
}

TEST(Liste, LetztesLoeschen) {
    for (const std::string v : {"löscht", "entfernt", "streicht", "tilgt", "verwirft"}) {
        SATZ("Emma " + v + " den letzten Wert der Liste.", "LETZTESLOESCHEN Emma Wert");
        SATZ("Emma " + v + " die letzte Zahl der Liste.", "LETZTESLOESCHEN Emma Zahl");
        SATZ("Emma " + v + " den letzten Text der Liste.", "LETZTESLOESCHEN Emma Text");
    }
}

TEST(Liste, Hinzufuegen) {
    for (const std::string s : {"fügt der Liste 8 hinzu", "ergänzt die Liste um 8", "hängt an die Liste 8 an", "schreibt 8 auf die Liste",
                                "setzt 8 auf die Liste", "nimmt 8 in die Liste auf"})
        SATZ("Flurina " + s + ".", "HINZUFUEGEN Flurina 8");
    SATZ("Flurina fügt der Liste \"a\" hinzu.", "HINZUFUEGEN Flurina \"a\"");
    SATZ("Anna und Paula fügen der Liste 8 hinzu.", "HINZUFUEGEN Anna&Paula 8");
}

TEST(Liste, Herausnehmen) {
    struct Fall { const char* vor; const char* nach; };
    for (const Fall f : {Fall{"nimmt", " heraus"}, {"entfernt", ""}, {"streicht", ""}, {"holt", " heraus"}, {"zieht", " heraus"}}) {
        const std::string vor = "Flurina " + std::string(f.vor);
        SATZ(vor + " aus sich die Zahl 55" + f.nach + ".", "HERAUSNEHMEN Flurina nomen=Zahl wert=55");
        SATZ(vor + " aus sich den Namen \"Anna\"" + f.nach + ".", "HERAUSNEHMEN Flurina nomen=Namen wert=\"Anna\"");
        SATZ(vor + " aus sich an Position 2" + f.nach + ".", "HERAUSNEHMEN Flurina position=2");
        SATZ(vor + " aus sich an Position Anna" + f.nach + ".", "HERAUSNEHMEN Flurina position=Anna");
        SATZ(vor + " aus Emma die Zahl 55" + f.nach + ".", "HERAUSNEHMEN Flurina liste=Emma nomen=Zahl wert=55");
    }
}

TEST(Liste, WertSuchen) {
    SATZ("Anna liest aus Flurina die Zahl 55.", "WERTSUCHEN Anna Flurina Zahl 55");
    SATZ("Anna liest die Zahl 55 aus Flurina.", "WERTSUCHEN Anna Flurina Zahl 55");
    SATZ("Anna findet in Flurina die Zahl 55.", "WERTSUCHEN Anna Flurina Zahl 55");
    SATZ("Anna ermittelt aus Flurina die Zahl 55.", "WERTSUCHEN Anna Flurina Zahl 55");
    SATZ("Anna liest aus Flurina den Namen \"Emma\".", "WERTSUCHEN Anna Flurina Namen \"Emma\"");
    SATZ("Anna liest aus dem Regal die Zahl 55.", "WERTSUCHEN Anna Regal artikel Zahl 55");
    SATZ("Anna liest aus der Tafel die Zahl 55.", "WERTSUCHEN Anna Tafel artikel Zahl 55");
    SATZ("Anna liest die Zahl 55 aus dem Regal.", "WERTSUCHEN Anna Regal artikel Zahl 55");
    SATZ("Anna findet in dem Regal die Zahl 55.", "WERTSUCHEN Anna Regal artikel Zahl 55");
    SATZ("Anna findet in der Tafel die Zahl 55.", "WERTSUCHEN Anna Tafel artikel Zahl 55");
    SATZ("Anna findet im Regal die Zahl 55.", "WERTSUCHEN Anna Regal artikel Zahl 55");
}

TEST(Liste, StelleLesen) {
    for (const std::string s : {"liest aus Flurina die Stelle 2", "liest an Stelle 2 aus Flurina", "liest den Wert an Position 2 aus Flurina",
                                "liest aus Flurina Position 2", "ermittelt an Stelle 2 aus Flurina",
                                "ist der Wert, der an der Position 2 von der Liste Flurina steht"})
        SATZ("Anna " + s + ".", "WERTLESEN Anna LISTE(Flurina,2)");
    SATZ("Anna liest aus Flurina die Stelle Bus.", "WERTLESEN Anna LISTE(Flurina,Bus)");
}

TEST(Liste, ElementSchreiben) {
    for (const std::string n : {"Position", "Stelle"}) {
        const std::string vor = "Die " + n + " 2 von der Liste Flurina ";
        SATZ(vor + "ist 5.", "ZUWEISUNG LISTE(Flurina,2) IST 5");
        SATZ(vor + "beträgt 5.", "ZUWEISUNG LISTE(Flurina,2) IST 5");
        SATZ(vor + "heißt \"a\".", "ZUWEISUNG LISTE(Flurina,2) HEISST \"a\"");
        SATZ(vor + "hat den Wert Anna.", "ZUWEISUNG LISTE(Flurina,2) WERT Anna");
        SATZ(vor + "besitzt den Wert von Anna.", "ZUWEISUNG LISTE(Flurina,2) WERT Anna");
        SATZ(vor + "wird nun der Wert 5 übergeben.", "ZUWEISUNG LISTE(Flurina,2) WERT 5");
    }
    SATZ("Die Position Bus von der Liste Flurina ist 5.", "ZUWEISUNG LISTE(Flurina,Bus) IST 5");
}

TEST(Liste, Auswahl) {
    for (const std::string s : {"wählt ein Obst aus", "sucht ein Obst aus", "greift ein Obst heraus", "lost ein Obst aus", "pickt ein Obst heraus",
                                "erwählt ein Obst"})
        SATZ("Der Verkäufer " + s + ".", "AUSWAHL Verkäufer Obst");
}

TEST(Liste, Plural) {
    struct Fall { const char* phrase; const char* soll; };
    for (const Fall f : {Fall{"sind eine Liste", "LISTEANLEGEN Anna&Paula"}, {"löschen den letzten Wert der Liste", "LETZTESLOESCHEN Anna&Paula Wert"},
                         {"streichen den letzten Wert der Liste", "LETZTESLOESCHEN Anna&Paula Wert"},
                         {"verwerfen den letzten Wert der Liste", "LETZTESLOESCHEN Anna&Paula Wert"}, {"hängen an die Liste 8 an", "HINZUFUEGEN Anna&Paula 8"},
                         {"nehmen 8 in die Liste auf", "HINZUFUEGEN Anna&Paula 8"}, {"nehmen aus sich die Zahl 5 heraus", "HERAUSNEHMEN Anna&Paula nomen=Zahl wert=5"},
                         {"ziehen aus sich an Position 2 heraus", "HERAUSNEHMEN Anna&Paula position=2"},
                         {"lesen aus Flurina die Zahl 55", "WERTSUCHEN Anna&Paula Flurina Zahl 55"}, {"finden in Flurina die Zahl 55", "WERTSUCHEN Anna&Paula Flurina Zahl 55"},
                         {"lesen aus Flurina die Stelle 2", "WERTLESEN Anna&Paula LISTE(Flurina,2)"}, {"wählen ein Obst aus", "AUSWAHL Anna&Paula Obst"},
                         {"greifen ein Obst heraus", "AUSWAHL Anna&Paula Obst"}, {"erwählen ein Obst", "AUSWAHL Anna&Paula Obst"}})
        SATZ("Anna und Paula " + std::string(f.phrase) + ".", f.soll);
}
