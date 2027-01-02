# Fehlermeldungen

Alle Meldungen des Kompilers und der erzeugten Programme mit ihrer Bedeutung (NFR-03). Die Texte stehen in
`include/deutsch/diagnose/Fehlermeldungen.hpp`, die Codes in `include/deutsch/diagnose/Fehlercodes.hpp`.

## So liest man eine Meldung

```text
[FEHLER]: Hauptprogramm.deu:3:12: Es wird eine nicht existierende Variable aufgerufen.
```

`Hauptprogramm.deu` ist die Datei, `3` die Zeile und `12` die Spalte. Beide zählen ab 1. Angaben in spitzen Klammern
(`<Name>`) ersetzt der Kompiler durch den passenden Wert.

| Präfix | Bedeutung | Ausgabe |
|---|---|---|
| `[FEHLER]:` | Es entsteht kein Programm. | stderr |
| `[WARNUNG]:` | Das Programm entsteht bzw. läuft weiter, etwas ist aber auffällig. | stderr |
| `[HINWEIS]:` | Eine Information. | stdout |
| `[LAUFZEITFEHLER]:` | Das erzeugte Programm endet an dieser Stelle. | stderr |

Der Kompiler sammelt alle Meldungen und gibt sie gemeinsam aus.

## Exit-Codes

| Exit-Code | Bedeutung |
|---|---|
| `0` | Erfolgreich beendet |
| `1` | Fehler aus mehreren Gruppen, Fehler bei den Master-Tabellen oder interner Fehler |
| `2` | Falsche oder fehlende Argumente; der Kompiler gibt nur den Hilfetext aus |
| `3` | Dateifehler |
| `4` | Bibliotheken |
| `5` | Lexik und Formatierung |
| `6` | Syntax und Grammatik |
| `7` | Typen und Semantik; im erzeugten Programm: Zahl außerhalb des Wertebereichs |
| `8` | Laufzeitfehler |

## Dateifehler

### `FEHLER_DATEI_NICHT_UTF8`

```text
[FEHLER]: <Datei>: Die Datei ist nicht in UTF-8 codiert.
```

Die Datei hat eine andere Codierung, z. B. Latin-1 oder UTF-16. Speichere sie im Texteditor als UTF-8.

Code `200`, Exit-Code `3`.

### `FEHLER_FALSCHER_DATEITYP`

```text
[FEHLER]: Die Datei <Dateiname> besitzt den falschen Dateityp.
```

Der Anfang der Datei zeigt, dass sie keine Textdatei ist, sondern z. B. ein Bild, ein Archiv oder ein Programm.

Code `201`, Exit-Code `3`.

### `FEHLER_DATEI_FEHLT`

```text
[FEHLER]: <Datei>: Die Datei fehlt.
```

Die übergebene Datei existiert nicht oder ist ein Verzeichnis. Prüfe den Pfad.

Code `202`, Exit-Code `3`.

### `FEHLER_EINGEBUNDENE_DATEI_FEHLT`

```text
[FEHLER]: <Datei>: Die Datei sollte in "<Dateiname der Datei, in der ihre Funktionen bzw. Strukturen verwendet werden>" verwendet werden, aber die Datei fehlt.
```

Eine übergebene Bibliothek existiert nicht, wird aber in der genannten Datei eingebunden.

Code `203`, Exit-Code `3`.

### `FEHLER_DATEI_KEINE_LESERECHTE`

```text
[FEHLER]: <Datei>: Die Datei kann durch fehlende Leserechte nicht gelesen werden.
```

Die Datei existiert, darf aber nicht gelesen werden. Prüfe die Rechte der Datei und ihres Ordners.

Code `204`, Exit-Code `3`.

### `FEHLER_AUSGABE_UEBERSCHREIBT_QUELLDATEI`

```text
[FEHLER]: <Datei>: Das Programm kann nicht unter dem Namen einer übergebenen Quelldatei gespeichert werden.
```

Das fertige Programm hieße genauso wie eine Quelldatei und würde sie ersetzen. Wähle mit `--Name` oder `--Ziel` einen anderen Namen oder Ordner.

Code `210`, Exit-Code `3`.

### `FEHLER_AUSGABE_NICHT_GESCHRIEBEN`

```text
[FEHLER]: <Datei>: Das Programm konnte nicht gespeichert werden.
```

Der Zielordner lässt sich nicht anlegen oder beschreiben, der Name gehört einem Ordner, oder der Datenträger ist voll.

Code `211`, Exit-Code `3`.

## Fehler bei Bibliotheken

### `FEHLER_BIBLIOTHEK_NICHT_UEBERGEBEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' wurde für die Kompilierung nicht übergeben, und kann dadurch nicht gefunden werden.
```

Jede eingebundene Bibliothek muss auch auf der Kommandozeile stehen: `deutsch Hauptprogramm.deu Bibliothek.deu`.

Code `300`, Exit-Code `4`.

### `FEHLER_DATEINAME_GLEICH_FUNKTION`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Dateiname <Dateiname> ist gleich wie die Funktion <Funktionsname> der Bibliothek <Bibliothekname>.
```

Ein Dateiname im Quelltext lautet genauso wie eine Funktion einer eingebundenen Bibliothek, z. B. `Multiplikation.Flurina`. Benenne eines von beiden um.

Code `301`, Exit-Code `4`.

### `FEHLER_DATEINAME_GLEICH_STRUKTUR`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Dateiname <Dateiname> ist gleich wie die Struktur <Strukturname> der Bibliothek <Bibliothekname>.
```

Ein Dateiname im Quelltext lautet genauso wie eine Struktur einer eingebundenen Bibliothek. Benenne eines von beiden um.

Code `302`, Exit-Code `4`.

### `FEHLER_NAMENSKONFLIKT_DATEINAME_VARIABLE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Namenskonflikt zwischen Dateiname '<Dateiname>' und qualifiziertem Namen '<Bibliothekname>.<Variablenname>'.
```

Ein Dateiname im Quelltext lautet genauso wie eine Variable einer eingebundenen Bibliothek. Benenne eines von beiden um.

Code `303`, Exit-Code `4`.

### `FEHLER_ZWEI_BIBLIOTHEKEN_GLEICHER_NAME`

```text
[FEHLER]: Es wurden dem Kompiler mit <Datei 1> und <Datei 2> zwei Bibliotheken mit dem gleichen Namen übergeben.
```

Der Name einer Bibliothek ist ihr Dateiname ohne Endung und darf nur einmal vorkommen, auch in verschiedenen Ordnern. Dieselbe Datei darf nicht zweimal übergeben werden.

Code `304`, Exit-Code `4`.

### `FEHLER_MEHRERE_BIBLIOTHEKEN_GLEICHER_NAME`

```text
[FEHLER]: Es wurden dem Kompiler mit <Datei 1>, <Datei 2>, <Datei 3> ... und <Datei n> <Anzahl> Bibliotheken mit dem gleichen Namen übergeben.
```

Wie die vorige Meldung, aber mit mehr als zwei Dateien. Statt der Punkte stehen die weiteren Dateinamen.

Code `305`, Exit-Code `4`.

### `FEHLER_HAUPTPROGRAMM_MEHRFACH_UEBERGEBEN`

```text
[FEHLER]: <Datei>: Das Hauptprogramm konnte nicht aufgelöst werden, da es dem Kompiler <Anzahl> mal übergeben wurde.
```

Die erste Datei ist das Hauptprogramm und darf nicht noch einmal als Bibliothek übergeben werden.

Code `306`, Exit-Code `4`.

### `FEHLER_BIBLIOTHEK_MEHRERE_PFADE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' konnte nicht aufgelöst werden, da die Bibliothek mit <Anzahl> unterschiedlichen Pfaden dem Kompiler übergeben wurde.
```

Eine eingebundene Bibliothek wurde mehrfach übergeben. Es ist nicht klar, welche Datei gemeint ist.

Code `307`, Exit-Code `4`.

### `FEHLER_AUFRUF_UEBER_ZYKLUS`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die <Funktion/Struktur/Variable> '<Name der Funktion/Struktur/Variable>' kann nicht über einen Zyklus aufgerufen werden.
```

