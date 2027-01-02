/**
 * @file ParserDateienTest.cpp
 * @brief Dateien lesen und schreiben (EBNF file_operation, REQ-LEX-05).
 */
#include "ParserHilfen.hpp"

using namespace parsertest;

TEST(Datei, Anhaengen) {
    for (const std::string v : {"notiert sich:", "schreibt sich auf:", "vermerkt:", "hält fest:", "trägt ein:", "ergänzt:", "protokolliert:"}) {
        SATZ("Emma.txt " + v + " \"Eier.\".", "DATEISCHREIBEN Emma.txt ANHAENGEN \"Eier.\"");
        SATZ("Emma.txt " + v + " Anna.", "DATEISCHREIBEN Emma.txt ANHAENGEN Anna");
    }
}

TEST(Datei, Ueberschreiben) {
    for (const std::string v : {"überschrieben", "ersetzt", "neu beschrieben", "überspielt", "neu befüllt"}) {
        SATZ("Emma.txt wird mit: \"Milch.\" " + v + ".", "DATEISCHREIBEN Emma.txt UEBERSCHREIBEN \"Milch.\"");
        SATZ("Emma.txt wird mit: Anna " + v + ".", "DATEISCHREIBEN Emma.txt UEBERSCHREIBEN Anna");
    }
}

TEST(Datei, Lesen) {
    for (const std::string s : {"liest Emma.txt und merkt sich was drinnen steht", "öffnet Emma.txt und merkt sich was drinnen steht", "liest Emma.txt aus",
                                "schaut in Emma.txt nach", "holt sich den Inhalt von Emma.txt", "studiert Emma.txt"})
        SATZ("Flurina " + s + ".", "DATEILESEN Flurina Emma.txt");
    SATZ("Anna und Paula lesen Emma.txt und merken sich was drinnen steht.", "DATEILESEN Anna&Paula Emma.txt");
}

TEST(Datei, LesenImPlural) {
    for (const std::string s : {"öffnen Emma.txt und merken sich was drinnen steht", "lesen Emma.txt aus", "schauen in Emma.txt nach",
                                "holen sich den Inhalt von Emma.txt", "studieren Emma.txt"})
        SATZ("Anna und Paula " + s + ".", "DATEILESEN Anna&Paula Emma.txt");
}

TEST(Datei, Pfade) {
    SATZ("/home/anna/Emma.txt notiert sich: \"Eier\".", "DATEISCHREIBEN /home/anna/Emma.txt ANHAENGEN \"Eier\"");
    SATZ("/home/anna/Meine\\ Dateien/Emma.txt notiert sich: \"Eier\".", "DATEISCHREIBEN /home/anna/Meine Dateien/Emma.txt ANHAENGEN \"Eier\"");
    SATZ("Flurina liest daten/Emma.txt und merkt sich was drinnen steht.", "DATEILESEN Flurina daten/Emma.txt");
    SATZ("Flurina studiert 2liste.csv.", "DATEILESEN Flurina 2liste.csv");
}