Ein Name darf nur einen Bibliotheknamen enthalten. Binde die Bibliothek selbst ein und schreibe `B.Name` statt `A.B.Name`.

Code `308`, Exit-Code `4`.

### `FEHLER_BIBLIOTHEK_NICHT_EINGEBUNDEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' wird in dieser Datei nicht eingebunden.
```

Jede Datei kann nur Bibliotheken verwenden, die sie selbst einbindet: `Das Modul … wird eingebunden.`

Code `309`, Exit-Code `4`.

## Fehler in Lexik und Formatierung

### `FEHLER_ZEICHEN_NICHT_ERLAUBT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Zeichen '<Zeichen>' ist außerhalb eines Strings nicht erlaubt.
```

Außerhalb von Anführungszeichen und Anmerkungen sind nur deutsche Buchstaben, Ziffern, Satzzeichen, Leerraum und Währungssymbole erlaubt.

Code `400`, Exit-Code `5`.

### `FEHLER_VERBOTENES_WORT_ALS_NAME`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, das verbotene <Schlüsselnomen/Wertnomen/Pronomen/Schlüsselwort> '<Name>' als <Variable/Funktion/Struktur> zu verwenden.
```

Das Wort hat in der Sprache eine feste Bedeutung und kann kein Name sein. Wähle einen anderen Namen.

Code `401`, Exit-Code `5`.

### `FEHLER_VERBOTENER_ARTIKEL_ALS_NAME`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den verbotenen Artikel '<Name>' als <Variable/Funktion/Struktur> zu verwenden.
```

Artikel wie `Der` oder `Eine` können keine Namen sein.

Code `402`, Exit-Code `5`.

### `FEHLER_VERBOTENES_WORT_ALS_FELD`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, das verbotene <Schlüsselnomen/Pronomen/Schlüsselwort> '<Name>' als Feld von der Struktur '<Strukturname>' zu verwenden.
```

Das Wort hat eine feste Bedeutung und kann kein Feld einer Struktur sein. Wertnomen wie `Alter` sind als Feld erlaubt.

Code `403`, Exit-Code `5`.

### `FEHLER_VERBOTENER_ARTIKEL_ALS_FELD`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den verbotenen Artikel '<Name>' als Feld von der Struktur '<Strukturname>' zu verwenden.
```

Artikel können keine Felder einer Struktur sein.

Code `404`, Exit-Code `5`.

### `FEHLER_VARIABLENNAME_KLEIN_GESCHRIEBEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Variablenname muss groß geschrieben werden.
```

Namen beginnen mit einem Großbuchstaben: `Anna`, nicht `anna`.

Code `405`, Exit-Code `5`.

### `FEHLER_ZEILENUMBRUCH_IM_SATZ`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ein Satz wird mit einem Zeilenumbruch unterbrochen. Ein Satz muss in einer Zeile stehen.
```

Ein Satz steht in einer Zeile. Nur die Sätze innerhalb von Anführungszeichen dürfen eigene Zeilen haben.

Code `406`, Exit-Code `5`.

### `FEHLER_ZU_VIELE_LEERZEICHEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Hier stehen zu viele Leerzeichen. Erlaubt ist nur ein einzelnes Leerzeichen.
```

Zwischen Wörtern und Sätzen steht genau ein Leerzeichen. Die Stelle zeigt das erste überzählige.

Code `407`, Exit-Code `5`.

### `FEHLER_TABULATOR`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Hier steht ein Tabulator. Erlaubt ist nur ein einzelnes Leerzeichen.
```

Zwischen Wörtern und Sätzen steht ein Leerzeichen, kein Tabulator.

Code `408`, Exit-Code `5`.

### `FEHLER_UNBEKANNTE_ESCAPE_SEQUENZ`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Unbekannte Escape-Sequenz '\<Zeichen>' in Zeichenkette.
```

Hinter einem `\` ist nur ein Zeichen erlaubt, für das es eine Bedeutung gibt. Ein einzelner `\` wird als `\\` geschrieben.

Code `409`, Exit-Code `5`.

## Fehler in Syntax und Grammatik

### `FEHLER_ABSCHLIESSENDER_PUNKT_FEHLT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Fehlender abschließender Punkt '.' am Block- oder Dateiende.
```

Jede Anweisung endet mit einem Punkt, auch die letzte vor einem schließenden Anführungszeichen und die letzte der Datei.

Code `500`, Exit-Code `6`.

### `FEHLER_ZUWEISUNG_OHNE_WERT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, '<Variablenname>' einen Wert zuzuweisen, jedoch fehlt der Wert.
```

Hinter dem Verb fehlt der Wert, z. B. `Anna ist.`

Code `501`, Exit-Code `6`.

### `FEHLER_IMMER_AUSSERHALB_SCHLEIFE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Anweisung 'immer' darf nur innerhalb einer Schleife verwendet werden.
```

`verliert dabei immer …` bedeutet „in jedem Durchlauf“ und braucht deshalb eine Schleife.

Code `502`, Exit-Code `6`.

### `FEHLER_KEIN_FESTER_ENDPUNKT`

```text
[FEHLER]: <Dateiname des Hauptprogramms>: Das Programm besitzt keinen festen Endpunkt.
```

Jedes Hauptprogramm braucht außerhalb von Blöcken den Satz `Das Programm endet hier.`

Code `503`, Exit-Code `6`.

### `FEHLER_PROGRAMMENDE_IN_FUNKTION`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Anweisung 'Das Programm endet hier.' darf nur außerhalb einer Funktion verwendet werden. Innerhalb einer Funktion lautet die Anweisung 'Die Funktion endet hier.'.
```

In einer Funktion heißt der Satz `Die Funktion endet hier.`

Code `504`, Exit-Code `6`.

### `FEHLER_FUNKTIONSENDE_AUSSERHALB_FUNKTION`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Anweisung 'Die Funktion endet hier.' darf nur innerhalb einer Funktion verwendet werden. Außerhalb einer Funktion lautet die Anweisung 'Das Programm endet hier.'.
```

Außerhalb einer Funktion heißt der Satz `Das Programm endet hier.`

Code `505`, Exit-Code `6`.

### `FEHLER_SYNTAX`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Satz ist keine gültige Anweisung. <Grund>
```

Der Satz passt zu keiner bekannten Satzform. Häufig sind Tippfehler im Verb oder ein fehlendes Wort; der Grund steht dahinter.

Code `506`, Exit-Code `6`.

### `FEHLER_ANFUEHRUNGSZEICHEN_NICHT_GESCHLOSSEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Anführungszeichen '<Zeichen>' wird nicht geschlossen.
```

Die Stelle zeigt das öffnende Anführungszeichen. Es muss mit derselben Art geschlossen werden.

Code `507`, Exit-Code `6`.

### `FEHLER_KLAMMER_NICHT_GESCHLOSSEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Klammer '<Zeichen>' wird nicht geschlossen.
```

Die Stelle zeigt die öffnende Klammer. Eine wörtliche Klammer in einem Text wird als `\<` oder `\[` geschrieben.

Code `508`, Exit-Code `6`.

### `FEHLER_SCHLEIFENSTEUERUNG_AUSSERHALB`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Diese Anweisung darf nur innerhalb einer Schleife verwendet werden.
```

Schleifen und Durchgänge lassen sich nur innerhalb einer Schleife abbrechen.

Code `509`, Exit-Code `6`.

### `FEHLER_ANWEISUNG_NUR_IN_FUNKTION`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Diese Anweisung darf nur innerhalb einer Funktion verwendet werden.
```

Die Anweisung, z. B. `gibt … zurück`, ergibt nur in einer Funktion Sinn.

Code `510`, Exit-Code `6`.

### `FEHLER_ANWEISUNG_NUR_AUF_OBERSTER_EBENE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Diese Anweisung darf nur außerhalb von Funktionen, Schleifen und Verzweigungen verwendet werden.
```

Die Anweisung, z. B. das Einbinden eines Moduls, darf in keinem Block stehen.

Code `511`, Exit-Code `6`.

## Fehler bei Typen und Semantik

### `FEHLER_UNBEKANNTER_BEZEICHNER`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Unbekannter Bezeichner '<Name>'; weder Feld noch Variable mit diesem Namen gefunden.
```

Nach einem Pronomen wird zuerst ein Feld und dann eine Variable mit diesem Namen gesucht. Beides gibt es nicht.

Code `600`, Exit-Code `7`.

### `FEHLER_GENITIV_NAME_MIT_S_ANGELEGT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, die Variable '<Name>s' anzulegen, obwohl es schon die Variable '<Name>' gibt. '<Name>s' ist der Genitiv von '<Name>'.
```

`Paul` und `Pauls` können nicht beide Variablen sein, weil `Pauls Alter` das Alter von `Paul` bedeutet.

Code `601`, Exit-Code `7`.

### `FEHLER_GENITIV_NAME_OHNE_S_ANGELEGT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, die Variable '<Name>' anzulegen, obwohl es schon die Variable '<Name>s' gibt. '<Name>s' ist der Genitiv von '<Name>'.
```

Wie die vorige Meldung; hier gab es zuerst die Variable mit `s`.

Code `602`, Exit-Code `7`.

### `FEHLER_PLURAL_SUBJEKT_KEINE_ZWEI_VARIABLEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es konnten keine zwei unterschiedlichen Variablen für das Plural-Subjekt '<die zwei/beide>' gefunden werden.
```

`die zwei` und `beide` beziehen sich auf zwei zuvor genannte Variablen. Nenne die Variablen ausdrücklich.

Code `603`, Exit-Code `7`.

### `FEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ergebnis der Ganzzahlrechnung liegt außerhalb des Wertebereichs.
```

Das Ergebnis ist zu groß oder zu klein für eine Ganzzahl. Das steht schon beim Kompilieren fest.

Code `604`, Exit-Code `7`.

### `FEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ergebnis der Kommazahlrechnung liegt außerhalb des Wertebereichs und würde ±Unendlich werden.
```

Das Ergebnis ist zu groß für eine Gleitkommazahl. Das steht schon beim Kompilieren fest.

Code `605`, Exit-Code `7`.

### `FEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Ganzzahlen geht von '-2^{128}' bis '2^{128} - 1'.
```

Eine geschriebene Ganzzahl ist zu groß oder zu klein.

Code `606`, Exit-Code `7`.

### `FEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Gleitkommazahlen geht von '-1,61 × 10^{78913}' bis '+1,61 × 10^{78913}'.
```

Eine geschriebene Gleitkommazahl ist zu groß oder zu klein.

Code `607`, Exit-Code `7`.

### `FEHLER_TYPWECHSEL_BESTEHENDER_VARIABLE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine bestehende Variable mit dem Typ <Typ der Variable> in einen anderen Typ umzuwandeln <Typ, in den die Variable konvertiert werden sollte>.
```

Eine Variable behält den Typ ihrer ersten Zuweisung und kann z. B. nicht nachträglich zur Liste werden.

Code `608`, Exit-Code `7`.

### `FEHLER_ZU_VIELE_PARAMETER`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Funktion '<Funktionsname>' wurden zu viele Parameter übergeben. Erwartet werden <Anzahl erwartet>, übergeben wurden <Anzahl übergeben>.
```

Der Aufruf enthält mehr Werte, als die Funktion Parameter hat.

Code `609`, Exit-Code `7`.

### `FEHLER_ZU_WENIGE_PARAMETER`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Funktion '<Funktionsname>' wurden zu wenige Parameter übergeben. Erwartet werden <Anzahl erwartet>, übergeben wurden <Anzahl übergeben>.
```

Der Aufruf enthält weniger Werte, als die Funktion Parameter hat.

Code `610`, Exit-Code `7`.

### `FEHLER_FUNKTION_NICHT_VON_PARAMETER_UNTERSCHEIDBAR`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Funktionsname>' in der Bibliothek '<Bibliothekname>' in der Zeile <Zeile der Funktion> kann nicht vom Parameter '<Parametername>' von der Funktion '<Funktionsname>' unterschieden werden.
```

Ein Ausdruck wie `Zug.Bus` kann sowohl die Funktion einer Bibliothek als auch ein Parameter sein. Benenne eines von beiden um.

Code `611`, Exit-Code `7`.

### `FEHLER_TOP_LEVEL_VARIABLE_ERNEUT_DEFINIERT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine Top-Level-Variable noch einmal zu definieren.
```

Ein Parameter oder eine Variable in einem Block trägt den Namen einer Variable, die außerhalb von Blöcken und Funktionen definiert ist.

Code `612`, Exit-Code `7`.

### `FEHLER_WERT_NICHT_IN_LISTE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' ist nicht in der Liste '<Listenname>' enthalten.
```

Der gesuchte Wert kommt in der Liste nicht vor.

Code `613`, Exit-Code `7`.

### `FEHLER_WERT_NICHT_IM_ARRAY`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' ist nicht im Array '<Arrayname>' enthalten.
```

Der gesuchte Wert kommt im Array nicht vor.

Code `614`, Exit-Code `7`.

### `FEHLER_WERT_NICHT_IN_STRUKTUR`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' ist nicht in der Struktur '<Strukturname>' enthalten.
```

Der gesuchte Wert steht in keinem Feld der Struktur.

Code `615`, Exit-Code `7`.

### `FEHLER_EINZELWERT_FUER_STRUKTUR`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Einzelwert kann nicht für Struktur '<Struktur>' verwendet werden; Felder werden erwartet.
```

Einer Struktur kann kein einzelner Wert zugewiesen werden. Gib das Feld an.

Code `616`, Exit-Code `7`.

### `FEHLER_LISTENINDEX_AUSSERHALB`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Listenindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge der Liste>.
```

Die Position gibt es in der Liste nicht. Gezählt wird ab 1.

Code `617`, Exit-Code `7`.

### `FEHLER_ARRAYINDEX_AUSSERHALB`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Arrayindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge des Arrays>.
```

Das Feld oder die Zeile gibt es im Array nicht. Gezählt wird ab 1.

Code `618`, Exit-Code `7`.

### `FEHLER_KEINE_LISTE_ALS_LISTE_UEBERGEBEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Eine Variable, die keine Liste ist, sollte eine Liste übergeben werden.
```

Das Ziel ist eine bestehende Variable, die keine Liste ist.

Code `619`, Exit-Code `7`.

### `FEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der Liste '<Listenname>' den in der Liste nicht existenten Wert '<Wert>' herauszunehmen.
```

Der Wert, der herausgenommen werden soll, kommt in der Liste nicht vor.

Code `620`, Exit-Code `7`.

### `FEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der leeren Liste '<Listenname>' den Wert '<Wert>' herauszunehmen.
```

Aus einer leeren Liste kann kein Wert herausgenommen werden.

Code `621`, Exit-Code `7`.

### `FEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der leeren Liste '<Listenname>' einen Wert herauszunehmen.
```

Eine leere Liste hat keinen letzten Wert.

Code `622`, Exit-Code `7`.

### `FEHLER_TEXT_WENIGER_ALS_NULL_MAL`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, einen Text weniger als null mal auszugeben.
```

Ein Text wird mit einer negativen Zahl multipliziert.

Code `623`, Exit-Code `7`.

### `FEHLER_DIVISION_DURCH_NULL`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Du hast versucht, durch 0 zu teilen.
```

Der Divisor ist 0. Das steht schon beim Kompilieren fest.

Code `624`, Exit-Code `7`.

### `FEHLER_RUECKGABE_OHNE_ERGEBNIS`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, ein Ergebnis zurückzugeben, obwohl in der Funktion kein Ergebnis berechnet wurde.
```

`gibt das Ergebnis zurück` braucht davor eine Rechnung in der Funktion.

Code `625`, Exit-Code `7`.

### `FEHLER_ERGEBNIS_OHNE_RECHNUNG`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, auf das Ergebnis einer Rechnung zuzugreifen, wo noch keine Rechnung ausgeführt wurde.
```

`das Ergebnis`, `diese Summe` usw. brauchen davor eine passende Rechnung.

Code `626`, Exit-Code `7`.

### `FEHLER_MULTIPLIZIERT_DIESE_TEXTE_ZAHL`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Bei „multipliziert diese … Texte“ muss jeder Wert ein Text sein. Der Wert '<Wert>' ist jedoch eine Zahl.
```

Mit `diese … Texte` können nur Texte gemeint sein. Verwende `diese … Zahlen` oder nenne die Werte einzeln.

Code `627`, Exit-Code `7`.

### `FEHLER_GANZE_LISTE_ERHOEHT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte eine ganze Liste erhöht werden. Es kann jedoch nicht die ganze Liste erhöht werden. Gib bitte die Position an, die erhöht werden sollte.
```

Erhöht werden kann nur ein einzelner Wert, z. B. der Wert an Position 2.

Code `628`, Exit-Code `7`.

### `FEHLER_GANZE_LISTE_VERMINDERT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte eine ganze Liste vermindert werden. Es kann jedoch nicht die ganze Liste vermindert werden. Gib bitte die Position an, die vermindert werden sollte.
```

Vermindert werden kann nur ein einzelner Wert, z. B. der Wert an Position 2.

Code `629`, Exit-Code `7`.

### `FEHLER_GANZES_ARRAY_ERHOEHT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte ein ganzes Array erhöht werden. Es kann jedoch nicht das ganze Array erhöht werden. Gib bitte das Feld an, das erhöht werden sollte.
```

Erhöht werden kann nur ein einzelnes Feld des Arrays.

Code `630`, Exit-Code `7`.

### `FEHLER_GANZES_ARRAY_VERMINDERT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte ein ganzes Array vermindert werden. Es kann jedoch nicht das ganze Array vermindert werden. Gib bitte das Feld an, das vermindert werden sollte.
```

Vermindert werden kann nur ein einzelnes Feld des Arrays.

Code `631`, Exit-Code `7`.

### `FEHLER_GANZE_STRUKTUR_ERHOEHT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Strukturvariable '<Name der Variable, die die Struktur ist>' vertritt die Struktur <Strukturname> und sollte als ganzes erhöht werden, was nicht erlaubt ist, da nicht aufgeschlüsselt werden kann, was von der Struktur erhöht werden sollte.
```

Erhöht werden kann nur ein Feld der Struktur, z. B. `Pauls Alter`.

Code `632`, Exit-Code `7`.

### `FEHLER_GANZE_STRUKTUR_VERMINDERT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Strukturvariable '<Name der Variable, die die Struktur ist>' vertritt die Struktur <Strukturname> und sollte als ganzes vermindert werden, was nicht erlaubt ist, da nicht aufgeschlüsselt werden kann, was von der Struktur vermindert werden sollte.
```

Vermindert werden kann nur ein Feld der Struktur, z. B. `Pauls Alter`.

Code `633`, Exit-Code `7`.

### `FEHLER_NICHT_EXISTIERENDE_VARIABLE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird eine nicht existierende Variable aufgerufen.
```

Die Variable gibt es nicht oder sie ist an dieser Stelle nicht sichtbar. Prüfe die Schreibweise und ob sie davor einen Wert erhält.

Code `634`, Exit-Code `7`.

### `FEHLER_ZUFALL_KEINE_GANZZAHL_IM_BEREICH`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine zufällige Ganzzahl zwischen '<Untergrenze>' und '<Obergrenze>' zu wählen, jedoch liegt keine Ganzzahl in diesem Bereich. Die Obergrenze muss um mindestens 2 größer sein als die Untergrenze.
```

Die Grenzen selbst gehören nicht zum Bereich. Zwischen 5 und 6 liegt daher keine Ganzzahl.

Code `635`, Exit-Code `7`.

### `FEHLER_ZUFALL_BEREICH_ZU_SCHMAL`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine zufällige Gleitkommazahl zwischen '<Untergrenze>' und '<Obergrenze>' zu wählen, jedoch ist der Bereich zu schmal. Die Obergrenze muss um mindestens 0,2 größer sein als die Untergrenze.
```

Der Abstand zwischen den Grenzen ist zu klein für eine zufällige Gleitkommazahl.

Code `636`, Exit-Code `7`.

### `FEHLER_LEERE_LISTE_WERT_AUSWAEHLEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der leeren Liste '<Listenname>' einen Wert auszuwählen.
```

Aus einer leeren Liste kann nichts ausgewählt werden.

Code `637`, Exit-Code `7`.

### `FEHLER_UNBEKANNTE_FUNKTION`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' existiert nicht.
```

Eine Funktion mit diesem Namen gibt es in der angesprochenen Datei nicht.

Code `642`, Exit-Code `7`.

### `FEHLER_UNBEKANNTE_STRUKTUR`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Struktur '<Name>' existiert nicht.
```

Eine Struktur mit diesem Namen gibt es in der angesprochenen Datei nicht.

Code `643`, Exit-Code `7`.

### `FEHLER_FUNKTION_VOR_DEFINITION`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' wird aufgerufen, bevor sie definiert wird.
```

Die Definition muss in derselben Datei vor dem Aufruf stehen.

Code `644`, Exit-Code `7`.

### `FEHLER_FUNKTION_DOPPELT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' mit <Anzahl> Parametern ist schon definiert.
```

Funktionen mit gleichem Namen müssen sich in der Anzahl ihrer Parameter unterscheiden.

Code `645`, Exit-Code `7`.

### `FEHLER_STRUKTUR_DOPPELT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Struktur '<Name>' ist schon definiert.
```

Ein Strukturname kann in einer Datei nur einmal definiert werden.

Code `646`, Exit-Code `7`.

### `FEHLER_NAME_MEHRFACH_VERWENDET`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Name '<Name>' wird schon als <Variable/Funktion/Struktur> verwendet.
```

Ein Name kann in einer Datei nicht zugleich Variable, Funktion oder Struktur sein.

Code `647`, Exit-Code `7`.

### `FEHLER_PARAMETER_DOPPELT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Parameter '<Name>' ist schon definiert.
```

Zwei Parameter einer Funktion haben denselben Namen.

Code `648`, Exit-Code `7`.

### `FEHLER_REKURSION_OHNE_ENDE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' ruft sich selbst auf, ohne dass davor eine Bedingung den Aufruf beendet.
```

Vor dem Aufruf der eigenen Funktion muss eine Bedingung stehen, die ihn verhindern kann; sonst endet sie nie.

Code `649`, Exit-Code `7`.

### `FEHLER_FUNKTION_OHNE_ERGEBNIS`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Name>' gibt keinen Wert zurück, der gespeichert werden kann.
```

In der Funktion fehlt `gibt … zurück`; es gibt also nichts zu speichern.

Code `650`, Exit-Code `7`.

### `FEHLER_FALSCHE_FUNKTION_GIBT_ZURUECK`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Aufgerufen wird die Funktion '<Name>', zurückgeben soll das Ergebnis jedoch '<Zurückgebende>'.
```

Hinter `welches … zurückgibt` muss dieselbe Funktion stehen, die aufgerufen wird.

Code `651`, Exit-Code `7`.

### `FEHLER_PARAMETER_UNBEKANNT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Funktionsname>' besitzt keinen Parameter '<Name>'.
```

Der Name hinter `für` ist kein Parameter dieser Funktion.

Code `652`, Exit-Code `7`.

### `FEHLER_PARAMETER_MEHRFACH_UEBERGEBEN`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Dem Parameter '<Name>' der Funktion '<Funktionsname>' wird mehr als ein Wert übergeben.
```

Derselbe Parameter wird mit `für` mehrfach oder zusätzlich über die Reihenfolge belegt.

Code `653`, Exit-Code `7`.

### `FEHLER_REFERENZ_BRAUCHT_VARIABLE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Parameter '<Name>' ist eine Referenz. Übergeben werden muss eine Variable mit dem Typ <Typ>.
```

Die Funktion verändert die übergebene Variable selbst. Ein fester Wert oder ein anderer Typ ist deshalb nicht möglich.

Code `654`, Exit-Code `7`.

### `FEHLER_ANZAHL_WERTE_FALSCH`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Gerechnet werden soll mit <Anzahl erwartet> Werten, vorhanden sind <Anzahl vorhanden>.
```

Die Anzahl in `diese zwei Zahlen` passt nicht zu den vorhandenen Werten.

Code `655`, Exit-Code `7`.

### `FEHLER_FELD_UNBEKANNT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Struktur '<Strukturname>' besitzt kein Feld '<Name>'.
```

Das Feld steht nicht in der Definition der Struktur.

Code `656`, Exit-Code `7`.

### `FEHLER_FELD_DOPPELT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Feld '<Name>' der Struktur '<Strukturname>' wird mehrfach angegeben.
```

Jedes Feld darf nur einmal genannt werden.

Code `657`, Exit-Code `7`.

### `FEHLER_TYP_NICHT_ERLAUBT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ein Wert mit dem Typ <Typ> kann hier nicht verwendet werden. Erwartet wird <Erwartet>.
```

An dieser Stelle passt der Typ nicht, z. B. bei der Ausgabe einer ganzen Struktur.

Code `658`, Exit-Code `7`.

### `FEHLER_KEINE_LISTE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Name>' ist keine Liste.
```

Die Anweisung funktioniert nur mit einer Liste.

Code `659`, Exit-Code `7`.

### `FEHLER_KEIN_ARRAY`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Name>' ist kein Array.
```

Die Anweisung funktioniert nur mit einem Array.

Code `660`, Exit-Code `7`.

### `FEHLER_KEINE_STRUKTUR`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Name>' ist keine Strukturvariable.
```

Die Anweisung funktioniert nur mit einer Strukturvariable.

Code `661`, Exit-Code `7`.

### `FEHLER_ARRAYGROESSE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Größe '<Zahl>' ist für ein Array nicht erlaubt. Erlaubt sind Ganzzahlen ab 1.
```

Ein Array hat mindestens ein Feld; Kommazahlen sind als Größe nicht erlaubt.

Code `662`, Exit-Code `7`.

### `FEHLER_ARRAYDIMENSION`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Array '<Name>' besitzt <eine Dimension/zwei Dimensionen>. Der Zugriff passt nicht dazu.
```

Bei einem Array mit Zeilen müssen Feld und Zeile angegeben werden, bei einem ohne Zeilen nur das Feld.

Code `663`, Exit-Code `7`.

### `FEHLER_KEIN_SUBJEKT`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Wort '<Wort>' bezieht sich auf keine Variable.
```

Vor einem Pronomen muss die Variable genannt worden sein, die gemeint ist.

Code `664`, Exit-Code `7`.

### `FEHLER_OHNE_FRAGE`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: '<Name>' rechnet etwas aus, wurde davor jedoch nichts gefragt.
```

`rechnet es aus` braucht davor eine Frage an diese Variable: `A fragt B: "…"`.

Code `665`, Exit-Code `7`.

### `FEHLER_FRAGE_OHNE_RECHNUNG`

```text
[FEHLER]: <Datei>:<Zeile>:<Spalte>: Aus der Frage geht keine Rechnung hervor.
```

Die Frage enthält kein Wort, das eine Rechnung verlangt, z. B. `zusammen` oder `älter`.

Code `666`, Exit-Code `7`.

## Master-Tabellen und interne Fehler

### `FEHLER_MASTERTABELLE_FEHLT`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' fehlt. Es konnte kein Array für die Zufallszahlen erzeugt werden.
```

Der Kompiler findet eine der beiden Dateien für Zufallszahlen nicht. Installiere ihn neu.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_KEINE_LESERECHTE`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' kann durch fehlende Leserechte nicht gelesen werden. Es konnte kein Array für die Zufallszahlen erzeugt werden.
```

Der Kompiler darf eine der beiden Dateien für Zufallszahlen nicht lesen.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_LEER`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' für die Zufallszahlen ist leer.
```

Eine der beiden Dateien für Zufallszahlen ist leer.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLEN_BEIDE_LEER`

```text
[FEHLER]: Die Dateien für die Zufallszahlen sind leer.
```

Beide Dateien für Zufallszahlen sind leer.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_EINTRAEGE`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält <Anzahl> Einträge, erwartet werden 250001 Einträge. Es konnte kein Array für die Zufallszahlen erzeugt werden.
```

Eine Master-Tabelle hat genau 250001 nicht leere Zeilen.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_FALSCHE_ANZAHL_SPALTEN`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' zu <wenige/viele> Spalten. Erwartet werden 3, vorhanden sind <Anzahl>.
```

Jede Zeile besteht aus Index, Sprung-Index und Wert.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_BUCHSTABE`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' einen Buchstaben anstatt einer Zahl.
```

In der Zeile steht ein Buchstabe, wo eine Zahl stehen muss.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_SONDERZEICHEN`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' ein Sonderzeichen anstatt einer Zahl.
```

In der Zeile steht ein Sonderzeichen, wo eine Zahl stehen muss.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_KOMMAZAHL`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' eine Kommazahl als <Index/Sprung-Index/Wert>, erwartet wird jedoch eine Ganzzahl.
```

An dieser Stelle ist nur eine Ganzzahl erlaubt.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_INDEX_AUSSERHALB`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' einen Index außerhalb des zulässigen Bereichs von 0-250000.
```

Index und Sprung-Index liegen zwischen 0 und 250000.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_GLEITKOMMA_WERT_AUSSERHALB`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_Gleitkommazahl.txt' enthält in der Zeile '<Zeile>' einen Wert außerhalb des zulässigen Bereichs. Der Wert muss größer als 0 und kleiner als 1 sein.
```

Die Werte der Gleitkomma-Tabelle sind Bruchteile zwischen 0 und 1.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_GANZZAHL_WERT_AUSSERHALB`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_Ganzzahl.txt' enthält in der Zeile '<Zeile>' einen Wert außerhalb des zulässigen Bereichs. Der Bereich geht von '0' bis '2^{255} - 1'.
```

Die Werte der Ganzzahl-Tabelle sind nicht negativ und nach oben begrenzt.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_DOPPELTER_INDEX`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' den Index '<Index>', der schon in der Zeile '<Zeile des ersten Vorkommens>' steht.
```

Jeder Index darf nur einmal vorkommen.

Code `1`, Exit-Code `1`.

### `FEHLER_MASTERTABELLE_MEHRERE_ZYKLEN`

```text
[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält mehr als nur einen Zyklus, erwartet wird jedoch nur ein Zyklus durch alle Einträge.
```

Folgt man den Sprung-Indizes, muss man jeden Eintrag genau einmal erreichen.

Code `1`, Exit-Code `1`.

### `FEHLER_INTERN`

```text
[FEHLER]: Interner Fehler des Kompilers: <Grund>
```

Ein Fehler im Kompiler selbst, nicht in deinem Programm. Bitte melde ihn zusammen mit dem Quelltext.

Code `1`, Exit-Code `1`.

## Warnungen des Kompilers

### `WARNUNG_DATEIENDUNG_NICHT_DEU`

```text
[WARNUNG]: Die Datei <Dateiname> besitzt nicht die Endung '.deu'.
```

Die Datei ist eine UTF-8-Textdatei, heißt aber nicht `….deu`. Sie wird trotzdem kompiliert.

### `WARNUNG_ZAHL_MIT_MEHREREN_KOMMAS`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: '<Zahl mit mehreren Kommas>' wird als '<Zahl mit nur einem Komma>' gespeichert.
```

Eine Zahl hat nur ein Dezimalkomma; die weiteren Kommas werden entfernt. Zwischen zwei Zahlen gehört hinter das Komma ein Leerzeichen: `1, 2`.

### `WARNUNG_ZAHL_BEI_HEISST_IN_TEXT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei „heißt“ in einen Text umgewandelt.
```

`heißt` weist immer einen Text zu. Für eine Zahl verwende `ist`.

### `WARNUNG_ZAHL_FUER_WERTNOMEN_IN_TEXT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird für das Wertnomen '<Wertnomen>' in einen Text umgewandelt.
```

Das Nomen passt nur zu Texten (z. B. `Namen`), die Variable enthält aber eine Zahl.

### `WARNUNG_TEXT_FUER_WERTNOMEN_IN_ZAHL`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Der Text '<Wert>' wird für das Wertnomen '<Wertnomen>' in eine Zahl umgewandelt.
```

Das Nomen passt nur zu Zahlen (z. B. `Alter`), die Variable enthält aber einen Text.

### `WARNUNG_VARIABLE_HAT_NOCH_KEINEN_WERT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable <Name> hat hier noch keinen Wert.
```

Die Variable wurde nur deklariert. Verwendet wird der Standardwert ihres Typs (`0`, `0,0` oder leerer Text).

### `WARNUNG_STRING_IN_ZAHL_BYTE_SUMME`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe).
```

Ein Text, der keine Zahl ist, wird wie eine Zahl verwendet. Gerechnet wird mit der Summe seiner UTF-8-Bytes (`"Anna"` ergibt `382`).

### `WARNUNG_STRING_IN_ZAHL`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: String wird implizit in eine Zahl konvertiert.
```

Ein Text wie `"22"` wird als Zahl verwendet.

### `WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, '<Gleitkommazahl>' in die Ganzzahlvariable '<Variablenname>' zu speichern. Es wird der Wert '<Ganzzahlwert nach der Rundung>' in die Variable gespeichert.
```

Die Variable speichert nur ganze Zahlen. Gerundet wird zur nächsten, bei `,5` zur geraden Zahl (`2,5` ergibt `2`, `3,5` ergibt `4`).

### `WARNUNG_UEBERGABEWERT_UMGEWANDELT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Übergabewert '<Wert>' für Parameter '<Parametername>' wird implizit von <Typ des Übergabewerts> nach <Typ des Parameters> umgewandelt.
```

Ein Argument hat einen anderen Typ als der Parameter der Funktion und wird umgewandelt.

### `WARNUNG_PARAMETER_VOR_VERWENDUNG_GESCHRIEBEN`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Parametername>', die der Funktion '<Funktionsname>' übergeben wird, wird geschrieben, bevor der übergebene Wert verwendet wird.
```

Die Funktion überschreibt einen Parameter, bevor sie ihn liest. Der übergebene Wert geht verloren.

### `WARNUNG_ZAHL_BEI_SUCHE_IN_TEXT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei der Suche in einen Text umgewandelt.
```

Gesucht wird eine Zahl in einer Liste oder einem Array aus Texten. Verglichen wird mit der Zahl als Text.

### `WARNUNG_KEINE_LISTE_ALS_LISTE_UEBERGEBEN`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Eine Variable, die keine Liste ist, sollte einer anderen Variable als Liste übergeben werden.
```

Eine Variable mit einem einzelnen Wert wird wie eine Liste weitergegeben.

### `WARNUNG_MIT_TEXTEN_MULTIPLIZIERT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird mit Texten multipliziert.
```

Text mal Zahl wiederholt den Text. Falls Zahlen gemeint waren, lass die Anführungszeichen weg.

### `WARNUNG_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den Text '<Text>' in der Variable '<Variablenname>' '<Gleitkommazahl>' mal zu wiederholen. Der Text wird '<Wert nach der Rundung>' mal wiederholt.
```

Ein Text kann nur ganze Male wiederholt werden; die Anzahl wird gerundet.

### `WARNUNG_TEXTLITERAL_GLEITKOMMAZAHL_MAL_WIEDERHOLT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den Text '<Text>' '<Gleitkommazahl>' mal zu wiederholen. Der Text wird '<Wert nach der Rundung>' mal wiederholt.
```

Wie die vorige Meldung; der Text steht direkt in der Anweisung statt in einer Variable.

### `WARNUNG_ZAHL_BEI_DIESE_TEXTE_IN_TEXT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei „diese … Texte“ in einen Text umgewandelt.
```

Bei `diese … Texte` ist einer der Werte eine Zahl; er wird als Text verwendet.

### `WARNUNG_SATZANFANG_KLEIN`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Der Satz beginnt mit dem kleingeschriebenen Wort '<Wort>'. Ein Satz beginnt mit einem Großbuchstaben.
```

Der Satz wird trotzdem verstanden. Schreibe sein erstes Wort groß.

### `WARNUNG_LISTE_GEMISCHT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Liste '<Listenname>' enthält Werte mit verschiedenen Typen. Alle Werte werden in den Typ <Typ> umgewandelt.
```

Alle Werte einer Liste haben denselben Typ. Ganzzahlen und Gleitkommazahlen werden zu Gleitkommazahlen, mit einem Text wird alles zu Text.

### `WARNUNG_LISTENWERT_UMGEWANDELT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' wird für die Liste '<Listenname>' in den Typ <Typ> umgewandelt.
```

Der hinzugefügte Wert hat einen anderen Typ als die Liste und wird umgewandelt.

### `WARNUNG_FELD_NICHT_INITIALISIERT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Das Feld '<Name>' von '<Variablenname>' erhält keinen Wert und behält den Standardwert.
```

Beim Anlegen einer Strukturvariable fehlt der Wert für ein Feld. Ein Feld `Name` oder `Namen` erhält stattdessen ohne Warnung den Namen der Variable.

### `WARNUNG_SCHLEIFENVARIABLE_NIE_VERAENDERT`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Name>' der Schleifenbedingung wird in der Schleife nie verändert.
```

Ändert sich die Variable nicht, bleibt auch die Bedingung gleich.

### `WARNUNG_ENDLOSSCHLEIFE`

```text
[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Schleife endet nie.
```

Die Bedingung bleibt immer erfüllt, und nichts beendet die Schleife. Anweisungen dahinter werden nie ausgeführt.

## Hinweise des Kompilers

### `HINWEIS_BIBLIOTHEK_LEER`

```text
[HINWEIS]: <Datei>:1:1: Die Bibliothek '<Bibliothekname>' ist leer.
```

Die Bibliothek enthält keine Anweisung. Kompiliert wird trotzdem.

### `HINWEIS_BIBLIOTHEK_NICHT_EINGEBUNDEN`

```text
[HINWEIS]: <Datei>: Die Bibliothek '<Bibliothekname>' wurde übergeben, aber nirgends eingebunden und wird nicht verwendet.
```

Die Bibliothek steht auf der Kommandozeile, aber keine Datei bindet sie ein. Sie hat keine Wirkung.

### `HINWEIS_BIBLIOTHEK_MEHRFACH_EINGEBUNDEN`

```text
[HINWEIS]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' wird in dieser Datei mehrfach eingebunden. Nur die erste Einbindung ist gültig.
```

Eine Einbindung je Datei genügt; die weiteren haben keine Wirkung.

## Laufzeitfehler des erzeugten Programms

### `LAUFZEITFEHLER_GANZZAHL_AUSSERHALB_WERTEBEREICH`

```text
[LAUFZEITFEHLER]: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Ganzzahlen geht von '-2^{128}' bis '2^{128} - 1'.
```

Eine eingegebene Zahl ist zu groß oder zu klein für eine Ganzzahl.

Code `638`, Exit-Code `7`.

### `LAUFZEITFEHLER_GLEITKOMMAZAHL_AUSSERHALB_WERTEBEREICH`

```text
[LAUFZEITFEHLER]: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Gleitkommazahlen geht von '-1,61 × 10^{78913}' bis '+1,61 × 10^{78913}'.
```

Eine eingegebene Zahl ist zu groß oder zu klein für eine Gleitkommazahl.

Code `639`, Exit-Code `7`.

### `LAUFZEITFEHLER_GANZZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH`

```text
[LAUFZEITFEHLER]: Ergebnis der Ganzzahlrechnung liegt außerhalb des Wertebereichs.
```

Das Ergebnis einer Rechnung ist zu groß oder zu klein für eine Ganzzahl.

Code `640`, Exit-Code `7`.

### `LAUFZEITFEHLER_KOMMAZAHLRECHNUNG_AUSSERHALB_WERTEBEREICH`

```text
[LAUFZEITFEHLER]: Ergebnis der Kommazahlrechnung liegt außerhalb des Wertebereichs und würde ±Unendlich werden.
```

Das Ergebnis einer Rechnung ist zu groß für eine Gleitkommazahl.

Code `641`, Exit-Code `7`.

### `LAUFZEITFEHLER_DATEI_NICHT_ANGELEGT`

```text
[LAUFZEITFEHLER]: Die Datei <Dateiname> konnte nicht angelegt werden.
```

Die Datei oder ihr Ordner ließ sich beim Schreiben nicht anlegen.

Code `205`, Exit-Code `3`.

### `LAUFZEITFEHLER_DATEI_NICHT_VORHANDEN`

```text
[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht vorhanden.
```

Die Datei, die gelesen werden soll, gibt es nicht. Relative Pfade gelten ab dem Ordner des Programms.

Code `206`, Exit-Code `3`.

### `LAUFZEITFEHLER_DATEI_KEINE_SCHREIBRECHTE`

```text
[LAUFZEITFEHLER]: In die Datei <Dateiname> kann durch fehlende Schreibrechte nicht geschrieben werden.
```

Die Datei existiert, darf aber nicht verändert werden.

Code `207`, Exit-Code `3`.

### `LAUFZEITFEHLER_DATEI_KEINE_LESERECHTE`

```text
[LAUFZEITFEHLER]: Die Datei <Dateiname> kann durch fehlende Leserechte nicht gelesen werden.
```

Die Datei existiert, darf aber nicht gelesen werden.

Code `208`, Exit-Code `3`.

### `LAUFZEITFEHLER_DATEI_NICHT_UTF8`

```text
[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht in UTF-8 codiert.
```

Die gelesene Datei ist keine UTF-8-Textdatei.

Code `209`, Exit-Code `3`.

### `LAUFZEITFEHLER_WERT_NICHT_IN_LISTE`

```text
[LAUFZEITFEHLER]: Der Wert '<Wert>' ist nicht in der Liste enthalten.
```

Der gesuchte Wert kommt in der Liste nicht vor.

Code `700`, Exit-Code `8`.

### `LAUFZEITFEHLER_WERT_NICHT_IM_ARRAY`

```text
[LAUFZEITFEHLER]: Der Wert '<Wert>' ist nicht im Array enthalten.
```

Der gesuchte Wert kommt im Array nicht vor.

Code `701`, Exit-Code `8`.

### `LAUFZEITFEHLER_WERT_NICHT_IN_STRUKTUR`

```text
[LAUFZEITFEHLER]: Der Wert '<Wert>' ist nicht in der Struktur enthalten.
```

Der gesuchte Wert steht in keinem Feld der Struktur.

Code `702`, Exit-Code `8`.

### `LAUFZEITFEHLER_LISTENINDEX_AUSSERHALB`

```text
[LAUFZEITFEHLER]: Listenindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge der Liste>.
```

Die Position gibt es in der Liste nicht. Gezählt wird ab 1.

Code `703`, Exit-Code `8`.

### `LAUFZEITFEHLER_ARRAYINDEX_AUSSERHALB`

```text
[LAUFZEITFEHLER]: Arrayindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge des Arrays>.
```

Das Feld oder die Zeile gibt es im Array nicht. Gezählt wird ab 1.

Code `704`, Exit-Code `8`.

### `LAUFZEITFEHLER_WERT_NICHT_IN_LISTE_HERAUSNEHMEN`

```text
[LAUFZEITFEHLER]: Es wird versucht, aus einer Liste den in der Liste nicht existenten Wert '<Wert>' herauszunehmen.
```

Der Wert, der herausgenommen werden soll, kommt in der Liste nicht vor.

Code `705`, Exit-Code `8`.

### `LAUFZEITFEHLER_LEERE_LISTE_WERT_HERAUSNEHMEN`

```text
[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste den Wert '<Wert>' herauszunehmen.
```

Aus einer leeren Liste kann kein Wert herausgenommen werden.

Code `706`, Exit-Code `8`.

### `LAUFZEITFEHLER_LEERE_LISTE_LETZTEN_WERT_HERAUSNEHMEN`

```text
[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste einen Wert herauszunehmen.
```

Eine leere Liste hat keinen letzten Wert.

Code `707`, Exit-Code `8`.

### `LAUFZEITFEHLER_TEXT_WENIGER_ALS_NULL_MAL`

```text
[LAUFZEITFEHLER]: Es wird versucht, einen Text weniger als null mal auszugeben.
```

Ein Text wurde mit einer negativen Zahl multipliziert.

Code `708`, Exit-Code `8`.

### `LAUFZEITFEHLER_DIVISION_DURCH_NULL`

```text
[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen.
```

Der Divisor war 0.

Code `709`, Exit-Code `8`.

### `LAUFZEITFEHLER_RUECKGABE_OHNE_ERGEBNIS`

```text
[LAUFZEITFEHLER]: Es wird versucht, ein Ergebnis zurückzugeben, obwohl in der Funktion kein Ergebnis berechnet wurde.
```

Die Funktion sollte ein Ergebnis zurückgeben, hat auf diesem Weg aber keine Rechnung ausgeführt.

Code `710`, Exit-Code `8`.

### `LAUFZEITFEHLER_LEERE_LISTE_WERT_AUSWAEHLEN`

```text
[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste einen Wert auszuwählen.
```

Aus einer leeren Liste kann nichts ausgewählt werden.

Code `711`, Exit-Code `8`.

### `LAUFZEITFEHLER_KEIN_SPEICHER`

```text
[LAUFZEITFEHLER]: Es ist kein Speicher mehr vorhanden.
```

Das Programm braucht mehr Arbeitsspeicher, als vorhanden ist.

Code `712`, Exit-Code `8`.

### `LAUFZEITFEHLER_STAPEL_VOLL`

```text
[LAUFZEITFEHLER]: Es wurden zu viele Funktionen ineinander aufgerufen.
```

Eine Funktion ruft sich selbst zu oft auf.

Code `713`, Exit-Code `8`.

## Warnungen des erzeugten Programms

### `WARNUNG_LAUFZEIT_STRING_IN_ZAHL_BYTE_SUMME`

```text
[WARNUNG]: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe).
```

Wie `WARNUNG_STRING_IN_ZAHL_BYTE_SUMME`, aber der Text stand erst während der Ausführung fest.

### `WARNUNG_LAUFZEIT_STRING_IN_ZAHL`

```text
[WARNUNG]: String wird implizit in eine Zahl konvertiert.
```

Wie `WARNUNG_STRING_IN_ZAHL`, aber der Text stand erst während der Ausführung fest.

### `WARNUNG_LAUFZEIT_GLEITKOMMAZAHL_ALS_GANZZAHL`

```text
[WARNUNG]: Es wird versucht, '<Gleitkommazahl>' als Ganzzahl zu speichern. Es wird der Wert '<Ganzzahlwert nach der Rundung>' gespeichert.
```

Wie `WARNUNG_GLEITKOMMAZAHL_IN_GANZZAHLVARIABLE`, aber der Wert stand erst während der Ausführung fest.

### `WARNUNG_LAUFZEIT_TEXT_GLEITKOMMAZAHL_MAL_WIEDERHOLT`

```text
[WARNUNG]: Es wird versucht, den Text '<Text>' '<Gleitkommazahl>' mal zu wiederholen. Der Text wird '<Wert nach der Rundung>' mal wiederholt.
```

Ein Text wird mit einer Gleitkommazahl multipliziert; die Anzahl wird gerundet.

## Hinweise des erzeugten Programms

### `HINWEIS_EINGABE_LEER`

```text
[HINWEIS]: Die Eingabe ist leer.
```

Es wurde nichts eingegeben. Die Variable erhält `0`, `0,0` oder einen leeren Text.

### `HINWEIS_EINGABEDATEI_LEER`

```text
[HINWEIS]: Die Datei <Dateiname> ist leer.
```

Die Eingabe stammt aus einer Datei, die keine weitere Zeile enthält.

### `HINWEIS_EINGABEDATEI_NAME_NICHT_ERMITTELBAR`

```text
[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden.
```

Wie die vorige Meldung, aber der Name der Datei ist nicht bekannt oder sie wurde gelöscht. `<Dateiname>` steht hier wörtlich im Text.

### `HINWEIS_EINGABE_KEINE_ZAHL`

```text
[HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die Zahl <Wert> umgewandelt.
```

Gefragt war eine Zahl. Statt des eingegebenen Texts wird die Summe seiner UTF-8-Bytes verwendet.
