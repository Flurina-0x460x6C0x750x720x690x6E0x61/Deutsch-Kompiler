# Technische Projektspezifikation: Deutsch-Kompiler (Core Engine)

## 1. Einführung und Geltungsbereich

### 1.1 Versionierung und Kompatibilität

- **REQ-VER-01 (Semantische Versionierung):** Spezifikation, Sprachstandard (`.deu`) und Kompiler-Releases folgen **Semantic Versioning (`MAJOR.MINOR.PATCH`)**:
  - **MAJOR:** Breaking Changes an Grammatik (EBNF), Schlüsselwörtern, Typ-/Speichersemantik oder CLI-Flags.
  - **MINOR:** Rückwärtskompatible Erweiterungen (neue Sprachkonstrukte, zusätzliche Verben/Einheiten, neue Warnungen).
  - **PATCH:** Fehlerbehebungen, Klarstellungen in der Spezifikation und interne Optimierungen ohne Änderung der Sprache.
- **REQ-VER-02 (Startversion):** Der Kompiler startet mit der Version `0.1.0`. Die Version `1.0.0` wird vergeben, sobald alle vom Projektverantwortlichen selbst geschriebenen Referenzprogramme das erwartete Ergebnis liefern: Gültige Referenzprogramme werden erfolgreich und korrekt kompiliert, und Referenzprogramme, deren Kompilierung fehlschlagen soll, werden mit den erwarteten Fehlern abgewiesen. Alle Beispiele aus Abschnitt 6 und die Plural-Subjekte (REQ-LEX-09) gehören zum Umfang vor `1.0.0`.

### 1.2 Begleitdokumente und Lesart

- `Synonyme.md` – verbindliche Liste der zulässigen Alternativen (Synonyme) je Operation und der Wertnomen-Kategorien (REQ-LEX-08, REQ-SYN-10). Alle Phrasen der EBNF (Abschnitt 3.2) sind dort aufgeführt.
- `Fehlermeldungen.md` – Dokumentation aller Fehler, Warnungen und Hinweise mit ihrer Bedeutung (NFR-03). Wird mit der Implementierung erstellt.
- `include/deutsch/diagnose/Fehlermeldungen.hpp` – Texte aller Fehler, Warnungen, Hinweise und Laufzeitfehler (NFR-03).
- `include/deutsch/diagnose/Fehlercodes.hpp` – interne Fehlercodes und Exit-Codes (NFR-04).
- `Mastertabelle_Ganzzahl.txt`, `Mastertabelle_Gleitkommazahl.txt` – Master-Tabellen des Zufallsgenerators (REQ-SEM-03). Sie werden bei der Installation als Textdateien mitgeliefert.
- `Blacklist.txt` – Liste der Namen, die bei der automatischen Vergabe von Parameternamen übersprungen werden (REQ-SYN-07); ein Name je Zeile.
- Header-Datei der Fehlercodes – siehe NFR-04.

---

## 2. Präprozessierung & Datei-Validierung (Pre-Flight Pipeline)
Bevor der Lexer den Quelltext verarbeitet, durchläuft jede Eingabedatei eine strikte Validierungs-Pipeline.

**Kompiler-Aufrufe:**
Kompilierung:
```bash
deutsch <Hauptprogramm.deu> [<Bibliothek1.deu> ... <BibliothekN.deu>] [--Ziel, -z <Zielordner>] [--Name, -n <Name>]
```

Hilfeabfrage:
```bash
deutsch --Hilfe
```
```bash
deutsch -h
```

Versionsabfrage:
```bash
deutsch --Version
```
```bash
deutsch -v
```

### 2.0 Kommandozeile

* REQ-CLI-01 (Reihenfolge der Dateien): Die erste übergebene Datei ist immer das Hauptprogramm. Alle weiteren Dateien sind Bibliotheken; ihre Reihenfolge auf der Kommandozeile ist nicht relevant, außer für die Verarbeitung der Dateien eines Zyklus (REQ-MOD-10).
  * Relative Pfade, die dem Kompiler auf der Kommandozeile übergeben werden (Hauptprogramm, Bibliotheken, `--Ziel`/`-z`), gelten ab dem Arbeitsverzeichnis, in dem der Kompiler aufgerufen wird.
  * Das Hauptprogramm fehlt nur dann, wenn dem Kompiler gar keine Quelldateien übergeben werden, weil er ohne Parameter oder nur mit Optionen aufgerufen wird; sonst zählt immer die erste übergebene Datei als Hauptprogramm. Werden keine Quelldateien übergeben, gilt das als fehlende Argumente: Der Hilfetext wird ausgegeben, und der Kompiler endet mit dem Exit-Code `2` (REQ-CLI-03). Ausgenommen sind `--Hilfe`/`-h` und `--Version`/`-v`, die keine Quelldatei benötigen (REQ-CLI-03, REQ-CLI-04).
* REQ-CLI-02 (Optionen): Optionen sind case-sensitiv und werden exakt in der angegebenen Schreibweise erkannt: `--Hilfe`/`-h`, `--Version`/`-v`, `--Ziel`/`-z <Zielordner>`, `--Name`/`-n <Name>`.
* REQ-CLI-03 (Hilfetext): Bei `--Hilfe`, `-h` sowie bei falschen oder fehlenden Argumenten wird folgender Text ausgegeben:
```text
Kompilierung:
deutsch <Hauptprogramm.deu> [<Bibliothek1.deu> ... <BibliothekN.deu>]
        [--Ziel, -z <Zielordner>]
        [--Name, -n <Name>]

Das Programm und die Bibliothek müssen eine in UTF-8 codierte Textdatei sein.

Hilfeabfrage:
deutsch --Hilfe

deutsch -h


Versionsabfrage:
deutsch --Version

deutsch -v
```
  * Bei falschen oder fehlenden Argumenten endet der Kompiler mit dem Exit-Code `2` (CLI- und Aufruffehler, NFR-04). Werden dem Kompiler keine Quelldateien übergeben (REQ-CLI-01), wird außer dem Hilfetext keine Meldung ausgegeben, da der Hilfetext den Aufruf erklärt.
  * Bei ausdrücklichem `--Hilfe`/`-h` liegt kein Fehler vor; der Kompiler endet mit dem Exit-Code `0`.
* REQ-CLI-04 (Versionsausgabe): `--Version` und `-v` geben ausschließlich die Versionsnummer in der Form `<Major Update>.<Minor Update>.<Bugfix>` aus.
* REQ-CLI-05 (Ausgabe): Der Kompiler erzeugt genau ein ausführbares Programm. Übergebene Bibliotheken werden nicht zu eigenen Bibliotheksdateien kompiliert, sondern in dieses eine Programm integriert (REQ-MOD-09).
  * Name: standardmäßig der Dateiname des Hauptprogramms ohne Endung (`deutsch Hauptprogramm.deu Multiplikation.deu` $\rightarrow$ `Hauptprogramm`); änderbar mit `--Name`/`-n`.
  * Ort: standardmäßig das Verzeichnis, in dem der Kompiler aufgerufen wird; änderbar mit `--Ziel`/`-z`.

### 2.1 Dateiendungs-Prüfung & Bibliotheks-Reihenfolge
* REQ-FILE-01 (Endung .deu): Der Kompiler prüft, ob die Zieldatei die Dateiendung .deu besitzt. Die Groß-/Kleinschreibung der Endung ist irrelevant (`.deu`, `.DEU`, `.Deu` sind gültig).
* REQ-FILE-02 (Fallback für Fremdendungen): Besitzt eine Datei eine abweichende Endung oder keine Endung, wird geprüft, ob es sich um eine valide UTF-8-kodierte Textdatei handelt.
  * Ergebnis: Ausgabe der Warnung `[WARNUNG]: Die Datei <Dateiname> besitzt nicht die Endung '.deu'.` und Fortsetzung der Kompilierung. Die Warnung hängt nicht von einer Zeile ab, da die Endung zum Dateinamen gehört; der Dateiname steht deshalb im Text (NFR-03).
* REQ-FILE-03 (Abhängigkeitsgraph): Über `Das Modul <Bibliothekname> wird eingebunden.` bzw. `Das Modul <Bibliothekname> wird aufgerufen.` (und die Synonyme aus `Synonyme.md`) definierte Abhängigkeiten werden als gerichteter Graph erfasst. Enthält der Graph keinen Zyklus, ergibt seine topologische Sortierung die Kompilierreihenfolge. Zyklische Einbindungen sind erlaubt (REQ-MOD-10); die Dateien eines Zyklus werden in der Reihenfolge verarbeitet, in der sie auf der Kommandozeile stehen.

### 2.2 Integritäts- und Codierungsprüfung

* REQ-FILE-04 (Zeichenkodierung): Dateien, die nicht im UTF-8-Format vorliegen, sind ein Fehler – unabhängig von ihrer Endung. UTF-16, UTF-32 und andere Kodierungen gelten als falsche Codierung. Der Kompiler beendet sich ordnungsgemäß (alle geöffneten Dateien werden geschlossen) und gibt vorher eine Meldung mit dem Dateinamen aus.
  * Abbruch bei Dateifehlern: Ein Dateifehler (REQ-FILE-04 bis REQ-FILE-08) bricht den Kompiler nicht sofort ab. Es werden alle übergebenen Dateien geprüft und ihre Fehler gesammelt (NFR-03). Dateien ohne Dateifehler werden auch geparst; ihre Fehler werden mit ausgegeben, damit ein Dateifehler in einer anderen Datei nicht verhindert, dass weitere, unabhängig prüfbare Fehler gefunden werden. Erst danach bricht der Kompiler ab; solange Fehler vorliegen, wird kein ausführbares Programm erzeugt.
  * Fehlerausgabe: Falsche Codierung (mit Dateinamen). Die Angabe der erkannten Codierung ist nicht vorgeschrieben. Text: `[FEHLER]: <Datei>: Die Datei ist nicht in UTF-8 codiert.` (Format für Meldungen ohne Stelle im Quelltext, NFR-03)
  * Das gilt für das Hauptprogramm und für jede übergebene Bibliothek, auch wenn sie von keiner anderen Datei eingebunden wird.
* REQ-FILE-05 (Mime-Type / Binärschutz): Die Binärprüfung erfolgt **vor** der UTF-8-Prüfung.
  * Geprüft werden die ersten 100 Bytes der Datei. Sie werden mit den gängigen Magic Bytes (Dateisignaturen) verglichen; jede Prüfung verwendet nur die dafür nötigen Bytes aus diesen 100 Bytes.
  * Passt eine Signatur, wird die Datei als falscher Dateityp abgewiesen; der Kompiler bricht nach der Prüfung aller Dateien sauber ab (REQ-FILE-04). Fehlerausgabe: `[FEHLER]: Die Datei <Dateiname> besitzt den falschen Dateityp.`; die Angabe des erkannten Dateityps ist nicht vorgeschrieben. Der Fehler hängt nicht von einer Zeile ab, da der Dateityp eine Eigenschaft der Datei ist; der Dateiname steht deshalb im Text (NFR-03).
  * Passt keine Signatur, wird die vollständige Datei auf gültiges UTF-8 geprüft (REQ-FILE-04) und danach als Ganzes geparst. Die ersten 100 Bytes dienen nur dem Vergleich mit den Magic Bytes; ein Anfangsstück der Datei wird nicht vorab geparst. `[FEHLER]: Die Datei <Dateiname> besitzt den falschen Dateityp.` gibt es nur, wenn die Magic Bytes passen.
  * Wird eine Klammer oder ein Anführungszeichen bis zum Dateiende nicht geschlossen, ist das ein Syntaxfehler an der Position der öffnenden Klammer bzw. des öffnenden Anführungszeichens (wie REQ-LEX-03). Enthält die Datei außerdem Zeichen, die es im Deutschen nicht gibt, werden beide Fehler gemeldet: der Fehler für jedes fremde Zeichen und der Syntaxfehler an der öffnenden Klammer.
  * Zeichen, die es im Deutschen nicht gibt: Außerhalb von Strings und Anmerkungen sind in der ganzen Datei nur die Buchstaben `A`–`Z`, `a`–`z`, `Ä`, `Ö`, `Ü`, `ä`, `ö`, `ü`, `ß`, `ẞ`, Ziffern, Satzzeichen, Leerraum und Währungssymbole erlaubt; innerhalb von Strings – dazu gehören die String-Literale aller Ausgaben (REQ-SEM-01) – und in Anmerkungen (REQ-LEX-07) ist jedes Zeichen erlaubt.
    * Erkennen die Magic Bytes einen anderen Dateityp, gilt `[FEHLER]: Die Datei <Dateiname> besitzt den falschen Dateityp.`; zeigt eine Byte Order Mark (BOM) für UTF-16 oder UTF-32 am Dateianfang schon vor der Prüfung, dass die Codierung falsch ist, gilt der Fehler aus REQ-FILE-04 (mit „Metadaten“ sind nur diese Byte Order Marks gemeint).
    * Liegt keiner dieser beiden Fehler vor, wird jedes andere Zeichen außerhalb von Strings und Anmerkungen als Fehler gemeldet, unabhängig von der übrigen Syntax der Datei; die Kompilierung wird verhindert. Text: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Zeichen '<Zeichen>' ist außerhalb eines Strings nicht erlaubt.` (NFR-03)
* REQ-FILE-06 (Byte Order Mark): Ein UTF-8-BOM wird akzeptiert und vor der weiteren Verarbeitung übersprungen.
* REQ-FILE-07 (Nicht vorhandene und unlesbare Dateien):
  * Eine übergebene Datei, die nicht existiert, ist ein Fehler – beim Hauptprogramm wie bei jeder Bibliothek, auch wenn die Bibliothek von keiner anderen Datei eingebunden wird. Dasselbe gilt, wenn statt einer Datei ein Verzeichnis übergeben wird. Der Fehler wird wie alle anderen Fehler gesammelt (NFR-03).
    * Fehlertext: `[FEHLER]: <Datei>: Die Datei fehlt.`
    * Wird die fehlende Datei von einer anderen Datei eingebunden (`Das Modul ... wird eingebunden.`), nennt der Text auch diese Datei: `[FEHLER]: <Datei>: Die Datei sollte in "<Dateiname der Datei, in der ihre Funktionen bzw. Strukturen verwendet werden>" verwendet werden, aber die Datei fehlt.`
    * `<Datei>` ist in beiden Texten der Dateiname der fehlenden Datei (Format für Meldungen ohne Stelle im Quelltext, NFR-03). „Verwendet“ bedeutet: Die Datei wird eingebunden.
  * Eine übergebene Datei, die wegen fehlender Leserechte nicht gelesen werden kann, ist ein Fehler – beim Hauptprogramm wie bei jeder Bibliothek, auch wenn die Bibliothek von keiner anderen Datei eingebunden wird: `[FEHLER]: <Datei>: Die Datei kann durch fehlende Leserechte nicht gelesen werden.`
  * Fehlende Schreibrechte auf Quelldateien (Hauptprogramm und Bibliotheken) werden ignoriert, da der Kompiler die Quelldateien nur liest.
* REQ-FILE-08 (Leere Dateien):
  * Eine Datei ist leer, wenn sie 0 Bytes groß ist oder nur Leerraum enthält. Eine Datei ohne Anweisung, die nur Anmerkungen (REQ-LEX-07) oder nur einen UTF-8-BOM (REQ-FILE-06) enthält, gilt ebenfalls als leer.
  * Eine leere Bibliothek ist für sich kein Fehler. Ein Fehler entsteht erst, wenn auf eine Funktion oder Struktur verwiesen wird, die in dieser Datei existieren müsste. Allgemein gilt: Jeder Verweis auf eine nicht existierende Funktion oder Struktur ist ein Fehler.
  * Eine leere Bibliothek erzeugt einen Hinweis; die Kompilierung wird fortgesetzt. Text: `[HINWEIS]: <Datei>:1:1: Die Bibliothek '<Bibliothekname>' ist leer.` `<Datei>` ist der Dateiname, `<Bibliothekname>` der Bibliothekname (REQ-MOD-01).
  * Wird die leere Bibliothek übergeben, aber nirgends eingebunden, erscheint zusätzlich der Hinweis aus REQ-MOD-03. Die beiden Hinweise haben unterschiedliche Ursachen und werden nicht zusammengelegt.
  * Ein leeres Hauptprogramm ist ein Fehler; es wird kein ausführbares Programm erzeugt. Eine eigene Meldung dafür gibt es nicht: Einem leeren Hauptprogramm fehlt die Anweisung `Das Programm endet hier.`, und es gilt der Fehler für den fehlenden Endpunkt (REQ-SEM-07).

### 2.3 Bibliotheken

* REQ-MOD-01 (Bibliothekname): Der Bibliothekname entspricht dem Dateinamen ohne Endung (analog zu Python): `Multiplikation.deu` $\rightarrow$ `Das Modul Multiplikation wird eingebunden.` Reservierte Wörter sind als Bibliotheknamen erlaubt (REQ-LEX-01).
* REQ-MOD-02 (Übergabepflicht): Eingebundene Bibliotheken müssen auf der Kommandozeile übergeben werden.
  * Wird eine eingebundene Bibliothek nicht übergeben, ist schon die Einbindung ein Fehler, auch wenn nichts aus dieser Bibliothek verwendet wird; Datei, Zeile und Spalte der Einbindung stehen vor dem Text (NFR-03): `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' wurde für die Kompilierung nicht übergeben, und kann dadurch nicht gefunden werden.`
* REQ-MOD-03 (Nicht verwendete Bibliothek): Wird eine Bibliothek übergeben, aber nirgends eingebunden, gibt der Kompiler einen Hinweis aus und verfährt so, als wäre sie nicht übergeben worden. Text: `[HINWEIS]: <Datei>: Die Bibliothek '<Bibliothekname>' wurde übergeben, aber nirgends eingebunden und wird nicht verwendet.` `<Datei>` ist der Dateiname, `<Bibliothekname>` der Bibliothekname (REQ-MOD-01). Ist die Bibliothek außerdem leer, erscheint dieser Hinweis zusätzlich zum Hinweis aus REQ-FILE-08.
* REQ-MOD-04 (Mehrfache Einbindung):
  * Wird dieselbe Bibliothek in mehreren Dateien eingebunden, stellt der Kompiler (nach dem Prinzip von Include-Guards in C/C++) unsichtbar für den Benutzer sicher, dass ihre Definitionen nur einmal im Programm vorhanden sind.
  * Wird dieselbe Bibliothek in derselben Datei mehrfach eingebunden, ist nur die erste Einbindung gültig. Zu jeder weiteren Einbindung wird ein Hinweis ausgegeben; bezieht sie sich eindeutig auf dieselbe Datei, hat sie keine weitere Auswirkung auf die Kompilierung.
* REQ-MOD-05 (Export und qualifizierter Zugriff):
  * Aus einer Bibliothek werden Funktionen, Strukturen und Top-Level-Variablen exportiert. Top-Level-Variablen einer Bibliothek: REQ-SYN-08.
  * Exportierte Namen werden nicht in den globalen Namensraum importiert, sondern qualifiziert angesprochen: `<Bibliothekname>.<Funktions-, Struktur- oder Variablenname>` (Punkt ohne Whitespace).
  * Funktionen anderer Bibliotheken werden ausschließlich mit dem voll qualifizierten Namen angesprochen, auch am Ende von `… welches <Funktion> zurückgibt` (Beispiel 25: `Emma übergibt Multiplikation.Flurina …`).
  * Funktionen der eigenen Datei werden unqualifiziert aufgerufen (in `Multiplikation.deu`: `Paul übergibt Flurina …`).
  * Jede Datei spricht nur Bibliotheken an, die sie selbst einbindet, und immer über `<Bibliothekname>.<Name>`. Bindet das Hauptprogramm `A` ein und `A` bindet `B` ein, erreicht das Hauptprogramm eine Funktion aus `B` nur, wenn es `B` selbst einbindet, und dann über `B.<Funktionsname>`. `A.B.<Funktionsname>` ist ein Fehler, auch wenn `A` und `B` keinen Zyklus bilden; es gilt die Meldung aus REQ-MOD-10.
  * Lexikalische Unterscheidung zu Dateinamen: Eine Folge `<Bibliothekname>.<Funktions-, Struktur- oder Variablenname>` ist ein qualifizierter Name (REQ-LEX-05). Eine Datei wie `Multiplikation.txt` bei eingebundener Bibliothek `Multiplikation` ist zulässig und führt zu keiner Meldung, da die Endung sie eindeutig vom qualifizierten Namen unterscheidet.
  * Namenskonflikt: Ergibt ein im Quelltext fest angegebener Dateiname `<Dateiname>.<Endung>` denselben Text wie `<Bibliothek>.<Funktion>`, `<Bibliothek>.<Struktur>` oder `<Bibliothek>.<Variablenname>` einer eingebundenen Bibliothek (z. B. Datei `Multiplikation.Flurina`, wenn die Bibliothek `Multiplikation` die Funktion oder Struktur `Flurina` besitzt), ist das ein Fehler zur Compilezeit (Namenskonflikt). Voraussetzung ist, dass der Teil vor dem Punkt dem Bibliotheknamen gleicht. Meldungstexte:
    * Funktion: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Dateiname <Dateiname> ist gleich wie die Funktion <Funktionsname> der Bibliothek <Bibliothekname>.`
    * Struktur: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Dateiname <Dateiname> ist gleich wie die Struktur <Strukturname> der Bibliothek <Bibliothekname>.`
    * Top-Level-Variable: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Namenskonflikt zwischen Dateiname '<Dateiname>' und qualifiziertem Namen '<Bibliothekname>.<Variablenname>'.`
    * `<Datei>:<Zeile>:<Spalte>` ist in allen drei Texten die Stelle, an der der Dateiname im Quelltext steht (NFR-03). `<Bibliothekname>` ist der Name der eingebundenen Bibliothek (REQ-MOD-01).
    * Der Fehler gilt auch, wenn der Dateiname als Pfad geschrieben ist. Ein `./` am Anfang eines Pfads bedeutet „im selben Ordner“ und wird vor dem Vergleich entfernt, aber nur am Anfang des Pfads: `./Multiplikation.Flurina` kollidiert genauso wie `Multiplikation.Flurina`.
    * In der Meldung steht der Dateiname bzw. Pfad so, wie er im Quelltext steht.
  * Funktions- und Bibliotheknamen werden bei der Kompilierung so umbenannt (Name Mangling), dass sie im erzeugten Programm nicht mehr im Klartext vorkommen. Dateinamen, die erst zur Laufzeit übergeben werden (z. B. aus einer Variable oder Eingabe), gibt es in der Erstversion nicht; Dateinamen stehen immer fest im Quelltext (EBNF `file_ref`).
* REQ-MOD-06 (Marker und Export): Funktionen, Strukturen und Top-Level-Variablen, die nach dem Marker `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` definiert werden, werden nicht an einbindende Programme weitergegeben. Wird die Datei als Bibliothek verwendet, wird der Code nach dem Marker nicht kompiliert (er erscheint nicht im erzeugten Programm).
* REQ-MOD-07 (Namenskollisionen und doppelte Übergabe):
  * Durch die Qualifizierung kollidieren Funktionen, Strukturen und Top-Level-Variablen einer Bibliothek nicht mit gleichnamigen Variablen oder Funktionen des einbindenden Programms (z. B. `A.Flurina` und eine Funktion `Flurina` im Hauptprogramm mit gleichen Parametern).
  * Jede übergebene Datei wird unter ihrem Bibliotheknamen angesprochen (REQ-MOD-01). Wird eine Bibliothek doppelt übergeben, ist das immer ein Fehler. Doppelt übergeben ist eine Bibliothek, wenn zwei verschiedene übergebene Dateien denselben Bibliotheknamen haben oder wenn dieselbe Datei mehrfach übergeben wird (auch einmal mit relativem und einmal mit absolutem Pfad). Welche Meldung erscheint, hängt davon ab, ob die Bibliothek eingebunden wird; es erscheint nur eine der beiden:
    * Wird die doppelt übergebene Bibliothek nirgends eingebunden: `[FEHLER]: Es wurden dem Kompiler mit <Datei 1> und <Datei 2> zwei Bibliotheken mit dem gleichen Namen übergeben.` Der Fehler betrifft keine einzelne Datei; statt eines Dateinamens vor dem Text stehen die Dateinamen der beiden Dateien im Text, ohne Bibliotheknamen (NFR-03). `<Datei 1>` und `<Datei 2>` sind die Dateinamen so, wie sie dem Kompiler übergeben wurden, in der Reihenfolge der Übergabe, auch wenn beide gleich sind (dieselbe Datei zweimal übergeben). Wurden mehr als zwei Dateien mit demselben Bibliotheknamen übergeben, erscheint eine einzige Meldung, die alle Dateien nennt, durch Kommas getrennt und die letzte mit „und“ angeschlossen: `[FEHLER]: Es wurden dem Kompiler mit <Datei 1>, <Datei 2>, <Datei 3> ... und <Datei n> <Anzahl> Bibliotheken mit dem gleichen Namen übergeben.` Die Punkte stehen für die weiteren Dateinamen; `<Anzahl>` ist die Zahl der Dateien als Zahlwort bis `zwölf`, darüber in Ziffern (`… mit A.deu, x/A.deu und y/A.deu drei Bibliotheken mit dem gleichen Namen übergeben.`).
    * Wird die doppelt übergebene Bibliothek irgendwo eingebunden: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Bibliothek '<Bibliothekname>' konnte nicht aufgelöst werden, da die Bibliothek mit <Anzahl> unterschiedlichen Pfaden dem Kompiler übergeben wurde.` `<Anzahl>` ist die Zahl der übergebenen Dateien mit diesem Bibliotheknamen, als Zahlwort bis `zwölf`, darüber in Ziffern (bei zwei Dateien `… mit zwei unterschiedlichen Pfaden …`, bei drei `… mit drei unterschiedlichen Pfaden …`); sie stimmt mit der Anzahl im Fehler ohne Einbindung überein. Datei, Zeile und Spalte sind die der Einbindung (NFR-03); die Meldung erscheint an jeder Einbindung dieser Bibliothek, damit jede betroffene Stelle sichtbar ist. Der Text gilt auch, wenn dieselbe Datei mehrfach mit demselben Pfad übergeben wurde; jede Übergabe zählt für `<Anzahl>` mit. Der Fehler mit den gleichnamigen Bibliotheken erscheint dann nicht.
    * Ist die mehrfach übergebene Datei das Hauptprogramm (die erste übergebene Datei), lautet der Text: `[FEHLER]: <Datei>: Das Hauptprogramm konnte nicht aufgelöst werden, da es dem Kompiler <Anzahl> mal übergeben wurde.` `<Anzahl>` ist die Zahl der Übergaben dieser Datei, als Zahlwort bis `zwölf`, darüber in Ziffern (`… da es dem Kompiler zwei mal übergeben wurde.`, `… drei mal …`). `<Datei>` ist der absolute Pfad der Datei. Zeile und Spalte stehen nicht vor dem Text, da der Fehler beim Aufruf des Kompilers entsteht und nicht im Programmcode (NFR-03). Es erscheint nur diese eine Meldung, auch wenn das Hauptprogramm mehr als zweimal übergeben wird; die Anzahl steht im Text.
* REQ-MOD-08 (Ausführung): Ausgeführt wird ausschließlich der Top-Level-Code des Hauptprogramms (der ersten übergebenen Datei), vor und nach dem optionalen Marker `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.`. Top-Level-Code von Bibliotheken wird nie ausgeführt; Bibliotheken liefern Funktionen, Strukturen und Top-Level-Variablen (REQ-MOD-05). Beispiel 24: Bei `deutsch Hauptprogramm.deu Multiplikation.deu` wird nur `Emma übergibt …` ausgeführt, bei `deutsch Multiplikation.deu Hauptprogramm.deu` nur `Paul übergibt …`. Nach dem Marker dürfen auch Funktions- und Strukturdefinitionen stehen. Diese werden jedoch nicht dem Hauptprogramm übergeben. Wert der Top-Level-Variablen einer Bibliothek: REQ-SYN-08. Das Hauptprogramm endet an der Anweisung `Das Programm endet hier.`; der Text dahinter wird ignoriert (REQ-SEM-07).
* REQ-MOD-09 (Gesamtprogramm): Der Kompiler analysiert zuerst das Hauptprogramm (eingebundene Bibliotheken, verwendete Funktionen), danach jede Bibliothek, und erzeugt aus allen Teilen eine einzige ausführbare Binärdatei. Funktionsaufrufe werden zu Sprüngen bzw. Aufrufen innerhalb dieser Binärdatei. Einzelne Bibliotheken dürfen während der Kompilierung intern als Objektdateien vorgehalten werden; diese Objektdateien werden jedoch nicht gespeichert, nach der Kompilierung bleibt nur das ausführbare Programm zurück (REQ-CLI-05, NFR-01).
* REQ-MOD-10 (Zyklische Einbindungen): Zyklische Einbindungen sind erlaubt (z. B. `A` bindet `B` ein und `B` bindet `A` ein), da `A` Funktionen aus `B` benötigen kann und umgekehrt; das gilt für Bibliotheken wie für das Hauptprogramm. Die Einbindung selbst führt zu keiner Meldung.
  * Ein Fehler entsteht erst, wenn eine Funktion, Struktur oder Variable über den Zyklus aufgerufen wird: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die <Funktion/Struktur/Variable> '<Name der Funktion/Struktur/Variable>' kann nicht über einen Zyklus aufgerufen werden.` Eingesetzt werden die Art (`Funktion`, `Struktur` oder `Variable`) und der Name. Der Fehler wird immer beim Kompilieren gemeldet, da jeder qualifizierte Name beim Kompilieren aufgelöst wird; zur Laufzeit kann er nicht auftreten.
  * Über den Zyklus geht jeder qualifizierte Name mit mehr als einem Bibliotheknamen (`A.B.<Name>`, REQ-MOD-05). Die Meldung gilt für jedes `A.B.<Name>`, auch wenn `A` und `B` keinen Zyklus bilden.
  * Die Dateien eines Zyklus werden in der Reihenfolge verarbeitet, in der sie auf der Kommandozeile stehen (REQ-FILE-03).
  * Der Fehler lässt sich vermeiden, indem die Funktion direkt aufgerufen wird, ohne über die andere Bibliothek zu gehen.

---

## 3. Lexikalische Analyse & Formale Grammatik

### 3.1 Lexer-Regeln
* REQ-LEX-01 (Identifikation von Variablen/Entitäten durch Großschreibung): Ein Token wird vom Lexer nur dann als Bezeichner (Identifier) erkannt, wenn es mit einem Großbuchstaben beginnt. Klein geschriebene Wörter (z. B. ist, heißt, sagt, und, wenn) werden strikt als Schlüsselwörter, Verben oder Operatoren klassifiziert.
  * Regulärer Ausdruck: `[A-ZÄÖÜẞ][a-zäöüß0-9_]*`. Großbuchstaben sind nur als erstes Zeichen erlaubt, der Unterstrich nicht als erstes Zeichen. Es gelten nur deutsche Buchstaben; andere Buchstaben (é, ñ …) sind nicht zulässig. Es erfolgt keine Unicode-Normalisierung. Der Unterstrich ist an jeder Stelle außer der ersten erlaubt (`Max_muster_2`). Die Regel gilt auch für automatisch erzeugte Parameternamen (REQ-SYN-07).
  * Reservierte Wörter: Wertnomen (`Synonyme.md`, Abschnitt 8, und diese Spezifikation), Schlüsselnomen (`Synonyme.md`, Abschnitt 12) sowie Pronomen, Artikel und Schlüsselwörter (mit großem Anfangsbuchstaben, z. B. `Er`, `Sie`, `Der`, `Eine`, `Wenn`, `Solange`, `Im`) dürfen nicht als Variablen-, Struktur- oder Funktionsnamen verwendet werden. Wird ein reserviertes Wort als Name verwendet, ist das ein Fehler.
  * Meldung für reservierte Wörter: Für Variablen-, Funktions- und Strukturnamen gibt es einen Text für alle Wortarten und Namensarten (Feldnamen: eigener Text, siehe unten); eingesetzt werden die Wortart des Wortes und die Art des Namens: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, das verbotene <Schlüsselnomen/Wertnomen/Pronomen/Schlüsselwort> '<Name>' als <Variable/Funktion/Struktur> zu verwenden.` Bei einem Artikel: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den verbotenen Artikel '<Name>' als <Variable/Funktion/Struktur> zu verwenden.` Ein Wertnomen wird in der Meldung als Wertnomen bezeichnet, auch wenn es zusätzlich in einer Phrase steht.
  * Schlüsselnomen sind die großgeschriebenen Nomen, die wörtlich in einer Phrase der Sprache stehen (z. B. `Summe`, `Liste`, `Modul`, `Feld`, `Zeile`). Die abschließende Liste steht in `Synonyme.md`, Abschnitt 12; sie ist aus den Phrasen von `Synonyme.md` und der EBNF (Abschnitt 3.2) abgeleitet und wird bei jeder neuen Phrase nachgeführt. Als Schlüsselnomen zählen genau die Formen, die wörtlich in einer Phrase stehen (z. B. `Feldern`, `Quotienten`, `Zahlen`), und dazu ihre Grundform; andere Formen werden nicht abgeleitet und sind als Namen erlaubt. Dazu zählen auch großgeschriebene Fragewörter (`Faktor`, `Synonyme.md`, Abschnitt 9) und großgeschriebene Einheiten (`Jahre`, `Kilo`). `km`, `kilo`, `g` und `m` sind kleingeschrieben und deshalb keine Bezeichner.
  * Andere Wörter sind als Namen nicht verboten; das gilt auch für die Namen aus den Beispielen (z. B. `Emma`, `Auto`, `Obst`). Ausgeschriebene Währungsnamen (z. B. `Euro`) sind gewöhnliche Bezeichner (REQ-SYN-02). Die Namen aus `Blacklist.txt` gelten nur für automatisch erzeugte Parameternamen (REQ-SYN-07); selbst vergebene Namen werden nicht mit ihnen abgeglichen.
  * Feldnamen: Strukturfelder dürfen Wertnomen (z. B. Feld `Alter`, Beispiel 30) und alle regulär erlaubten Variablennamen als Namen tragen. Schlüsselnomen, Pronomen, Artikel und Schlüsselwörter sind auch als Feldnamen verboten. Text: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, das verbotene <Schlüsselnomen/Pronomen/Schlüsselwort> '<Name>' als Feld von der Struktur '<Strukturname>' zu verwenden.` Bei einem Artikel: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den verbotenen Artikel '<Name>' als Feld von der Struktur '<Strukturname>' zu verwenden.` Eingesetzt werden die Wortart des Wortes und der Name der Struktur.
  * Bibliotheknamen: Reservierte Wörter sind als Bibliotheknamen erlaubt (Datei `Liste.deu`, `Das Modul Liste wird eingebunden.`). Der Inhalt einer Bibliothek wird über `<Bibliothekname>.<Name>` angesprochen (REQ-MOD-05) und unterscheidet sich dadurch von den reservierten Wörtern. Bei der Einbindung wird der Bibliothekname nicht mit den reservierten Wörtern abgeglichen; geprüft wird nur, ob die Bibliothek dem Kompiler übergeben wurde (REQ-MOD-02).
* REQ-LEX-01a (Satzanfang): Am Satzanfang großgeschriebene Schlüsselwörter, Artikel und Pronomen (`Wenn`, `Falls`, `Solange`, `Das`, `Der`, `Eine`, `Ein`, `Im`, `Dieses`, `Er`, `Sie` …) werden nicht als Bezeichner erkannt; sie sind als Namen verboten (REQ-LEX-01).
  * Verfahren: Es wird gezählt, wie viele großgeschriebene Wörter vor dem Zuweisungsverb stehen. Steht mehr als ein großgeschriebenes Wort davor, gilt das erste als Satzanfang, und der erste Buchstabe des Satzes wird für die Analyse in einen Kleinbuchstaben umgewandelt (`Das Auto ist 5.`: `Das` ist ein Artikel, `Auto` der Bezeichner). Steht nur ein großgeschriebenes Wort davor, ist es der Bezeichner.
  * Zuweisungsverben sind alle Phrasen aus `Synonyme.md`, Abschnitt 1. Sätze ohne Zuweisungsverb werden anhand der übrigen Phrasen aus `Synonyme.md` behandelt.
  * Passt ein Satz zu keiner Grammatikregel, ist das ein Syntaxfehler (Familie „Syntax und Grammatik“, NFR-04), unabhängig davon, ob er ein bekanntes Verb enthält, z. B. bei einem Tippfehler im Verb selbst oder daneben (`Flurina berechnet den Qutienten …`). Jeder Satz außerhalb von Anmerkungen und Strings muss eine Anweisung sein.
  * Bekannte Verben sind alle Phrasen der EBNF (Abschnitt 3.2) und alle Phrasen aus `Synonyme.md` einschließlich ihrer Pluralformen (REQ-LEX-09), z. B. auch `besteht aus`, `hineingeschrieben`, `sind`, `ist das Negative von`. EBNF und `Synonyme.md` sind gegenseitig abgeglichen; Phrasen der EBNF ohne eigene Zeile in den Abschnitten 1–7 stehen in `Synonyme.md`, Abschnitt 11.
  * Ist der erste Buchstabe eines Satzes kleingeschrieben, wird eine Warnung ausgegeben (für den Kompiler irrelevant, im Deutschen aber ein Fehler). Das gilt für jeden Satz, auch innerhalb von Blöcken. Steht das Verb an zweiter Stelle und wird am Satzanfang eine Variable erwartet, ist ein kleingeschriebener Satzanfang dagegen ein Fehler (`anna ist 5.`). Meldung: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Variablenname muss groß geschrieben werden.` `<Spalte>` ist die tatsächliche Spalte des kleingeschriebenen Wortes, auch wenn der Satz eingerückt ist oder als zweiter Satz in einer Zeile steht.
  * Jeder Block beginnt mit einem Satzanfang, auch wenn er auf `, ` (Komma und Leerzeichen) folgt: Sein erstes Wort wird wie jeder andere Satzanfang behandelt, und die Inversionsstellung ist dort nicht erlaubt (`Solange Anna größer als 2 ist, "Anna verliert den Wert 2.".`).
* REQ-LEX-02 (Pronomen & Irrelevante Füllwörter / Whitespace):
  * Pronomen (z. B. ihr, ihren, seinen, sein, er, sie, es, sich) werden vom Lexer als eigene Token geliefert. Der Parser verwendet sie dort, wo die Grammatik sie vorschreibt, und überspringt sie überall sonst wie Whitespace. Feste Phrasen, die ein Pronomen enthalten (z. B. `merkt sich`, `rechnet es aus`, `wenn es aufgerufen wird`), haben Vorrang.
  * In der ersten vollwertigen Version wird ein „falsches“ Genus beim Pronomen (z. B. Emma sagt seinen Wert statt ihren Wert) ignoriert.
  * Ein Pronomen bezieht sich auf das Subjekt des Satzes. Steht ein Pronomen als Subjekt in der Aktion einer Wenn-Anweisung (z. B. `gibt er ihren Wert aus`, Beispiel 6), bezieht es sich auf das Subjekt der Bedingung.
  * Ausnahme Struktur-/Attributzugriff: Taucht ein Pronomen in Kombination mit einem Wort auf (z. B. `ihr Tank`), verweist es auf das gleichnamige Feld, falls die Variable eine Struktur mit diesem Feld ist; andernfalls auf die gesamte Variable (kein Zeiger im klassischen Sinne). Gibt es weder ein Feld mit diesem Namen noch passt das Wort zur Variable selbst (z. B. bei einem Tippfehler im Feldnamen), ist das ein Fehler. Meldung: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Unbekannter Bezeichner '<Name>'; weder Feld noch Variable mit diesem Namen gefunden.` Die Typbeschränkung der Wertnomen gilt auch nach Pronomen (REQ-SYN-10).
* REQ-LEX-02a (Whitespace):
  * Zeilenumbrüche innerhalb eines Satzes: In einen Satz dürfen keine Zeilenumbrüche eingefügt werden; ein Satz steht in einer Zeile. Das gilt auch für jeden Satz innerhalb der Anführungszeichen eines Blocks oder Funktionskörpers. Die Sätze innerhalb der Anführungszeichen eines Blocks oder Funktionskörpers dürfen untereinander durch Zeilenumbrüche getrennt sein, da die Anführungszeichen sie zusammenhalten. Das öffnende Anführungszeichen eines Blocks oder Funktionskörpers steht in derselben Zeile wie der Satzteil davor, z. B. `Flurina merkt sich folgende Schritte: '` (Beispiele 21–25) oder `Wenn Anna größer als 2 ist, "`; ein Zeilenumbruch direkt vor dem öffnenden Anführungszeichen unterbricht den Satz. Direkt nach dem öffnenden Anführungszeichen darf ein Zeilenumbruch stehen, sodass der erste Satz des Blocks oder Funktionskörpers in einer neuen Zeile beginnt; das schließende Anführungszeichen darf in einer eigenen Zeile stehen. Ein Zeilenumbruch innerhalb eines String-Literals unterbricht den Satz nicht (REQ-LEX-03).
    * Ein Zeilenumbruch in einem Satz ist ein Fehler; die Kompilierung wird verhindert. Meldung: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ein Satz wird mit einem Zeilenumbruch unterbrochen. Ein Satz muss in einer Zeile stehen.` `<Zeile>` und `<Spalte>` sind die des Satzbeginns (NFR-03).
  * Mehr als ein Leerzeichen hintereinander ist ein Fehler, auch zwischen zwei Sätzen (z. B. zwei Leerzeichen nach dem Punkt). Meldung: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Hier stehen zu viele Leerzeichen. Erlaubt ist nur ein einzelnes Leerzeichen.` `<Spalte>` ist die Spalte des ersten überzähligen Leerzeichens. Mehrere überzählige Leerzeichen direkt hintereinander ergeben nur eine Meldung.
  * Ein Tabulator ist ein Fehler, auch ein einzelner Tabulator anstelle des Leerzeichens (z. B. zwischen zwei Wörtern oder zwischen zwei Sätzen). Meldung: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Hier steht ein Tabulator. Erlaubt ist nur ein einzelnes Leerzeichen.` `<Spalte>` ist die Spalte des ersten Tabulators. Mehrere Tabulatoren direkt hintereinander ergeben nur eine Meldung. Das gilt auch für einen Tabulator nach dem Punkt eines Satzes: Nach dem Punkt ist wie zwischen zwei Wörtern nur ein einzelnes Leerzeichen erlaubt. Der Punkt beendet den Satz trotzdem (REQ-LEX-04), sodass nur diese eine Meldung erscheint. Steht nach dem Tabulator in der Zeile nichts mehr, ist das kein Fehler, da Leerzeichen und Tabulatoren am Zeilenende ignoriert werden (siehe unten).
  * Eine gemischte Folge aus Leerzeichen und Tabulatoren ergibt nur eine Meldung: die des ersten überzähligen Zeichens der Folge. Überzählig ist jeder Tabulator und jedes Leerzeichen, das nicht am Anfang der Folge steht. Ist das erste überzählige Zeichen ein Tabulator, erscheint die Meldung für den Tabulator (Leerzeichen, Tabulator $\rightarrow$ Tabulator-Meldung mit der Spalte des Tabulators); ist es ein Leerzeichen, erscheint die Meldung für zu viele Leerzeichen (Leerzeichen, Leerzeichen, Tabulator $\rightarrow$ Leerzeichen-Meldung mit der Spalte des zweiten Leerzeichens).
  * Ausnahme Einrückung: Leerzeichen am Zeilenanfang innerhalb von Anführungszeichen (z. B. in Blöcken und Funktionskörpern) werden ignoriert, unabhängig von ihrer Anzahl. Mit der Einrückung lässt sich zeigen, welche Anweisung zu welchem Block gehört.
  * Tabulatoren am Zeilenanfang werden nach derselben Regel behandelt: Sie werden ignoriert, unabhängig von ihrer Anzahl, auch gemischt mit Leerzeichen.
  * Mehrere Leerzeichen, Tabulatoren und Einrückungen im Inhalt eines String-Literals sind erlaubt und bleiben erhalten.
  * Leerzeichen und Tabulatoren am Zeilenende werden ignoriert.
* REQ-LEX-03 (Literale):
  * Zeichenketten (Strings) werden in Anführungszeichen eingeschlossen. Zulässig sind `"..."`, `'...'`, `´...´`, `` `...` ``, `„...“` und `»...«`. Ein in `'...'` eingeschlossener Text ist immer ein String, unabhängig von der Anzahl der Zeichen (auch `'Apfel'` und `'a'`).
  * Buchstaben: Es gibt keinen eigenen Typ für Buchstaben. Ein Buchstabe ist ein String und wird als String gespeichert, auch in einem Array aus Buchstaben (`'a'`, Beispiel 28); dabei gibt es keine Warnung.
  * Strings dürfen mehrzeilig sein: Ein String-Literal darf einen echten Zeilenumbruch enthalten; die Escape-Sequenz `\n` steht ebenfalls für einen Zeilenumbruch. Beide Schreibweisen sind gültig. Ein Anführungszeichen innerhalb eines Strings wird am besten durch Wahl einer anderen Anführungszeichenart geschrieben; zusätzlich ist Escaping mit `\` möglich. Zulässige Escape-Sequenzen: `\"`, `\'`, `\\`, `\n`, `\ ` (Leerzeichen), `\„`, `\“`, `\»`, `\«`, `` \` ``, `\´`, `\<`, `\>`, `\[` und `\]`. Eine unbekannte Escape-Sequenz (z. B. `\x`) ist ein Fehler. Meldung: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Unbekannte Escape-Sequenz '\<Zeichen>' in Zeichenkette.`
  * Wörtliche spitze bzw. eckige Klammern in String-Literalen, in denen Platzhalter gelten (Ausgaben, Eingabeaufforderungen, Schreiben in Dateien, Argumente von Funktionsaufrufen; REQ-SEM-01), werden wie andere Sonderzeichen mit `\` geschrieben: `\[`, `\]`, `\<`, `\>`.
  * Der leere String (`""`, `''`) enthält kein Zeichen und hat die Länge 0. Beim Verketten addieren sich die Längen (`""` + `"5"` $\rightarrow$ `"5"`, Länge 1; `""` + `""` $\rightarrow$ `""`, Länge 0).
  * Ein nicht geschlossenes Anführungszeichen ist ein Fehler, der an der Position des öffnenden Anführungszeichens gemeldet wird.
  * Zahlen (Ganzzahlen und Gleitkommazahlen) werden als numerische Literale erkannt. Dezimaltrenner ist ausschließlich das Komma; es ist nur dann Dezimaltrenner, wenn unmittelbar davor und danach eine Ziffer steht. Ein Komma gefolgt von Whitespace trennt Listenelemente. Der Punkt ist kein Dezimaltrenner. Eine Zahl darf mit `e` oder `E` und einem ganzzahligen Exponenten zur Basis 10 geschrieben werden (`1e5` für `1 * 10^{5}`, `1,5e3`, `1e-5`); `e` bzw. `E` und der Exponent folgen ohne Leerraum auf die Zahl, und der Exponent darf ein `-` oder ein `+` tragen (`1e+5` ist dieselbe Zahl wie `1e5`; EBNF `number_literal`). Diese Schreibweise gilt für Literale im Quelltext, für Zahl-Strings (REQ-SYN-02) und für eingegebene Zahlen (REQ-SYN-18). Typ einer Zahl mit Exponent: Maßgeblich ist die geschriebene Genauigkeit. Der Exponent verschiebt das Komma, und die Zahl hat den Typ der Zahl, die dabei ohne Exponent entsteht. Bleiben nach dem Verschieben geschriebene Nachkommastellen übrig, ist sie eine Gleitkommazahl (`double`: `1,0e0` ist `1,0`; `1,00e1` ist `10,0`; `1,5e0` ist `1,5`; `1e-5` ist `0,00001`; `10e-1` ist `1,0`). Bleibt keine Nachkommastelle übrig, ist sie eine Ganzzahl (`int`), auch wenn sie ein Komma enthält (`1e5`; `1,0e1` ist `10`; `1,5e3` ist `1500`). Eine Zahl mit Exponent ist also genau dann ein `double`, wenn sie mehr Nachkommastellen hat, als der Exponent angibt, oder wenn der Exponent kleiner als 0 ist. Danach richtet sich auch die Meldung zum Wertebereich (REQ-SYN-01): `1e80` ist eine Ganzzahl außerhalb des Wertebereichs. Hat die Variable, der die Zahl zugewiesen oder in die sie eingegeben wird, schon einen Typ, richtet sich die Prüfung des Wertebereichs nach dem Typ der Variable (REQ-SYN-01, REQ-SYN-18). Eine Einheit (REQ-SYN-17) darf ohne Leerraum direkt an einer in Ziffern geschriebenen Zahl stehen (`5g`, `5m`, `5km`, `5000€`); der Lexer trennt sie von der Zahl. Keine Einheit beginnt mit `e` oder `E`: `5e3` ist eine Zahl mit Exponent, `1e5m` ist die Zahl `1e5` mit der Einheit `m`.
  * Weitere Kommas: Eine Zahl enthält höchstens ein Dezimalkomma. Folgen in einer Zahl nach dem Dezimalkomma weitere Kommas ohne Leerzeichen (`1,2,4`, `1,2,4,5`), wird eine Warnung ausgegeben; die Zahl wird ohne die weiteren Kommas gespeichert (`1,24`, `1,245`). Meldung: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: '<Zahl mit mehreren Kommas>' wird als '<Zahl mit nur einem Komma>' gespeichert.`, mit dem tatsächlichen Literal und der gespeicherten Zahl (z. B. `'1,2,4' wird als '1,24' gespeichert.`). Die Warnung gilt ab dem zweiten Komma (schon bei `1,2,4`) und lautet bei jeder Anzahl weiterer Kommas gleich.
  * Zahlwörter: `eins` bis `zwölf` werden als Zahlen erkannt, aber nur außerhalb von Anführungszeichen; in Anführungszeichen sind sie Teil eines Strings.
  * Sonderfall Blöcke: `'...'` dient als Block-Delimiter für Funktionskörper (siehe function_def). Die Kontextregel aus Abschnitt 3.3 (Anweisungsanfang $\rightarrow$ Block, nach Kommunikations- und Zuweisungsverben $\rightarrow$ String) gilt für alle Anführungszeichenarten, auch auf oberster Ebene.
* REQ-LEX-04 (Statement-Terminator): Ein Punkt `.` gilt nur dann als Statement-Terminator, wenn ihm unmittelbar ein Whitespace-Zeichen (Leerzeichen, Tab, Zeilenumbruch) oder das Dateiende folgt. Andernfalls ist der Punkt Teil eines Tokens (z. B. Dateiname `Emma.txt`, qualifizierter Name `Multiplikation.Flurina`). Auch ein Tabulator nach dem Punkt beendet die Anweisung; folgt in der Zeile noch etwas, ist der Tabulator aber ein Fehler (REQ-LEX-02a).
* REQ-LEX-05 (Dateinamen-Token): Sequenzen der Form `<Name>.<Endung>` werden als einzelnes `FILE_TOKEN` erkannt, um Kollisionen mit dem Statement-Terminator auszuschließen.
  * Eine durch einen Punkt abgetrennte Dateiendung ist Pflicht; welche Endung, ist egal.
  * Der Dateiname darf beliebig beginnen (auch klein oder mit einer Ziffer); er muss nur dem tatsächlichen Dateinamen entsprechen.
  * Ist der Teil vor dem Punkt der Name einer eingebundenen Bibliothek und der Teil danach eine Funktion, Struktur oder Top-Level-Variable dieser Bibliothek, handelt es sich um einen qualifizierten Namen (REQ-MOD-05). `Multiplikation.txt` bleibt ein Dateiname. Gleicht ein fest angegebener Dateiname `<Bibliothek>.<Funktion>`, `<Bibliothek>.<Struktur>` oder `<Bibliothek>.<Variablenname>` einer eingebundenen Bibliothek, ist das ein Fehler (REQ-MOD-05).
  * Pfade: Der Pfadtrenner richtet sich nach dem Betriebssystem (unter Linux `/`). Absolute und relative Pfade sind erlaubt. Pfade werden wie reine Dateinamen an jeder Stelle ohne Anführungszeichen geschrieben, auch nach `liest`, und samt Dateiname als ein `FILE_TOKEN` erkannt (`Emma.txt`, Beispiel 26; `/home/anna/Emma.txt notiert sich: "Eier".`).
  * Ein Leerzeichen in einem Pfad oder Dateinamen wird mit `\` geschrieben (`/home/anna/Meine\ Dateien/Emma.txt`); ein Leerzeichen ohne `\` beendet das `FILE_TOKEN`.
  * Ein Anführungszeichenpaar am Satzanfang ist immer ein Block (Abschnitt 3.3), auch wenn es Schrägstriche enthält und ein Dateiverb folgt.
  * Relative Pfade im Quelltext werden zur Laufzeit vom Ordner aus aufgelöst, in dem das erzeugte Programm liegt (REQ-SYN-06).
* REQ-LEX-06 (Block-Terminatoren): Innerhalb von Block-Kontexten endet jede Anweisung mit einem Punkt, auch die letzte Anweisung vor dem schließenden Delimiter. Fehlt dieser Punkt, ist das ein Syntaxfehler. Meldung: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Fehlender abschließender Punkt '.' am Block- oder Dateiende.`
* REQ-LEX-06a (Terminator-Sonderfälle):
  * Fehlt der Punkt nach der letzten Anweisung einer Datei, ist das ein Syntaxfehler wie bei jeder anderen Anweisung, mit der Meldung aus REQ-LEX-06.
  * `!` und `?` sind keine Statement-Terminatoren.
  * Mehrere Anweisungen in einer Zeile sind erlaubt.
  * Leere Blöcke sind erlaubt und führen zu keiner Warnung. Ein leerer Block tut nichts, vergleichbar mit `pass` in Python.
* REQ-LEX-07 (Kommentare / Anmerkungen):
  * Eine Anmerkung liegt nur vor, wenn `Anmerkung:` davor steht.
  * Einzeilig: Die Anmerkung ist der Text in derselben Zeile wie `Anmerkung:`. Steht dort kein Text, ist die Anmerkung leer; die nächste Zeile gehört nicht zur Anmerkung.
  * Mehrzeilig: `Anmerkung: "` … `"`. Alle sechs Anführungszeichenarten sind zulässig. Nach dem schließenden Anführungszeichen steht ein Punkt; er ist Pflicht und zeigt, wo die mehrzeilige Anmerkung aufhört.
* REQ-LEX-08 (Synonyme und Alternativen): Ein Schrägstrich in den Beispielen (z. B. `gegeben/übergeben`, `eingebunden/aufgerufen`) bezeichnet gleichwertige Alternativen, nicht den Schrägstrich als Zeichen. Die Liste der zulässigen Alternativen ist abschließend in `Synonyme.md` festgelegt; „etc“ in den Beispielen verweist auf diese Liste. Je Operation gibt es bis zu fünf zusätzliche Alternativen zu den Grundformen; Zeilen mit vier Alternativen sind in dieser Phase vollständig. Die in den Antworten und Beispielen verwendeten Phrasen (`merkt sich:`, `nimmt …`, `übernimmt …`, `nimmt … entgegen`, die Parameterarten, `wird um … erhöht`, `tuscheln`, `leise sprechen`, `fragt nach einem Gewicht`, `fragt nach einer Eingabe`, `wird dieser Schleifendurchgang abgebrochen`, `wird diese Schleife übersprungen`) sind in `Synonyme.md` aufgenommen. Hat ein Verb mehrere Bedeutungen (z. B. `übergibt`, `nimmt`, `gibt`, `trägt`, `führt`, `zieht`, `meldet`, `ergänzt`, `besteht aus`), bestimmen die Wörter um das Verb herum, welche Operation gemeint ist (`gibt … aus` $\rightarrow$ Ausgabe, `gibt … zurück` $\rightarrow$ Rückgabe, `gibt … ab` $\rightarrow$ Vermindern). Passt ein Ausdruck zu keiner Phrase aus `Synonyme.md`, ist er ungültig.
* REQ-LEX-09 (Flexion):
  * Ordinalzahlen werden in allen Flexionsformen akzeptiert (`erste`, `ersten`, `erster`, `erstes` … `zwölfte`, `zwölften` …). Ab 13 werden Ordinalzahlen als Ziffern mit Endung geschrieben (`13te`, `13ten`, `13ter`, `13tes` …), bis zur Grenze des Ganzzahlbereichs.
  * Bezeichner werden nicht auf eine Grundform zurückgeführt (Feld `Namen` bleibt `Namen`). Genus und Kasus von Artikeln werden nicht geprüft.
  * Genitiv: Der Genitiv eines Bezeichners wird durch Anhängen eines `s` gebildet (`Pauls Alter`); `Paul` und `Pauls` beziehen sich auf dieselbe Variable. Neben einer Variable `Paul` eine eigene Variable `Pauls` anzulegen ist ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, die Variable '<Name>s' anzulegen, obwohl es schon die Variable '<Name>' gibt. '<Name>s' ist der Genitiv von '<Name>'.` Wird umgekehrt `Paul` nach `Pauls` angelegt, sind die beiden Namen im ersten Satz vertauscht: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, die Variable '<Name>' anzulegen, obwohl es schon die Variable '<Name>s' gibt. '<Name>s' ist der Genitiv von '<Name>'.` `<Name>` ist in beiden Texten der Name ohne das angehängte `s`. Der Fehler gilt für jedes solche Namenspaar, auch für `Han` und `Hans` oder `Jan` und `Jans`. Gibt es keine Variable `Paul`, ist `Pauls` ein gültiger Name. `Pauls Alter` wird immer als Genitiv von `Paul` gelesen; gibt es `Paul` nicht, sondern nur die Variable `Pauls`, meint `Pauls Alter` den Wert der Variable `Pauls`: `Alter` gilt dann als Wertnomen (REQ-SYN-10) oder, wenn `Pauls` eine Struktur mit dem Feld `Alter` ist, als dieses Feld. Das gilt für jedes Feld der Struktur `Pauls`, auch wenn sein Name kein Wertnomen ist: Gibt es nur die Struktur `Pauls` mit dem Feld `Farbe`, meint `Pauls Farbe` das Feld `Farbe` von `Pauls`. Einen Genitiv mit Apostroph gibt es nicht: Bezeichner, die auf `s`, `ß`, `x` oder `z` enden, verwenden `von` (`das Alter von Max`, REQ-SYN-11).
  * Plural-Subjekte gehören zum Umfang vor `1.0.0`. Zulässige Formen: `die zwei`, `beide`, `<Bezeichner 1> und <Bezeichner 2>`. Zunächst gelten sie nur für zwei Variablen; die Implementierung muss für mehr Variablen erweiterbar sein. `die zwei` und `beide` beziehen sich auf die Variablen der Bedingung desselben Satzes (Beispiel 36). Enthält der Satz keine zwei unterschiedlichen Variablen, wird Satz für Satz zurückgegangen, bis zwei unterschiedliche Variablen gefunden sind; diese sind gemeint. Die Suche endet am Anfang des Blocks, in dem die Anweisung steht, außerhalb eines Blocks am Dateianfang. Werden bis dahin keine zwei unterschiedlichen Variablen gefunden, ist das ein Fehler, bei jedem Typ der gefundenen Variable (Zahl, Text, Array, Liste, Struktur) mit demselben Text: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es konnten keine zwei unterschiedlichen Variablen für das Plural-Subjekt '<die zwei/beide>' gefunden werden.` In der Meldung steht das geschriebene Plural-Subjekt (`'die zwei'` bzw. `'beide'`). Der Fehler gilt auch, wenn die eine gefundene Variable eine Liste ist. Ist eine der beiden gemeinten Variablen eine Liste, wird ihr der Wert angehängt: Bei `Die zwei sind 5.` bekommt die Liste `5` angehängt, die andere Variable bekommt `5` zugewiesen. Sind beide Variablen Listen, bekommen beide `5` angehängt. Das gilt auch beim ausgeschriebenen Subjekt: Ist `Anna` eine Liste, bekommt sie bei `Anna und Paula sind 5.` `5` angehängt. Passt der Wert nicht zum Elementtyp der Liste, wird er mit Warnung nach REQ-SYN-02 umgewandelt.
  * Eine Anweisung mit Plural-Subjekt wird immer einmal ausgeführt, nicht je Subjekt (Beispiel 36: `Wir sind gleich groß.` erscheint einmal).
  * Verbformen: Es gelten die Pluralformen (3. Person Plural) aller Verben aus `Synonyme.md`, z. B. `sagen`, `geben … aus`, `rufen`, `flüstern` (`Synonyme.md`, Abschnitt 0).
  * Wertausgabe: Eine Wertausgabe mit Plural-Subjekt gibt die Werte aller Subjekte in einer Zeile aus, getrennt wie bei Listen (REQ-SYN-13): `Anna und Paula sagen ihren Wert.` gibt bei den Werten 55 und 26 `55 und 26` aus; bei mehr Subjekten (spätere Erweiterung) z. B. `1, 2 und 3`.
  * Geltungsbereich: Plural-Subjekte sind bei allen Anweisungen zulässig, nicht nur bei Ausgaben. Die Anweisung wird einmal ausgeführt; erhält das Subjekt ein Ergebnis (REQ-SYN-09, z. B. eine Zuweisung), erhalten es alle Subjekte (`Anna und Paula sind 5.` $\rightarrow$ beide erhalten 5).
  * Zuweisung oder Listenbildung: Bei `<Bezeichner 1> und <Bezeichner 2> sind …` entscheidet, was nach `sind` steht. Steht dort eine Zahl oder ein String, ist es eine Zuweisung mit Plural-Subjekt: Die Variablen vor `sind` erhalten diesen Wert (`Anna und Paula sind 5.`). Das gilt auch für `die zwei` und `beide`: `Die zwei sind 5.` weist beiden gemeinten Variablen `5` zu. Ist bei einer dieser Formen eine der Variablen eine Liste, wird ihr `5` angehängt; sind beide Listen, wird beiden `5` angehängt (siehe oben). Sonst wird die Variable nach `sind` zu einer Liste (REQ-SYN-13, wie bei `"Äpfel", … und "Trauben" sind Obst.`): `Anna und Paula sind Obst.` macht `Obst` zu einer Liste aus den Werten von `Anna` und `Paula`, auch wenn `Anna` und `Paula` bekannte Variablen sind.
* REQ-LEX-10 (Mehrwortphrasen): Mehrwortphrasen werden im Parser als Folge von Wort-Token abgeglichen (Phrasenabgleich). `:` und `,` sind eigene Token. Für Listen sind beide Formulierungen gültig: `… eine Liste, auf dieser stehen die Zahlen ….` und `… eine Liste, auf der die Zahlen … stehen`.

### 3.2 Formale Syntax (EBNF)

Der Parser überführt den Token-Strom anhand folgender formaler Grammatik in einen Abstrakten Syntaxbaum (AST). Die Grammatik ist nicht LL(1); sie wird mit rekursivem Abstieg, Auswahl der Regel über das Verb und die Wörter um das Verb herum (REQ-LEX-08) und begrenztem Backtracking geparst. Passen mehrere Alternativen, gilt die längste vollständige Ableitung, bei Gleichstand die zuerst genannte Alternative.

Wörter in Anführungszeichen sind die Grundformen. Zulässige Synonyme stehen in `Synonyme.md`, zulässige Flexionsformen in REQ-LEX-09. Am Satzanfang dürfen Schlüsselwörter und Artikel großgeschrieben sein (REQ-LEX-01a).

```EBNF
(* ========================================================================= *)
(* DEUTSCH-KOMPILER: FORMALE SYNTAX *)
(* ========================================================================= *)

program           ::= { statement | comment } ;

(* Statement-Terminator ist ein Punkt, auf den Whitespace oder EOF folgt.
   Auch die letzte Anweisung eines Blocks und die letzte Anweisung der
   Datei enden mit einem Punkt (REQ-LEX-06, REQ-LEX-06a).
   Mehrere einfache Anweisungen dürfen mit "und" zu einem Satz verbunden
   werden (Beispiel 35). *)
statement         ::= ( simple_statement { "und" simple_statement }
                      | control_structure ) "." ;

simple_statement  ::= module_import
                    | entry_point
                    | program_end
                    | struct_def
                    | struct_instantiation
                    | type_declaration
                    | struct_field_reassign
                    | array_def
                    | array_write
                    | list_write
                    | array_read
                    | value_read
                    | function_def
                    | function_param_decl
                    | function_arith
                    | assignment
                    | calculation_stmt
                    | list_operation
                    | file_operation
                    | io_statement
                    | function_call
                    | movement_stmt
                    | return_stmt
                    | function_end
                    | loop_control ;

(* Funktionskörper und Blöcke dürfen alle Anweisungen enthalten außer
   function_def, module_import und entry_point. program_end ist in
   Funktionskörpern und ihren Blöcken nicht zulässig.
   function_param_decl, function_arith, return_stmt und function_end
   sind nur in Funktionskörpern und ihren Blöcken zulässig. *)

comment           ::= "Anmerkung:" ( REST_OF_LINE
                                   | block_quoted_text "." ) ;
                      (* REQ-LEX-07; REST_OF_LINE darf leer sein;
                         mehrzeilig: alle sechs Anführungszeichenarten,
                         danach steht ein Punkt *)

(* --- 1. Basiselemente --- *)
identifier        ::= CAPITAL_LETTER { LOWER_LETTER | DIGIT | "_" } ;
                      (* REQ-LEX-01; "_" an jeder Stelle außer der ersten *)
qualified_name    ::= identifier { "." identifier } ;
                      (* ohne Whitespace um den Punkt;
                         <Bibliothekname>.<Name>: Bibliothek, die die Datei
                         selbst einbindet, und deren Funktion, Struktur
                         oder Top-Level-Variable; ein Bibliothekname steht
                         nie hinter einem anderen Bibliotheknamen
                         (REQ-MOD-05). Wo der Name einer Variable als
                         identifier steht, darf auch
                         <Bibliothekname>.<Variablenname> stehen
                         (REQ-SYN-08). *)
number_literal    ::= [ "-" ] DIGIT { DIGIT } [ "," DIGIT { DIGIT } ]
                        [ ( "e" | "E" ) [ "-" | "+" ] DIGIT { DIGIT } ] ;
                      (* ohne Whitespace; nach "e" oder "E" steht der
                         ganzzahlige Exponent zur Basis 10 (1e5 ist
                         1 * 10^5; 1,5e3; 1e-5; 1e+5 ist 1e5); mit
                         Exponent: double, wenn nach dem Verschieben
                         des Kommas geschriebene Nachkommastellen
                         übrig bleiben (1,0e0; 1,00e1; 1e-5), sonst
                         int (1e5; 1,0e1; 1,5e3), REQ-LEX-03;
                         ein weiteres Komma ohne folgendes
                         Leerzeichen gibt eine Warnung und wird nicht
                         gespeichert (1,2,4 wird 1,24), REQ-LEX-03; 256 Bit,
                         REQ-SYN-01 *)
number_word       ::= "eins" | "zwei" | "drei" | "vier" | "fünf" | "sechs"
                    | "sieben" | "acht" | "neun" | "zehn" | "elf" | "zwölf" ;
                      (* nur außerhalb von Anführungszeichen, REQ-LEX-03 *)
negation          ::= "das Negative von" value ;
                      (* "Anna ist das Negative von Paula." *)
string_literal    ::= QUOTE_OPEN { CHARACTER | ESCAPE } QUOTE_CLOSE ;
                      (* QUOTE: " " | ' ' | ´ ´ | ` ` | „ “ | » « ; '...' ist
                         immer ein String; CHARACTER schließt den
                         Zeilenumbruch ein; REQ-LEX-03 *)
literal           ::= string_literal | number_literal | number_word ;
field_access      ::= identifier "s" identifier
                        (* Genitiv: Bezeichner + "s", ohne Leerzeichen;
                           nicht bei Bezeichnern auf s, ß, x, z: diese
                           verwenden "von"; kein Apostroph *)
                    | identifier "von" identifier ;
                      (* REQ-SYN-11, REQ-LEX-09 *)
value             ::= literal | qualified_name | placeholder
                    | field_access | negation ;
argument          ::= literal | qualified_name | placeholder ;

placeholder       ::= "<" ( qualified_name | placeholder_calc ) ">"
                    | "[" ( qualified_name | placeholder_calc ) "]" ;
                      (* Platzhalter ohne Anführungszeichen:
                         überall zulässig, wo ein Variablenname als Wert
                         stehen darf, gleichbedeutend mit dem Namen; darin
                         ist auch eine Rechnung erlaubt. In Zuweisungen
                         an eine andere Variable (assignment) gilt
                         calc_placeholder. Innerhalb von Anführungszeichen
                         bleibt das Ergebnis ein String. *)
calc_placeholder  ::= "<" placeholder_calc ">"
                    | "[" placeholder_calc "]" ;
                      (* In Zuweisungen an eine andere Variable ist ein
                         Platzhalter ohne Anführungszeichen nur mit einer
                         Rechnung zulässig
                         ("Paul hat den Wert von <Emma + 2>."); statt
                         "<Emma>" steht dort der Name; ein Platzhalter
                         ohne Rechnung ist dort ein Fehler
                         (REQ-SYN-01). *)
placeholder_calc  ::= ( qualified_name | number_literal )
                        calc_op ( qualified_name | number_literal )
                        { calc_op ( qualified_name | number_literal ) } ;
                      (* Mehrere Operationen in einem Platzhalter
                         ("<A + B * C>"): Punkt vor Strich, gleichrangige
                         Operationen in der geschriebenen Reihenfolge
                         (REQ-SYN-14) *)
calc_op           ::= "+" | "-" | "*" | "/" | "plus" | "minus" | "mal"
                    | "durch" ;

pronoun           ::= "ihr" | "ihren" | "ihrem" | "ihres"
                    | "sein" | "seinen" | "seinem" | "seines"
                    | "er" | "sie" | "es" | "sich" ;
article           ::= "der" | "die" | "das" | "den" | "dem" | "des"
                    | "ein" | "eine" | "einen" | "einem" | "einer" ;
unit              ::= "km" | "m" | "g" | "kilo" | "Kilo"
                    | "Jahr" | "Jahre" | CURRENCY ;
                      (* jede Einheit in Einzahl und Mehrzahl, REQ-SYN-17;
                         km, m, g, kilo und Kilo lauten in beiden gleich;
                         ein Wert mit km, m, g, kilo oder Kilo wird als
                         double gespeichert; eine Einheit darf ohne
                         Whitespace direkt an der Zahl stehen (5g, 5km,
                         5000€), REQ-SYN-17, REQ-LEX-03;
                         CURRENCY: Währungssymbole bzw. -kürzel,
                         REQ-SYN-02 *)
value_noun        ::= VALUE_NOUN ;
                      (* alle Wertnomen aus Synonyme.md, Abschnitt 8 *)
ordinal           ::= "erste" | "zweite" | "dritte" | "vierte" | "fünfte"
                    | "sechste" | "siebte" | "achte" | "neunte" | "zehnte"
                    | "elfte" | "zwölfte" | DIGITS ORDINAL_SUFFIX ;
                      (* alle Flexionsformen; ab 13: "13te", "13ten" …,
                         REQ-LEX-09 *)
plural_subject    ::= "die zwei" | "beide" | identifier "und" identifier ;
                      (* REQ-LEX-09; "die zwei"/"beide": Variablen der
                         Bedingung desselben Satzes; enthält der Satz keine
                         zwei unterschiedlichen Variablen, wird Satz für
                         Satz zurückgegangen, bis zwei unterschiedliche
                         Variablen gefunden sind; die Suche endet am
                         Blockanfang (außerhalb eines Blocks am
                         Dateianfang); werden keine zwei gefunden, ist
                         das ein Fehler, auch wenn die gefundene
                         Variable eine Liste ist; ist eine der beiden
                         gemeinten Variablen eine Liste, wird ihr der
                         Wert angehängt, bei zwei Listen beiden, auch
                         bei identifier "und" identifier; Anweisung
                         wird einmal
                         ausgeführt, Verben im Plural; Wertausgabe
                         in einer Zeile wie bei Listen ("55 und 26").
                         In allen Anweisungen darf an der Stelle des
                         Subjekts (identifier vor dem Verb bzw. nach dem Verb
                         in Inversionsstellung) ein plural_subject stehen
. *)

(* --- 2. Zuweisungen, Strukturen & Arrays --- *)
(* Zuweisungsverben und ihre Synonyme: Synonyme.md, Abschnitt 1.
   "heißt" und seine Synonyme weisen immer einen Text zu.
   Passt der Wert nicht zum Zuweisungsverb, wird er umgewandelt; bei "ist"
   und seinen Synonymen wird ein String (Literal oder Variable) mit Warnung
   in eine Zahl umgewandelt (REQ-SYN-01). Das gilt auch bei
   Feldern von Strukturen und Arrays.
   "… und … sind …": Steht nach "sind" eine Zahl oder ein String, ist es
   eine Zuweisung mit Plural-Subjekt (plural_subject "sind" literal),
   auch bei "die zwei"/"beide" ("Die zwei sind 5.");
   sonst wird der Bezeichner nach "sind" zu einer Liste
   (list_literal "sind" identifier) (REQ-LEX-09). *)
assignment        ::= [ article ] identifier ( "heißt" | "ist" )
                        ( literal | identifier | calc_placeholder ) [ unit ]
                        [ "alt" ]
                    | [ article ] identifier "heißt"
                        ( literal | identifier | calc_placeholder )
                        concat_op ( literal | identifier | calc_placeholder )
                        { concat_op
                          ( literal | identifier | calc_placeholder ) }
                        (* Verkettung als Text, ohne Rechnung:
                           "Paul heißt Emma + 2." $\rightarrow$ "222";
                           mit Klammern wird zuerst gerechnet:
                           "Paul heißt <Emma + 2>." $\rightarrow$ "24". "und" hängt
                           nicht an, sondern verbindet zwei Anweisungen
                           (statement) *)
                    | [ article ] identifier "ist" placeholder_calc
                        (* Rechnung ohne Klammern: erst zuweisen, dann
                           rechnen ("Paul ist Emma + 2." $\rightarrow$ Paul = Emma,
                           dann Paul += 2), REQ-SYN-01 *)
                    | [ article ] identifier ( "hat" | "besitzt" )
                        "den Wert" [ "von" ]
                        ( literal | identifier | calc_placeholder
                        | placeholder_calc )
                        (* "von" ist optional, auch bei den Synonymen
                           ("besitzt den Wert von"). Rechnung mit
                           Klammern: erst rechnen, dann zuweisen
                           ("Paul hat den Wert von <Emma + 2>." $\rightarrow$
                           Paul = Emma + 2); ohne Klammern: erst zuweisen,
                           dann rechnen ("Paul hat den Wert von Emma + 2."
                           $\rightarrow$ Paul = Emma, dann Paul += 2); eine neue
                           Variable erhält ihren Typ ohne Klammern aus
                           der Zuweisung, mit Klammern aus dem Ergebnis,
                           REQ-SYN-01 *)
                    | [ article ] identifier "hat"
                        number_literal [ unit ] value_noun
                    | identifier "wird nun der Wert"
                        ( literal | identifier ) "übergeben"
                    | [ article ] identifier "ist" negation
                    | [ article ] identifier "ist" "minus" number_literal
                        (* "X ist minus 3." weist -3 zu, "X ist minus -3."
                           weist 3 zu, REQ-SYN-14 *)
                    | identifier "hat" pronoun "in"
                        ( identifier | string_literal ) "umbenannt"
                        (* wie "heißt", REQ-SYN-11 *)
                    | list_literal "sind" identifier
                    ;

list_literal      ::= ( literal | identifier )
                        { "," ( literal | identifier ) }
                        "und" ( literal | identifier ) ;

struct_def        ::= ( "Eine" | "Ein" ) identifier "besteht aus" field_list ;
field_list        ::= [ article ] identifier
                        { "," [ "hat" ] [ article ] identifier }
                        "und" [ article ] identifier ;

concat_op         ::= "+" | "plus" ;
                      (* nur bei der Verkettung mit "heißt" *)

type_declaration  ::= identifier "ist" ( "ein" | "eine" )
                        ( "Text" | "Zahl" | "Gleitkommazahl" ) ;
                      (* Deklaration ohne Wert: "Anna ist ein Text." $\rightarrow$ "";
                         Zahl $\rightarrow$ 0 bzw. 0,0 (int oder double nach der
                         ersten Zuweisung), Gleitkommazahl $\rightarrow$ 0,0. Hat die
                         Variable schon einen anderen Typ, ist das ein
                         Fehler (REQ-SYN-01) *)

struct_instantiation ::= identifier "ist" article qualified_name ","
                            field_init { "," field_init }
                            [ "und" field_init ] ;

field_init        ::= "besitzt" article identifier field_value
                    | pronoun identifier "ist" field_value
                    | "hat" article identifier "von" field_value
                    ;

field_value       ::= literal | identifier | number_literal unit ;

struct_field_reassign ::= identifier "hat" pronoun identifier
                            "in" ( literal | identifier ) "geändert"
                        | "Das Feld" identifier "der Struktur" identifier
                            element_value ;
                          (* "Das Feld Alter der Struktur Paul ist 5.";
                             statt "ist" jedes Zuweisungsverb
                             (element_value, REQ-SYN-11) *)

(* struct_def und array_def werden unabhängig vom Artikel ("Ein"/"Eine")
   unterschieden: Folgt auf "besteht aus" eine Zahl und "Feldern", ist es
   ein Array, sonst eine Struktur. Ohne "*" ist das Array eindimensional. *)
array_def         ::= ( "Ein" | "Eine" ) identifier "besteht aus"
                        number_literal [ "*" number_literal ] "Feldern"
                        [ "," "wo" array_element_kind
                          "hineingeschrieben"
                          "werden können" ] ;
                      (* ohne Zusatz: Elementtyp aus der ersten Zuweisung,
                         REQ-SYN-12 *)
array_element_kind ::= "Buchstaben" | "Zahlen"
                     | "Ganzzahlen"
                     | "Zeichenketten" | "Text" ;
                      (* "Zahlen" $\rightarrow$ double, "Ganzzahlen" $\rightarrow$ int,
                         REQ-SYN-12 *)

field_ref         ::= ordinal "Feld in der" ordinal "Zeile"
                    | "Feld" number_literal "von der" ordinal "Zeile"
                    | "Feld" number_literal "von der Zeile" number_literal
                    | ordinal "Feld von der" ordinal "Zeile"
                    | ordinal "Feld"
                    | "Feld" number_literal ;
                      (* Zählung ab 1, REQ-SYN-12; die Formen ohne Zeile
                         gelten für eindimensionale Arrays, die Formen
                         mit Zeile für zweidimensionale *)

array_write       ::= "Im" ordinal "Feld" [ "in der" ordinal "Zeile" ]
                        array_of identifier "wird"
                        ( identifier | literal ) "hineingeschrieben"
                    | "Das" field_ref array_of identifier element_value
                    | "Die Position" list_position
                        [ "in der Zeile" list_position ]
                        "des Arrays" identifier element_value ;
                      (* Arrayname ist Pflicht; "Die Position 2 des
                         Arrays Regal ist 5.", zweidimensional "Die
                         Position 1 in der Zeile 2 des Arrays
                         Spielbrett ist 5."; statt "ist" jedes
                         Zuweisungsverb (element_value, REQ-SYN-12) *)
array_of          ::= "vom" | "von dem" | "von der" ;
                      (* gleichbedeutend; gilt in allen Phrasen für
                         Arrays (REQ-SYN-12) *)
list_write        ::= "Die" ( "Position" | "Stelle" ) list_position
                        "von der Liste" identifier element_value ;
                      (* "Die Position 2 von der Liste Flurina ist 5."
                         ersetzt das Element an dieser Position;
                         Zählung ab 1 (REQ-SYN-13) *)
element_value     ::= ( "ist" | "heißt"
                      | ( "hat" | "besitzt" ) "den Wert" [ "von" ] )
                        ( identifier | literal )
                    | "wird nun der Wert" ( identifier | literal )
                        "übergeben" ;
                      (* Zuweisung an ein einzelnes Element (Feld eines
                         Arrays, Feld einer Struktur, Position einer
                         Liste) mit jedem Zuweisungsverb und seinen
                         Synonymen (Synonyme.md, Abschnitt 1); für den
                         Wert gelten die Regeln des Verbs, danach wird
                         er bei Bedarf in den Typ des Elements
                         umgewandelt (REQ-SYN-11, REQ-SYN-12,
                         REQ-SYN-13) *)

array_read        ::= identifier "ist der Wert, der im" ordinal
                        "Feld" [ "in der" ordinal "Zeile" ] array_of identifier
                        "steht" ;
                      (* Arrayname ist Pflicht; die Zeilenangabe steht in
                         array_write und array_read nur bei
                         zweidimensionalen Arrays; bei array_read erhält
                         eine neue Variable den Typ des gelesenen Werts
                         (REQ-SYN-01) *)

value_read        ::= identifier "ist der Wert, der an der Position"
                        list_position
                        ( "von der Liste" | "des Arrays" ) identifier
                        "steht"
                    | identifier "ist der Wert, der an der Position"
                        list_position "in der Zeile" list_position
                        "des Arrays" identifier "steht"
                    | identifier "ist der Wert, der im Feld" identifier
                        "der Struktur" identifier "steht" ;
                      (* Lesen mit "der Wert" aus einer Liste, einem
                         Array (zweidimensional mit "in der Zeile",
                         eindimensional ohne) oder einem Feld einer
                         Strukturvariable; Positionen ab 1; eine neue
                         Variable erhält den Typ des gelesenen Werts
                         (REQ-SYN-01, REQ-SYN-11, REQ-SYN-12,
                         REQ-SYN-13) *)

(* --- 3. Berechnungen & Zufall --- *)
(* Rechenphrasen und Synonyme: Synonyme.md, Abschnitt 3:
   - "zusammen" ist bei "addiert", "subtrahiert", "multipliziert" und "dividiert"
     verboten; "zählt … und … zusammen" und "rechnet … und … zusammen"
     sind Additionen.
   - "berechnet <Nomen>" verlangt "von" ("berechnet das Produkt von A und
     B"); "berechnet das Produkt A und B" ist ungültig.
   - "berechnet <Nomen> von A und B aus" ist gültig (Beispiel 41);
     "berechnet <Nomen> zwischen A und B aus" ist ungültig.
   Synonyme der Verben ("ermittelt", "bildet", "summiert" …): Synonyme.md.
   - Das Verbot von "zusammen" gilt auch in Funktionskörpern.
   - "dividiert A und B" ist ungültig; gültig ist "dividiert A durch B"
. *)
calculation_stmt  ::= identifier calc_phrase
                        [ "und merkt sich das Ergebnis" ]
                        (* z. B. 'Max rechnet Anna mal "Ich" und merkt
                           sich das Ergebnis.' (REQ-SYN-14) *)
                        [ "," "und sagt das Ergebnis" ]
                        [ "," "und" "dividiert" argument "durch" result_ref ]
                    | identifier "berechnet" calc_noun "von"
                        argument "und" argument "aus"
                        [ "und merkt sich das Ergebnis" ]
                    | ( identifier | element_ref ) "zählt" argument "dazu"
                        (* eigener Wert + argument *)
                    | ( identifier | element_ref ) "zieht" argument "ab"
                        (* eigener Wert - argument; element_ref:
                           einzelnes Element statt der Variable
                           (Abschnitt 8, REQ-SYN-16) *)
                    | identifier "sagt eine zufällige Zahl zwischen"
                        number_literal "und" number_literal
                    ;

calc_phrase       ::= "berechnet" calc_noun "von" argument "und" argument
                    | ( "addiert" | "subtrahiert" | "multipliziert" )
                        argument "und" argument
                        (* ohne "zusammen" *)
                    | ( "addiert" | "multipliziert" ) parameter_ref
                        (* nur in Funktionskörpern; nicht bei
                           "subtrahiert" und "dividiert", da dort die
                           Reihenfolge eine Rolle spielt *)
                    | "addiert" text_ref
                        (* nur in Funktionskörpern; hängt die Werte
                           als Texte aneinander (REQ-SYN-14) *)
                    | "multipliziert" text_ref
                        (* nur in Funktionskörpern; multipliziert die
                           Werte der Reihe nach nach den Regeln der
                           Multiplikation mit Texten (REQ-SYN-14) *)
                    | ( "zählt" | "rechnet" ) argument "und" argument
                        "zusammen"
                        (* Summe *)
                    | "rechnet" argument ( "minus" | "mal"
                                         | "geteilt durch" ) argument
                    | ( "dividiert" | "teilt" ) argument "durch" argument
                        (* "dividiert A und B" ist ungültig *)
                    ;
calc_noun         ::= "das Produkt" | "die Summe" | "die Differenz"
                    | "den Quotienten" ;
result_ref        ::= "diese Summe" | "dieses Produkt" | "diese Differenz"
                    | "diesen Quotienten" ;
                      (* Beispiel 42 *)

(* --- 4. Ein-/Ausgabe & Dialog --- *)
subject           ::= identifier | plural_subject ;

io_statement      ::= subject "gibt" [ pronoun ] value_noun "aus"
                        [ inline_condition ]
                    | subject "sagt" ( [ pronoun ] value_noun
                                     | ":" string_literal )
                        [ inline_condition ]
                        (* Text nur mit Doppelpunkt und einem Leerzeichen
                           vor dem öffnenden Anführungszeichen:
                           'Anna sagt: "…".'; sonst Syntaxfehler
                           (REQ-SYN-18) *)
                    | subject ( "ruft" | "schreit" | "brüllt" )
                        [ pronoun ] value_noun [ inline_condition ]
                    | subject ( "flüstert" | "tuschelt" | "spricht leise" )
                        [ pronoun ] value_noun [ inline_condition ]
                        (* Synonyme inkl. "tuscheln", "leise sprechen":
                           Synonyme.md, Abschnitt 2 *)
                    | [ article ] identifier "gibt das" field_ref "aus"
                        (* Ausgabe eines Array-Feldes, REQ-SYN-12 *)
                    | identifier "fragt nach" article value_noun
                        [ ":" string_literal ]
                        (* Typ der Eingabe: REQ-SYN-18 *)
                    | identifier "fragt" identifier ":" string_literal
                    | [ identifier "rechnet es aus"
                        [ "und merkt sich das Ergebnis" ] "," "und" ]
                        identifier "antwortet:" string_literal
                        (* "rechnet es aus" ohne "und merkt sich das
                           Ergebnis": Die erfragte Rechnung wird
                           ausgeführt, das Ergebnis verworfen
                           (REQ-SEM-01) *)
                        (* Platzhalter "<…>" oder "[…]" in den String-
                           Literalen aller Ausgaben und beim Schreiben in
                           Dateien; wörtliche Klammern mit "\" ("\[",
                           "\<"), REQ-SEM-01 *)
                    ;

(* Nach der Bedingung einer Wenn-Anweisung (und nach "dann") darf eine Aktion
   in Inversionsstellung stehen: Verb vor Subjekt, z. B. "sagt Anna ihren
   Wert", "gibt er ihren Wert aus" (Beispiele 6, 35-39). Das Subjekt darf
   dort ein Pronomen sein (REQ-LEX-02). Am Anfang eines Blocks ist die
   Inversionsstellung nicht erlaubt (REQ-LEX-01a). *)

(* --- 5. Kontrollstrukturen --- *)
control_structure ::= if_statement | while_statement ;

operand           ::= [ article ] ( value | "dies" ) ;
                      (* "dies" in inline_condition: das, was die
                         Anweisung ausgibt (REQ-SEM-04) *)

order_word        ::= "größer" | "älter" | "schwerer"
                    | "kleiner" | "jünger" | "leichter" ;
                      (* weitere Synonyme: Synonyme.md, Abschnitt 6 *)

comparison        ::= operand order_word [ "gleich" ] [ "als" ] [ operand ] "ist"
                        (* Vergleichspartner kann fehlen, Beispiel 36 *)
                    | operand "gleich" operand "ist"
                    | operand "ungleich" operand "ist"
                    | operand "gleich groß ist wie" operand
                    | operand "den gleichen Wert wie" operand "hat"
                    | operand "und" operand "gleich groß sind"
                    | operand operand "ist"
                        (* Gleichheit, z. B. "Wenn Anna 52 ist", Beispiel 43 *)
                    ;

(* Vorrang: 1. Klammern, 2. "und" vor "oder", 3. von links nach rechts *)
condition         ::= and_condition { [ "," ] "oder" and_condition } ;
and_condition     ::= condition_atom { [ "," ] "und" condition_atom } ;
condition_atom    ::= comparison | "(" condition ")" ;

inline_condition  ::= "," "wenn" condition ;

if_statement      ::= ( "Wenn" | "Falls" ) condition "," [ "dann" ] if_action
                        { "," "sonst" if_action "," ( "falls" | "wenn" )
                          condition }
                        [ "," "sonst" if_action ] ;
                      (* "sonst" mit nachgestellter Bedingung: weitere
                         Bedingung; "sonst" ohne Bedingung: alle übrigen
                         Fälle, nur als letzte Alternative (REQ-SEM-05) *)
if_action         ::= block | single_action ;
single_action     ::= single_loop_action | loop_control ;

(* "solange" vor dem Schleifenkörper: while-Schleife;
   "solange" nach dem Schleifenkörper: do-while-Schleife (REQ-SEM-02) *)
while_statement   ::= "Solange" loop_condition "," loop_body
                    | loop_body [ "," ] "solange" loop_condition ;
loop_body         ::= block | single_loop_action ;
loop_condition    ::= [ "," ] "bis" identifier
                        ( number_literal | identifier ) "ist"
                        (* Zählschleife *)
                    | [ "," ] condition
                        (* z. B. "Flurina kleiner 6 ist" (Beispiel 10),
                           "Anna größer als 50 ist" (Beispiele 43-45) *)
                    ;

single_loop_action ::= assignment | calculation_stmt | io_statement
                     | list_operation | movement_stmt | function_call ;

loop_control      ::= "wird dieser Schleifendurchgang" CONTINUE_VERB
                        (* continue *)
                    | "wird diese Schleife" BREAK_VERB
                        (* break *) ;
                      (* Verben: Synonyme.md, Abschnitt 6, inkl.
                         "abgebrochen" (continue) bzw. "übersprungen"
                         (break), Beispiele 43, 44 *)

(* Blöcke: Der Inhalt wird einem Sub-Parser übergeben. Am Anfang einer
   Anweisung bzw. als Aktion ist ein Anführungszeichenpaar ein Block,
   nach Kommunikations- und Zuweisungsverben ein String (Abschnitt 3.3). *)
block             ::= QUOTE_OPEN { statement } QUOTE_CLOSE ;

(* --- 6. Funktionen & Bibliotheken --- *)
function_def      ::= identifier ( "merkt sich folgende Schritte:"
                                   | "merkt sich:" )
                        "'" { statement } "'" ;
                      (* nach dem Doppelpunkt steht ein Leerzeichen, dann
                         das öffnende ' in derselben Zeile (Abschnitt 3.3,
                         REQ-LEX-02a) *)

(* Parameter-Deklaration im Funktionskörper (REQ-SYN-07). Phrasen und
   Parameterarten: Synonyme.md, Abschnitt 4 *)
function_param_decl ::= identifier ( "nimmt" | "übernimmt" ) param_count
                          param_kind [ "entgegen" ]
                          [ "," "wobei" param_spec
                            { ( "," | "und" | "," "und" ) param_spec }
                          | "," ( "welcher" | "welche" | "welches" )
                            string_literal "heißt" ]
                          (* "welcher … heißt" wie "wobei diese … heißt",
                             z. B. "Flurina übernimmt einen Text, welcher
                             \"Anna\" heißt."; "welche"/"welches"
                             je nach Parameterart ("eine Zahl, welche …") *)
                      | identifier "nimmt" ( number_literal | number_word )
                          "Zahlen"
                          [ "," "wobei die" ordinal "Zahl" string_literal
                            { "und die" ordinal "Zahl" string_literal }
                            "heißen" ] ;
param_count       ::= number_literal | number_word | "eine" | "einen" ;
param_kind        ::= "Zahlen" | "Zahl" | "Texte" | "Text"
                    | "Variablen" | "Variable" | "Parameter" ;
param_spec        ::= article ordinal [ "Zahl" | "Variable" ]
                        param_attr { [ "," ] "und" param_attr }
                        [ "heißen" ]
                    | "diese" param_attr ;
                      (* "diese": einziger Parameter, z. B. "Rad übernimmt
                         eine Zahl, wobei diese \"Anna\" heißt.";
                         "heißen" am Ende gilt für alle zuvor genannten
                         Namen, z. B. "Zug übernimmt vier Texte, wobei der
                         erste \"Paul\" und der dritte \"Anna\" heißen."
 *)
param_attr        ::= [ "heißt" ] string_literal [ "heißt" ]
                    | ( "eine" | "ein" ) param_type "ist" ;
param_type        ::= "Zahl" | "Gleitkommazahl" | "Text" | "Referenz"
                    | qualified_name ;

parameter_ref     ::= "diese" ( number_word | number_literal ) "Zahlen"
                    | "diese Zahlen" ;
                      (* number_word ohne "eins"; bis zwölf steht die
                         Anzahl als Zahlwort oder in Ziffern ("diese 2
                         Zahlen"), über zwölf in Ziffern ("diese 13
                         Zahlen"). Die Anzahl
                         muss der Anzahl aller Parameter, aller bis dahin
                         in der Funktion definierten Variablen und aller
                         dort sichtbaren Top-Level-Variablen entsprechen,
                         sonst Fehler; "diese Zahlen" steht für alle diese
                         Parameter und Variablen; Texte werden immer mit
                         Warnung in Zahlen umgewandelt (REQ-SYN-14) *)

text_ref          ::= "diese" ( number_word | number_literal ) "Texte"
                    | "diese Texte" ;
                      (* Anzahl wie bei parameter_ref; die Werte aller
                         dieser Parameter und Variablen werden
                         aneinandergehängt; Zahlen werden mit Warnung
                         in Texte umgewandelt und mit angehängt;
                         Reihenfolge: Parameter in der Reihenfolge
                         ihrer Deklaration, dann die Variablen der
                         Funktion, dann die sichtbaren
                         Top-Level-Variablen, jeweils in der
                         Reihenfolge ihrer Definition; bei
                         "multipliziert" gelten in derselben
                         Reihenfolge die Regeln der Multiplikation
                         mit Texten; dort muss jeder Wert ein Text
                         sein, eine Zahl unter den Werten ist ein
                         Fehler (REQ-SYN-14) *)

function_arith    ::= identifier "zählt" ( argument | parameter_ref )
                        { [ "," | "und" ] ( argument | parameter_ref ) }
                        "zusammen"
                    | identifier "zählt" text_ref "zusammen" ;
                      (* "addiert"/"subtrahiert"/"multipliziert"/
                         "dividiert … und … zusammen" ist ungültig:
                         "zusammen" ist bei diesen Verben auch in
                         Funktionskörpern verboten, dort gilt
                         calculation_stmt.
                         "zählt … und … zusammen" ist zulässig, auch mit
                         mehr als zwei Werten ("zählt A, B und C
                         zusammen"). "zählt diese zwei
                         Zahlen zusammen" ist zulässig (Beispiele 21, 22);
                         "diese zwei Zahlen" steht für die Parameter
                         und Variablen der Funktion und die dort
                         sichtbaren Top-Level-Variablen (REQ-SYN-14).
                         "zählt diese zwei Texte zusammen" hängt die
                         Werte als Texte aneinander (text_ref). *)

return_stmt       ::= identifier "gibt" return_value "zurück" ;
return_value      ::= "das Ergebnis" | "das Produkt" | "die Summe"
                    | "die Differenz" | "den Quotienten"
                    | identifier | literal ;
                      (* "das Ergebnis", "das Produkt" …: zuletzt
                         berechneter Wert (dieser Operation); ohne
                         vorherige Rechnung ein Fehler; steht die
                         Rechnung in einem Zweig oder einer Schleife:
                         Fehler beim Kompilieren, wenn sie
                         deterministisch nie ausgeführt wird, sonst
                         Laufzeitfehler, wenn nichts gerechnet wurde,
                         REQ-SYN-14 *)

function_call     ::= qualified_name ( "werden" | "wird" ) [ argument_kind ]
                        argument_list ( "gegeben" | "übergeben" )
                    | identifier "übergibt" qualified_name "die Zahlen"
                        argument_list "und merkt sich"
                        article value_noun "," "welches" qualified_name
                        "zurückgibt"
                    | identifier "übergibt" qualified_name argument
                        (* "Emma übergibt Flurina \"<Emma>\".":
                           Aufruf mit einem Argument; Emma ist nur die
                           Übergebende, das Ergebnis wird verworfen. Der
                           Platzhalter wird ausgewertet (Wert von Emma).
                           Ist das Ziel eine Variable statt einer Funktion,
                           wird der Wert passend zu ihrem Typ zugewiesen
. Ein Literal in Anführungszeichen ist
                           immer ein String, auch "<Emma>". Existiert das
                           Ziel nicht, ist das ein Fehler. *)
                    | qualified_name "wird ausgeführt"
                        (* ohne Argumente, Ergebnis verworfen *)
                    | qualified_name "wird von" identifier
                        "ausgeführt und merkt sich das Ergebnis"
                    | identifier "führt" qualified_name
                        "aus und speichert das Ergebnis ab"
                        (* ohne Argumente, Ergebnis in identifier *)
                    ;
argument_kind     ::= "die Zahl" | "die Zahlen" | "die Texte" ;
                      (* optional, z. B. "Rad wird die Zahl 2 gegeben.",
                         "Seilbahn werden die Texte \"a\" und \"b\"
                         gegeben." *)
argument_list     ::= argument_item
                        [ { "," argument_item } "und" argument_item ] ;
argument_item     ::= argument [ "für" qualified_name ] ;
                      (* benanntes Argument "für <Funktion>.<Parameter>",
                         nur wenn die Reihenfolge von der Deklaration
                         abweicht, REQ-SYN-07; benannte und
                         unbenannte Argumente dürfen gemischt werden
 *)

module_import     ::= "Das Modul" identifier "wird"
                        ( "eingebunden" | "aufgerufen" ) ;

entry_point       ::= "Dieses Programm wird nur dann ausgeführt, "
                        "wenn es aufgerufen wird" ;

program_end       ::= ( "Das" | "das" ) "Programm" end_phrase ;
                      (* fester Endpunkt: auf oberster Ebene Pflicht im
                         Hauptprogramm, der Text dahinter wird ignoriert
                         (auch in Bibliotheken); auch im Block einer
                         Verzweigung oder Schleife außerhalb von
                         Funktionen, dann wird der Rest des Blocks
                         ignoriert; das Programm endet an dieser Stelle;
                         in einem Funktionskörper ein Fehler
                         (REQ-SEM-07) *)

function_end      ::= ( "Die" | "die" ) "Funktion" end_phrase ;
                      (* nur in Funktionskörpern und ihren Blöcken; der
                         Aufruf endet an dieser Stelle und gibt den
                         Standardwert des Rückgabetyps zurück; der Rest
                         des Körpers bzw. des Blocks wird ignoriert,
                         auch der Rest des Satzes nach "und"; der
                         Artikel steht nach "und" klein (gilt ebenso
                         für program_end);
                         außerhalb eines Funktionskörpers ein Fehler
                         (REQ-SEM-07) *)

end_phrase        ::= "endet hier" | "ist hier zu Ende"
                    | "hört hier auf" | "wird hier beendet"
                    | "stoppt hier" | "endet an dieser Stelle" ;

(* --- 7. Listenoperationen --- *)
list_operation    ::= identifier ( "übergibt" | "kopiert" | "schenkt" )
                        identifier
                        ( "eine Liste, auf dieser stehen die Zahlen"
                          list_literal
                        | "eine Liste, auf der die Zahlen" list_literal
                          "stehen" )
                    | identifier ( "übergibt" | "kopiert" | "schenkt" )
                        identifier ( "ihre" | "seine" ) "Liste"
                        (* bestehende Liste weitergeben: Das Ziel
                           erhält eine tiefe Kopie und wird angelegt,
                           wenn es noch nicht besteht; bei "schenkt",
                           "vermacht" und "vererbt" wird das Subjekt
                           danach geleert und bleibt bestehen. Ist das
                           Subjekt keine Liste: Warnung, sein Wert wird
                           an die Liste des Ziels angehängt; ist das
                           Ziel eine Variable, die keine Liste ist:
                           Fehler (REQ-SYN-03, REQ-SYN-13) *)
                    | identifier "zeigt" identifier
                        "diese Liste"
                    | identifier "löscht" list_last "der Liste"
                    | identifier "fügt der Liste" literal "hinzu"
                    | identifier "nimmt aus" pronoun list_noun
                        literal "heraus"
                        (* erstes Vorkommen dieses Werts *)
                    | identifier "nimmt aus" pronoun "an Position"
                        list_position "heraus"
                        (* Element an dieser Position *)
                    | identifier "liest aus" [ "dem" | "der" ] identifier
                        list_noun literal
                        (* Wert suchen und lesen: erstes Vorkommen dieses
                           Werts; das Subjekt erhält den Wert. Der
                           zweite identifier ist ohne Artikel die Liste
                           oder die Strukturvariable ("aus Flurina",
                           "aus Paul"), mit "dem"/"der" das Array
                           ("aus dem Regal", "aus der Tafel").
                           Zweidimensionale Arrays werden Zeile für
                           Zeile durchsucht, Strukturen in der
                           Reihenfolge der Felddefinition, dabei nur
                           die Felder, deren Typ zum Wertnomen passt;
                           passt kein Feld, alle Felder mit
                           Umwandlung; heißt das Wertnomen wie ein
                           Feld, nur dieses Feld. Bei den Synonymen
                           mit "in" steht vor dem Array "in dem", "im"
                           oder "in der" ("findet im Regal die Zahl
                           55", `Synonyme.md`, Abschnitt 5)
                           (REQ-SYN-10, REQ-SYN-11, REQ-SYN-12,
                           REQ-SYN-13) *)
                    | identifier "liest aus" identifier "die Stelle"
                        list_position
                        (* Element an dieser Stelle lesen; das Subjekt
                           erhält den Wert *)
                    | [ article ] identifier "wählt" article identifier
                        "aus"
                    | [ article ] identifier "ist eine Liste"
                        (* leere Liste, REQ-SYN-13 *)
                    ;
                      (* Synonyme der vier Zugriffe: Synonyme.md,
                         Abschnitt 5; REQ-SYN-13. Das Herausnehmen
                         ("nimmt aus … heraus") gilt nur für Listen *)

list_noun         ::= article value_noun ;
                      (* "die Zahl", "den Namen", "den Wert" …: jedes
                         Wertnomen aus Synonyme.md, Abschnitt 8, auch bei
                         Listen mit Texten *)
list_last         ::= article ( "letzte" | "letzten" | "letztes"
                              | "letzter" ) value_noun ;
                      (* "den letzten Wert", "die letzte Zahl", "den
                         letzten Text" …: jedes Wertnomen aus Synonyme.md,
                         Abschnitt 8; "Zahl" meint eine Liste aus Zahlen,
                         "Text" eine aus Texten, "Wert" passt bei jedem
                         Typ (REQ-SYN-13) *)
list_position     ::= number_literal | identifier ;
                      (* Zählung ab 1; außerhalb der Liste: Fehler des
                         Kompilers, wenn es beim Kompilieren feststeht,
                         sonst Laufzeitfehler (Texte: REQ-SYN-13) *)

(* --- 8. Bewegung / Modifikation (Beispiele 9, 45) --- *)
modify_target     ::= [ article ] identifier | element_ref ;
                      (* Variable oder einzelnes Element, dessen Wert
                         erhöht oder vermindert wird; ein Element darf
                         auch Subjekt von "befördert" sein
                         (REQ-SYN-16) *)
element_ref       ::= "die" ( "Position" | "Stelle" ) list_position
                        "von der Liste" identifier
                        (* Position einer Liste, Zählung ab 1: "Die
                           Position 2 von der Liste Flurina", "Die
                           Stelle 2 von der Liste Flurina" *)
                    | "das" field_ref array_of identifier
                        (* Feld eines Arrays: "Das erste Feld vom
                           Regal", "Das Feld 3 vom Regal", "Das erste
                           Feld von der ersten Zeile vom Spielbrett",
                           "Das erste Feld von der Tafel" *)
                    | "die Position" list_position
                        [ "in der Zeile" list_position ]
                        "des Arrays" identifier
                        (* Feld eines Arrays: "Die Position 2 des
                           Arrays Regal", zweidimensional "Die
                           Position 1 in der Zeile 2 des Arrays
                           Spielbrett" *)
                    | [ article ] field_access
                        (* Feld einer Struktur: "Pauls Alter", "Das
                           Alter von Max" *)
                    | "das Feld" identifier "der Struktur" identifier
                        (* Feld einer Struktur: "Das Feld Alter der
                           Struktur Paul" *)
                    ;
movement_stmt     ::= modify_target "befördert" modify_target
                        "um" number_literal unit
                        [ "und verliert dabei" [ "immer" ] number_literal
                          unit [ value_noun ] ]
                        (* erhöht den zweiten modify_target; "und
                           verliert dabei" vermindert den ersten.
                           Mit "immer": in jedem Schleifendurchlauf,
                           außerhalb einer Schleife ein Fehler;
                           ohne "immer": beim ersten Durchlauf, bei
                           jedem erneuten Betreten der Schleife wieder
                           einmal (REQ-SYN-16) *)
                    | modify_target "verliert" number_literal
                        unit [ value_noun ]
                    | modify_target "verliert den Wert"
                        ( number_literal | identifier )
                    | modify_target "wird um" argument [ unit ]
                        "erhöht"
                        (* aus Synonyme.md, Abschnitt 3 ("Erhöhen"),
                           z. B. "Anna wird um 5 erhöht." (REQ-SYN-07) *)
                        (* Liste oder Array ohne Angabe der Position bzw.
                           des Felds und Struktur ohne Angabe des Felds:
                           Fehler (REQ-SYN-16) *)
                    ;

(* --- 9. Dateien --- *)
file_operation    ::= file_ref
                        ( "notiert sich:" | "schreibt sich auf:" )
                        ( string_literal | identifier )
                    | file_ref "wird mit:" ( string_literal | identifier )
                        "überschrieben"
                    | identifier "liest" file_ref
                        "und merkt sich was drinnen steht"
                    ;
file_ref          ::= FILE_TOKEN ;
                      (* FILE_TOKEN: Dateiname mit oder ohne Pfad, ohne
                         Anführungszeichen; ein Leerzeichen wird mit "\"
                         geschrieben, REQ-LEX-05 *)
```

### 3.3 Anführungszeichen-Konventionen und Blockbildung
Anführungszeichenarten: `"..."`, `'...'`, `´...´`, `` `...` ``, `„...“`, `»...«`.

Strings oder Blöcke (kontextabhängig)
1. Strings: Nach Kommunikationsverben (sagt, antwortet, fragt, brüllt, flüstert etc.) und nach Zuweisungsverben ist ein Anführungszeichenpaar ein String-Literal. Bei Ausgaben steht vor dem öffnenden Anführungszeichen ein Doppelpunkt gefolgt von einem Leerzeichen (`sagt: "…"`).
2. Multi-Statement-Blöcke (Verzweigungen & Schleifen): Am Anfang einer Anweisung (bzw. als Aktion einer Verzweigung oder als Körper einer Schleife) ist ein Anführungszeichenpaar ein Block. Diese Regel gilt für alle Anführungszeichenarten, auch auf oberster Ebene. Blöcke werden zur Kompilierzeit einem Sub-Parser übergeben, der die enthaltenen Anweisungen in AST-Knoten übersetzt. Bei mehreren Anweisungen pro Verzweigung/Schleife müssen die Anweisungen in einen Block gesetzt werden, sonst werden die Anweisungen, die nicht in der Verzweigung/Schleife stehen, als unabhängig davon angesehen.
3. Verschachtelung: Verschachtelte Schleifen und Verzweigungen verwenden unterschiedliche Anführungszeichenarten; damit sind bis zu sechs Ebenen möglich. Die Reihenfolge der Arten ist frei wählbar. Ein String oder Block innerhalb eines Blocks darf nicht mit dem Anführungszeichen eines umschließenden Blocks begrenzt werden (sonst endet der umschließende Block).
4. Parameter-Namen in Funktionsdefinitionen: Innerhalb eines Funktionskörpers kennzeichnen Anführungszeichen in den Parameter-Phrasen (`wobei die erste Zahl "X" … heißen`, `wobei die erste "X" heißt …`) den Namen des jeweiligen Parameters. Dies ist kontextsensitiv zu unterscheiden von String-Literalen (vgl. C++-Overloading).

Einfache Anführungszeichen (`'...'`) als Funktionskörper
1. Funktionsdefinitionen: Umschließen den internen Ablauf einer Funktionsdefinition in Kombination mit `merkt sich folgende Schritte: '...'.` Nach dem Doppelpunkt steht ein Leerzeichen, wie bei Ausgaben. Innerhalb dieses Blocks werden Strings, Verzweigungen und Schleifen mit `"..."`, `´...´`, `` `...` ``, `„...“` oder `»...«` geschrieben.

---

## 4. Funktionale Anforderungen & Semantik

### 4.1 Datentypen, Typinferenz & Konvertierung
* REQ-SYN-01 (Statische Typinferenz):
  * Bei Erstzuweisung erhält ein Bezeichner einen festen Typ (`int`, `double`, `str`, `list<T>`, `array`, `struct`). Der Typ steht beim Kompilieren fest; eine Eingabe hat keinen Einfluss auf ihn, auch nicht die eingegebene Zahl (REQ-SYN-18). Lässt sich ein Typ beim Kompilieren nicht deterministisch ermitteln und legt ihn auch keine Regel dieser Spezifikation fest (z. B. die Regeln zu `Zahl` unten und zur Erstzuweisung durch eine Eingabe in REQ-SYN-18), ist er `str`.
  * Ganzzahlen belegen 256 Bit mit Vorzeichen. Liegt das Ergebnis einer Rechnung außerhalb des Wertebereichs (Überlauf), ist das ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ergebnis der Ganzzahlrechnung liegt außerhalb des Wertebereichs.`
  * Gleitkommazahlen verwenden das Format IEEE 754 binary256 (Software-Implementierung). Überschreitet der Betrag eines Ergebnisses (nach dem Runden) den größten darstellbaren Wert von binary256 (≈ `1,61 * 10^{78913}`), würde nach IEEE 754 ±Unendlich entstehen; das ist ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Ergebnis der Kommazahlrechnung liegt außerhalb des Wertebereichs und würde ±Unendlich werden.` NaN kann nicht entstehen. Ein Betrag unter dem kleinsten normalisierten Wert von binary256 ist kein Fehler; das Ergebnis ist `0,0`.
    * Genauigkeit: Mit einer Stelle vor dem Komma hat eine Gleitkommazahl bis zu 70 Nachkommastellen. Erhöht sich die Anzahl der Stellen vor dem Komma um eins, rückt die letzte Nachkommastelle immer um eins nach vorne: bei zwei Stellen vor dem Komma sind es 69 Nachkommastellen, bei drei Stellen 68 usw. Beträge unter 1 sind davon nicht betroffen. Zufallszahlen: REQ-SEM-03.
  * Eine im Quelltext geschriebene Zahl außerhalb des darstellbaren Bereichs ist ein Fehler. Bei einer Ganzzahl: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Ganzzahlen geht von '-2^{128}' bis '2^{128} - 1'.` Bei einer Gleitkommazahl: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Gleitkommazahlen geht von '-1,61 × 10^{78913}' bis '+1,61 × 10^{78913}'.` Die Grenzen des Wertebereichs stehen in der Meldung als Potenz, genau in dieser Schreibweise. `<Literal>` ist die Zahl so, wie sie im Quelltext steht, ohne Leerraum davor und dahinter. Hat die Variable, der die Zahl zugewiesen wird, schon einen Typ, richtet sich die Prüfung nach dem Typ der Variable (`1e80` ist in einer `double`-Variable gültig). Sonst richtet sie sich nach dem Typ der Zahl: Bei `X ist 1e80.` mit einer Variable `X` ohne Typ ist `1e80` eine Ganzzahl außerhalb des Wertebereichs (REQ-LEX-03).
  * Zeitpunkt: Steht beim Kompilieren deterministisch fest, dass ein Wert außerhalb des Wertebereichs liegt, ist das ein Fehler des Kompilers mit den obigen Texten: bei einer geschriebenen Zahl mit dem Text `Die Zahl '<Literal>' liegt außerhalb …`, beim Ergebnis einer Rechnung mit dem Text `Ergebnis der Ganzzahlrechnung …` bzw. `Ergebnis der Kommazahlrechnung …`, jeweils als `[FEHLER]` mit Datei, Zeile und Spalte. Entsteht der Überlauf erst während der Ausführung, ist er ein Laufzeitfehler (REQ-SEM-06) mit dem Exit-Code `7` (Typen und Semantik, NFR-04):
    * Eingegebene Zahl außerhalb des Wertebereichs (REQ-SYN-18). Bei einer Ganzzahl: `[LAUFZEITFEHLER]: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Ganzzahlen geht von '-2^{128}' bis '2^{128} - 1'.` Bei einer Gleitkommazahl: `[LAUFZEITFEHLER]: Die Zahl '<Literal>' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Gleitkommazahlen geht von '-1,61 × 10^{78913}' bis '+1,61 × 10^{78913}'.` `<Literal>` ist die Zahl so, wie sie eingegeben wurde, ohne Leerraum davor und dahinter. Welcher der beiden Texte gilt, richtet sich nach dem Typ der Variable, nicht nach der Schreibweise der Eingabe (REQ-SYN-18).
    * Ergebnis einer Rechnung außerhalb des Wertebereichs: `[LAUFZEITFEHLER]: Ergebnis der Ganzzahlrechnung liegt außerhalb des Wertebereichs.` bzw. `[LAUFZEITFEHLER]: Ergebnis der Kommazahlrechnung liegt außerhalb des Wertebereichs und würde ±Unendlich werden.` In diesen Texten steht keine Zahl.
  * Gemischte Listen: Direkt nach dem Anlegen werden die Werte bei Bedarf in Richtung `int` $\rightarrow$ `double` $\rightarrow$ `str` konvertiert:
    * `int` und `double` gemischt $\rightarrow$ alle Werte werden `double` (Beispiel 27: `list<double>`).
    * `int` und `str` gemischt $\rightarrow$ alle Werte werden `str`.
    * `double` und `str` gemischt $\rightarrow$ alle Werte werden `str`.
    * `int`, `double` und `str` gemischt $\rightarrow$ alle Werte werden `str`; `int`-Werte werden direkt in `str` umgewandelt (ohne Zwischenschritt über `double`).
    * Beim Anlegen einer gemischten Liste wird sofort konvertiert und eine Warnung ausgegeben.
    * Beim späteren Hinzufügen wird der neue Wert mit Warnung in den beim Anlegen festgelegten Typ der Liste konvertiert, auch bei `int` $\rightarrow$ `double` (Beispiel 27: `8` $\rightarrow$ `8,0`).
  * Ein Name darf innerhalb einer Datei nicht gleichzeitig Funktion und Variable sein (Fehler). Funktionen, Strukturen und Top-Level-Variablen anderer Bibliotheken werden qualifiziert angesprochen (REQ-MOD-05) und kollidieren daher nicht.
  * Funktionsüberladung ist nur über die Arität erlaubt: Mehrere Funktionen dürfen denselben Namen tragen, sofern sie sich in der Anzahl der Parameter unterscheiden. Funktionen mit gleichem Namen und gleicher Parameteranzahl, die sich nur in den Parametertypen unterscheiden, sind nicht erlaubt.
  * Der Typ ergibt sich aus dem zugewiesenen Wert (String $\rightarrow$ `str`, Gleitkommazahl $\rightarrow$ `double`, Ganzzahl $\rightarrow$ `int`; ob eine Zahl mit Exponent eine Ganzzahl oder eine Gleitkommazahl ist, regelt REQ-LEX-03). Die Gruppe „Zuweisung (Typ aus dem Wert)“ in `Synonyme.md` (`hat den Wert`, `besitzt den Wert` …) ist nur eine Gruppierung.
  * Ausnahme `heißt` und seine Synonyme („Zuweisung eines Texts“, `Synonyme.md`, Abschnitt 1): Sie weisen immer einen Text zu; eine Zahl wird nach REQ-SYN-02 in einen String umgewandelt, und dabei wird die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei „heißt“ in einen Text umgewandelt.` ausgegeben. Steht der Wert in Anführungszeichen (`Paul heißt "22".`, `Paul heißt "<Emma>".`), ist er bereits ein String; dann gibt es keine Warnung. Steht der Wert beim Kompilieren noch nicht fest (z. B. nach einer Eingabe), steht für `<Wert>` der Standardwert des Typs: `0` bei einer Ganzzahl, `0,0` bei einer Gleitkommazahl und `""` bei einem noch nicht zugewiesenen String. Das gilt immer, sobald der Wert von einer Eingabe abhängt, da der Kompiler die Eingabe nicht kennt. Der Standardwert gilt nur für angelegte Variablen; der Zugriff auf eine nicht angelegte Variable ist ein Fehler (REQ-SYN-09). Beispiele mit `Emma ist 22.`:
    * `Paul heißt "<Emma>".` $\rightarrow$ `Paul` ist der String `"22"` (wegen `heißt` und weil der Platzhalter in Anführungszeichen steht).
    * `Paul hat den Wert von "<Emma>".` $\rightarrow$ `Paul` ist der String `"22"` (wegen der Anführungszeichen).
    * `Paul hat den Wert von Emma.` $\rightarrow$ `Paul` ist die Zahl `22`.
    * `Paul heißt Emma.` $\rightarrow$ `Paul` ist der String `"22"`, da `Emma` nicht in Anführungszeichen steht und deshalb die Variable gemeint ist, mit Warnung.
    * `Paul heißt <Emma + 2>.` $\rightarrow$ Zuerst wird `Emma + 2` gerechnet (`24`), dann wird das Ergebnis in einen Text umgewandelt: `Paul` ist der String `"24"`.
    * `Paul heißt Emma + 2.` $\rightarrow$ Ohne Klammern wird nicht gerechnet: `Emma` wird in einen Text umgewandelt und `2` als Text angehängt; `Paul` ist der String `"222"`. Ist `Emma` ein String (`Emma heißt "Anna".`), wird ebenso angehängt: `"Anna2"`. Ist `Emma` eine Zahl, gibt es für den ganzen Satz eine einzige Warnung, da das Ergebnis eine Umwandlung ist; für `<Wert>` steht das Ergebnis: `Die Zahl '222' wird bei „heißt“ in einen Text umgewandelt.`. Statt `+` ist auch `plus` zulässig (`Paul heißt Emma plus 2.`). Mit `und` wird nicht angehängt: `und` verbindet auch nach `heißt` nur zwei Anweisungen (`Paul heißt Emma und Anna sagt ihren Namen.` sind die Anweisungen `Paul heißt Emma.` und `Anna sagt ihren Namen.`).
  * Rechnen mit Texten: siehe REQ-SYN-14.
  * Ein Platzhalter ohne Anführungszeichen (`<Emma>`, `[Emma]`) ist überall zulässig, wo ein Variablenname als Wert stehen darf, und bedeutet dasselbe wie der Name. Ausnahme Zuweisungen an eine andere Variable: Dort steht statt `<Emma>` der Name selbst (`Paul hat den Wert von Emma.`); ein Platzhalter ohne Anführungszeichen ist dort nur mit einer Rechnung zulässig (`Paul hat den Wert von <Emma + 2>.`, `Paul heißt <Emma + 2>.`). Ein Platzhalter ohne Rechnung (`Paul hat den Wert von <Emma>.`) ist dort ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, '<Variablenname>' einen Wert zuzuweisen, jedoch fehlt der Wert.` (EBNF `placeholder`, `calc_placeholder`, `assignment`).
  * Rechnung in einer Zuweisung: Bei Zahlen wird immer gerechnet, mit und ohne Klammern; verschieden ist nur die Reihenfolge. `Paul hat den Wert von <Emma + 2>.` rechnet zuerst und weist das Ergebnis zu (wie `Paul = Emma + 2`). `Paul hat den Wert von Emma + 2.` weist zuerst den Wert von `Emma` zu und rechnet dann mit `Paul` weiter (wie `Paul = Emma`, dann `Paul += 2`). Das gilt ebenso für `ist` (`Paul ist Emma + 2.`) und für die Synonyme beider Verben; für die Rechnung gilt REQ-SYN-14. Erhält `Paul` dabei seinen Typ, richtet er sich nach dieser Reihenfolge. Beispiel mit `Emma ist 5.`: Bei `Paul hat den Wert von Emma / 2.` wird `Paul` mit der Zuweisung ein `int`, und das Ergebnis der Division (`2,5`) wird nach REQ-SYN-02 mit Warnung gerundet (`2`). Bei `Paul hat den Wert von <Emma / 2>.` wird zuerst gerechnet, und `Paul` ist ein `double` (`2,5`). Bei `heißt` und seinen Synonymen wird ohne Klammern nicht gerechnet, sondern als Text angehängt (siehe oben).
  * `hat den Wert von` ist gleichbedeutend mit `hat den Wert`, auch bei den Synonymen (`besitzt den Wert von` …).
  * Ausnahme `ist` und seine Synonyme („Zuweisung einer Zahl“, `Synonyme.md`, Abschnitt 1): Ein String-Wert wird mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt (`X ist "Apfel".`). Das gilt auch für den Wert einer String-Variable (`Paul heißt "Paul". X ist Paul.` $\rightarrow$ `X` erhält die UTF-8-Byte-Summe von `"Paul"`). Erhält die Variable mit dieser Zuweisung ihren Typ, legt ein Zahl-String (REQ-SYN-02) ihn wie seine Zahl fest, auch ohne Deklaration als `Zahl`: Nach `Emma ist "1,25".` ist `Emma` ein `double` mit dem Wert `1,25`, nach `Emma ist "22".` ein `int` mit dem Wert `22`. Ein Text, der kein Zahl-String ist, ergibt `int` (UTF-8-Byte-Summe). Dasselbe gilt für Felder von Strukturen und für Elemente von Listen und Arrays, die mit einer solchen Zuweisung ihren Typ erhalten.
  * Allgemein gilt: Passt der Wert (Ganzzahl, Gleitkommazahl, String) nicht zum Zuweisungsverb, wird er umgewandelt; das gilt für alle Formen mit `ist`, z. B. auch `X ist das Negative von Y` mit einem String `Y`.
  * Felder von Strukturen und Arrays: Auch hier weist `ist` eine Zahl zu:
    * `Paul ist eine Person, …, sein Wohnort ist "Salzburg"`: `"Salzburg"` wird mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt. Hat das Feld noch keinen Typ, wird es bei dieser ersten Zuweisung ein Zahlfeld (hier `int`, siehe `Zahl` unten); ein Zahl-String legt den Typ wie seine Zahl fest (`sein Gewicht ist "1,25"` $\rightarrow$ `double`).
    * `Das erste Feld von der ersten Zeile vom Spielbrett ist Anna.`: Der Wert von `Anna` wird bei Bedarf in den Elementtyp des Arrays umgewandelt (REQ-SYN-02).
    * `Anna ist der Wert, der im ersten Feld in der ersten Zeile vom Spielbrett steht.`: Der Zusatz `der Wert` unterscheidet diese Form vom einfachen `ist`: Das einfache `ist` weist eine Zahl zu, mit `der Wert` erhält die Variable den Typ des Werts, der ihr zugewiesen wird. Erhält `Anna` dabei ihren Typ, ist es der Typ des gelesenen Werts (`int`, `double` oder `str` wie das Feld), ohne Umwandlung. Das gilt für jeden Wert, der mit `der Wert` aus einer Liste, einem Array oder einem Feld einer Struktur gelesen wird. Hat `Anna` bereits einen anderen Typ, behält sie ihn, und der Wert wird mit Warnung nach REQ-SYN-02 umgewandelt.
  * Eine Variable wechselt ihren Typ nie: Bei jeder späteren Zuweisung mit `ist` (und allen anderen Zuweisungsformen) wird der Wert nach REQ-SYN-02 in den bereits festgelegten Typ umgewandelt. Wird eine bestehende Variable mit einem anderen Typ deklariert (`Anna ist 25. Anna ist ein Text.`, EBNF `type_declaration`), ist das ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine bestehende Variable mit dem Typ <Typ der Variable> in einen anderen Typ umzuwandeln <Typ, in den die Variable konvertiert werden sollte>.`
  * Typen von Strukturfeldern werden bei der ersten Zuweisung an das Feld festgelegt (per Backtracking über die Quelltextreihenfolge), und zwar innerhalb der Bibliothek, in der die Struktur definiert ist. Ist dort keine Typzuweisung möglich, ist der Feldtyp `str`; spätere Zuweisungen anderer Typen (z. B. aus dem Hauptprogramm) werden nach REQ-SYN-02 konvertiert.
  * `Zahl`: Ist etwas als `Zahl` angegeben (`Emma ist eine Zahl.`, Parameterart `Zahl`/`Zahlen` in REQ-SYN-07, ein Feld, das eine Zahl ist), legt die erste Zuweisung fest, ob der Typ `int` oder `double` ist: Wird eine Ganzzahl oder ein Text zugewiesen, der kein Zahl-String ist (REQ-SYN-02), ist der Typ `int`. Wird eine Gleitkommazahl zugewiesen, ist er `double`. Ein Zahl-String zählt dabei wie seine Zahl. Lässt sich der Typ nicht deterministisch bestimmen (z. B. weil im Quelltext keine eindeutige Zuweisung steht), ist er `double`.
    * Der Typ wird von der ersten Zuweisung zurück zur Deklaration bestimmt (Backtracking). Die Variable hat ihn ab ihrer Deklaration und bis zur ersten Zuweisung den Standardwert dieses Typs (`0` bzw. `0,0`). Lässt sich der Typ nicht deterministisch bestimmen, ist der Wert `0,0`.
    * Ein Zahl-String in Anführungszeichen legt den Typ wie seine Zahl fest, da die Zuweisung mit `ist` eine Zahl zuweist: Nach `Emma ist eine Zahl. Emma ist "1,25".` ist `Emma` ein `double` mit dem Wert `1,25`. Der String wird dabei mit Warnung nach REQ-SYN-02 in die Zahl umgewandelt.
    * Bei der Parameterart `Zahl`/`Zahlen` zählt nur eine Zuweisung im Funktionskörper; das beim Aufruf übergebene Argument zählt nicht. Steht im Funktionskörper keine eindeutige Zuweisung an den Parameter, ist er ein `double` (Beispiele 21–25).
  * Standardwerte: String `""` (leerer String, Länge 0), Int `0`, Double `0,0`. Eine Variable kann ohne Wert deklariert werden (`Anna ist ein Text.`, `Emma ist eine Zahl.`, `Lena ist eine Gleitkommazahl.`, EBNF `type_declaration`). Bis zu ihrer ersten Eingabe oder Zuweisung hat sie den Standardwert ihres Typs (`""`, `0`, `0,0`). Wird sie vorher gelesen, gibt es die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable <Name> hat hier noch keinen Wert.`. Beispiel: `Anna ist ein Text. Max heißt Anna + "3". Anna hat den Wert "52".` $\rightarrow$ `Max` ist `"3"`, mit dieser Warnung in der zweiten Zeile. (Statt `+` ist auch `plus` zulässig: `Max heißt Anna plus "3".`)
* REQ-SYN-02 (Deterministische Typkonvertierung):
  * Zahl $\rightarrow$ String: Konvertierung in Dezimaldarstellung (`2` $\rightarrow$ `"2"`); Gleitkommazahlen mit Komma (`1,25`).
  * String $\rightarrow$ Zahl: Ist der String ein gültiges Zahl-Literal (EBNF `number_literal`), wird er in diese Zahl umgewandelt (`"22"` $\rightarrow$ `22`, `"1,25"` $\rightarrow$ `1,25`, `"-5"` $\rightarrow$ `-5`, `"1e5"` $\rightarrow$ `1 * 10^{5}`); ein solcher String heißt Zahl-String und hat den Typ seiner Zahl (`"22"` $\rightarrow$ `int`, `"1,25"` $\rightarrow$ `double`, `"1e5"` $\rightarrow$ `int`, REQ-LEX-03). Überall, wo ein Text in eine Zahl umgewandelt wird (Rechnung, Vergleich, Zuweisung mit `ist`), zählt auch ein Zahl-String mit führendem `+` als diese Zahl (`"+5"` $\rightarrow$ `5`), mit der Warnung für ein Zahl-Literal. Als gespeicherter Text (`heißt`, `hat den Wert`) bleibt er `"+5"`. Führender und nachstehender Leerraum eines Zahl-Strings zählt bei der Umwandlung in eine Zahl nicht mit; Leerraum sind Leerzeichen und Tabulatoren. `" 5 "` ist ein Zahl-String und zählt als `5`, auch in Vergleichen (REQ-SYN-15) und bei der Zuweisung mit `ist` (nach `X ist " 5 ".` ist `X` ein `int` mit dem Wert `5`, REQ-SYN-01); wird `" 5 " plus 1` in einer Zahl gespeichert, ist es die Zahl `6`. Als Text behält der Zahl-String seinen Leerraum; wird das Ergebnis einer Rechnung mit einem solchen Zahl-String in einem Text gespeichert, wird der Leerraum mitverrechnet (`" 5 " plus 1` in einem Text gespeichert $\rightarrow$ der Text `" 6 "`; Regeln: REQ-SYN-14). Jeder andere String, also ein Text (`"Anna"` $\rightarrow$ `382`) oder ein String mit gemischtem Inhalt (z. B. `"Anna22"`), wird durch Aufsummierung seiner vorzeichenlosen UTF-8-Bytes (nicht Codepoints) umgewandelt. In der Byte-Summe zählt alles mit, was im String steht, auch führender und nachstehender Leerraum (`" e5 "` $\rightarrow$ `218`). Ausnahme: Ein String, der nur aus Leerraum besteht, ergibt `0` (nach `X ist "   ".` ist `X` ein `int` mit dem Wert `0`), wie eine Eingabe nur aus Leerraum (REQ-SYN-18); er ist kein Zahl-String, und es erscheint die Warnung `[WARNUNG]: String wird implizit in eine Zahl konvertiert.` Das gilt überall, wo ein String in eine Zahl umgewandelt wird, auch bei Subtraktion, Division und Vergleichen (REQ-SYN-14, REQ-SYN-15). In einer Rechnung gilt die Umwandlung nur während der Rechnung: Wird das Ergebnis in einer String-Variable gespeichert, wird es vorher wieder in einen String umgewandelt (REQ-SYN-16). In allen Fällen wird bei jeder impliziten Konvertierung eine Warnung inkl. Zeilennummer ausgegeben: bei der Byte-Summe `[WARNUNG]: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe).`, bei einem Zahl-Literal `[WARNUNG]: String wird implizit in eine Zahl konvertiert.` (Datei, Zeile und Spalte nach NFR-03). Steht der Inhalt des Strings beim Kompilieren nicht fest (z. B. nach einer Eingabe), steht auch nicht fest, welche der beiden Warnungen gilt. Der Kompiler gibt dann keine dieser Warnungen aus; stattdessen gibt das erzeugte Programm bei der Umwandlung sofort die passende Warnung aus und läuft weiter: `[WARNUNG]: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe).` bzw. `[WARNUNG]: String wird implizit in eine Zahl konvertiert.` Die Warnung zur Laufzeit erscheint auf stderr und enthält weder Datei noch Zeile und Spalte (REQ-SEM-06, NFR-03).
  * String $\rightarrow$ Double: Der String wird nach obiger Regel in eine Zahl umgewandelt; ist sie eine Ganzzahl, wird sie danach in einen `double` umgewandelt.
  * Int $\rightarrow$ Double: implizit, ohne Warnung, auch bei den Argumenten eines Funktionsaufrufs (REQ-SYN-07). Ausnahme: beim Anlegen einer gemischten Liste und beim Hinzufügen zu einer Liste mit Warnung (REQ-SYN-01).
  * Double $\rightarrow$ Int: Es wird mathematisch zur geraden Zahl gerundet (Banker's Rounding: `2,5` $\rightarrow$ `2`, `3,5` $\rightarrow$ `4`, `-2,5` $\rightarrow$ `-2`). Bei jeder solchen Umwandlung wird eine Warnung ausgegeben. Wird eine Gleitkommazahl in einer Ganzzahlvariable gespeichert (Zuweisung oder Eingabe) und steht das beim Kompilieren fest, lautet die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, '<Gleitkommazahl>' in die Ganzzahlvariable '<Variablenname>' zu speichern. Es wird der Wert '<Ganzzahlwert nach der Rundung>' in die Variable gespeichert.` Derselbe Text gilt, wenn die Gleitkommazahl in einem Element einer Liste oder eines Arrays aus Ganzzahlen oder in einem Ganzzahlfeld einer Struktur gespeichert wird; für `<Variablenname>` steht dann eine Beschreibung des Elements: bei einer Liste `Position <Position> der Liste <Name>` (z. B. `Position 2 der Liste Flurina`), bei einem Array `Position <Position> des Arrays <Name>` (z. B. `Position 2 des Arrays Regal`; bei einem zweidimensionalen Array `Position <Position> in der Zeile <Zeile> des Arrays <Name>`) und bei einem Strukturfeld `Feld <Feldname> von <Name>` (z. B. `Feld Alter von Paul`). Die Beschreibung lautet immer so, unabhängig von der Schreibweise in der Anweisung (`Das zweite Feld vom Regal …` $\rightarrow$ `Position 2 des Arrays Regal`). Steht die Position beim Kompilieren nicht fest oder wird das Element ohne Position angesprochen (z. B. beim Hinzufügen zu einer Liste), entfällt die Position: `Liste <Name>` bzw. `Array <Name>`. Steht bei einem zweidimensionalen Array nur die Position oder nur die Zeile nicht fest, entfallen beide Angaben, und es steht nur `Array <Name>`. Wird die Position durch eine Variable angegeben und ist deren Wert beim Kompilieren deterministisch ermittelbar, steht die Position fest und wird als Zahl genannt (`Emma ist 2.` und die Position `Emma` $\rightarrow$ `Position 2 der Liste Flurina`). Ergibt es sich erst zur Laufzeit (z. B. bei der Eingabe von `12,5` oder `1e-5` in eine `int`-Variable, REQ-SYN-18), gibt das Programm sofort die Warnung `[WARNUNG]: Es wird versucht, '<Gleitkommazahl>' als Ganzzahl zu speichern. Es wird der Wert '<Ganzzahlwert nach der Rundung>' gespeichert.` aus und läuft weiter. Die Warnung zur Laufzeit erscheint auf stderr, enthält weder Datei noch Zeile und Spalte und nennt keinen Variablennamen (REQ-SEM-06, NFR-03). Für Argumente eines Funktionsaufrufs gilt der Text aus REQ-SYN-07, für die Wiederholung eines Texts (`"Anna"` mal `2,5`) gelten die Texte aus REQ-SYN-14.
  * Ganzzahl im Vergleich mit Gleitkommazahl: Die Ganzzahl wird in eine Gleitkommazahl umgewandelt.
  * Währungen: Ein Wert mit Währungsangabe wird automatisch als `double` gespeichert (Multiplikation mit `1,0`), auch ohne Komma (`5000€` $\rightarrow$ `5000,0`). Als Währungsangabe gelten die international anerkannten Währungssymbole (z. B. `€`); gibt es für eine Währung kein solches Symbol, gilt ihre erkennbare Abkürzung (z. B. `CHF` für den Schweizer Franken). Ausgeschriebene Währungen (z. B. `Euro`) werden als Variablennamen erkannt. Die Liste der Symbole und Abkürzungen steht in `Synonyme.md`, Abschnitt 10 (alle Unicode-Währungssymbole der Kategorie `Sc`, für Währungen ohne Symbol die Codes nach ISO 4217).
  * Einheiten: Ein Wert mit der Einheit `km`, `m`, `g`, `kilo` oder `Kilo` (REQ-SYN-17) wird ebenso als `double` gespeichert, auch ohne Komma (`5 g` $\rightarrow$ `5,0`; `100 km` $\rightarrow$ `100,0`). `Jahr` und `Jahre` legen keinen Typ fest (`20 Jahre` bleibt `20`).
* REQ-SYN-03 (Referenzen, Deep Copy & Speicherverwaltung):
  * Deep Copy: Die Verben übergibt, kopiert, schenkt sowie Standardzuweisungen und die Übergabe von Strukturen erzeugen eine tiefe Kopie von Listen/Strukturen.
  * Bei `schenkt`, `vermacht` und `vererbt` wird nach dem Erzeugen der tiefen Kopie die Quelle geleert, sofern sie eine Variable ist: Die Variable bleibt bestehen und enthält danach eine leere Liste bzw. den Standardwert ihres Typs (REQ-SYN-01). Eine bestehende Liste wird mit `Emma schenkt Flurina ihre Liste.` verschenkt (REQ-SYN-13). Eine Liste, die direkt in der Anweisung steht und zuvor in keine andere Variable geschrieben wurde (`Lisa schenkt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2 und 3.`), wird nicht geleert; beide Variablen behalten ihre Liste (REQ-SYN-13).
  * Referenz: Das Verb zeigt und seine Synonyme (`Synonyme.md`, Abschnitt 5, z. B. `teilt mit`) erzeugen eine Referenz. `teilt` ohne `mit` oder `durch` ist ungültig; `teilt … durch …` ist eine Division (REQ-SYN-14).
  * Argumente werden an Funktionen immer als tiefe Kopie übergeben, außer der Parameter ist als Referenz deklariert: `Lisa übernimmt drei Zahlen, wobei die erste "Geschwindigkeit" heißt und eine Referenz ist, und die zweite heißt "Auto".`
  * Endet der Scope einer lokalen Variable, auf die Referenzen von außen zeigen, erhalten diese Referenzen vor Scope-Ende automatisch eine tiefe Kopie; die lokale Variable wird anschließend vom Garbage Collector freigegeben. Eine Referenz hält kein Objekt künstlich am Leben.
  * Speicher wird automatisch über einen Garbage Collector verwaltet.
* REQ-SYN-04 (Case-Modifikation): ruft / schreit / brüllt wandelt die Ausgabe in Großbuchstaben (UPPERCASE), flüstert / tuschelt / spricht leise in Kleinbuchstaben (lowercase) um (Synonyme: `Synonyme.md`, Abschnitt 2, einschließlich `tuscheln` und `leise sprechen`).
  * Die Umwandlung betrifft nur die Ausgabe, nicht den gespeicherten Wert.
  * Sie ist Unicode-korrekt für Umlaute (ä ↔ Ä usw.) und locale-unabhängig; `ß` wird zu `ẞ`.
* REQ-SYN-05 (Modularisierung): Code nach `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` kann mit `int main() {...}` in C oder C++ oder mit `if __name__ == "__main__":` verglichen werden. Details: REQ-MOD-06, REQ-MOD-08.
* REQ-SYN-06 (Dateisystem): `notiert sich:` und `schreibt sich auf:` öffnen im Append-Modus, `wird mit: "..." überschrieben` im Write-Modus, `liest` im Read-Modus, jeweils UTF-8-kodiert mit automatischem Zeilenumbruch beim Schreiben.
  * Der Zeilenumbruch ist immer `\n`.
  * Werden Variablen geschrieben, werden sie zuerst in einen String konvertiert.
  * `liest` liefert den gesamten Dateiinhalt als `str`.
  * Zur Laufzeit gelesene Dateien werden auf gültiges UTF-8 geprüft. Ungültiges UTF-8 führt zu einem Laufzeitfehler; die Datei wird vorher, sofern möglich, sauber geschlossen.
  * Fehler bei Dateioperationen sind Laufzeitfehler (REQ-SEM-06). Die Meldung erscheint auf stderr und enthält keine Zeilennummer (REQ-SEM-06). Abweichend von den übrigen Laufzeitfehlern endet das Programm bei einem Dateifehler mit dem Exit-Code `3` (Dateifehler, NFR-04).
  * Existiert eine Datei beim Schreiben zur Laufzeit nicht, wird sie angelegt, samt fehlender Verzeichnisse ihres Pfads; danach wird geprüft, ob sie wirklich angelegt wurde. Gelingt das nicht: `[LAUFZEITFEHLER]: Die Datei <Dateiname> konnte nicht angelegt werden.`
  * Existiert eine Datei beim Lesen nicht, wird sie nicht angelegt; das ist ein Laufzeitfehler (Exit-Code `3`): `[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht vorhanden.`
  * Relative Pfade werden bei der Ausführung vom Ordner aus aufgelöst, in dem das erzeugte Programm liegt, nicht vom Arbeitsverzeichnis. Das Arbeitsverzeichnis gilt nur für Pfade, die dem Kompiler auf der Kommandozeile übergeben werden (REQ-CLI-01). Liegt das Programm in `/` und steht im Quelltext `../../test.txt`, wird `/test.txt` verwendet; liegt es in `/home/testuser/Documents/Programm`, wird `/home/testuser/test.txt` verwendet.
  * Meldungstexte:
    * `[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht vorhanden.` (beim Lesen)
    * `[LAUFZEITFEHLER]: In die Datei <Dateiname> kann durch fehlende Schreibrechte nicht geschrieben werden.`
    * `[LAUFZEITFEHLER]: Die Datei <Dateiname> kann durch fehlende Leserechte nicht gelesen werden.`
    * `[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht in UTF-8 codiert.`
  * Platzhalter in den geschriebenen String-Literalen werden wie bei Ausgaben ersetzt (REQ-SEM-01).
  * Dateinamen stehen in der Erstversion immer fest im Quelltext; Dateinamen aus Variablen oder Eingaben gibt es nicht.
* REQ-SYN-07 (Funktionsparameter und Rückgabe):
  * Parameter werden im Funktionskörper mit einer Parameter-Phrase deklariert (EBNF `function_param_decl`), z. B. `Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.`, `Auto übernimmt 2 Texte.`, `Rad nimmt eine Variable.`, `Seilbahn nimmt zwei Texte entgegen.`, `Rad übernimmt eine Zahl, wobei diese "Anna" heißt.`, `Flurina übernimmt einen Text, welcher "Anna" heißt.` (`welcher`/`welche`/`welches` je nach Parameterart, z. B. `Rad übernimmt eine Zahl, welche "Anna" heißt.`)
  * Eine Funktion ohne Parameter-Phrase hat 0 Parameter.
  * Parametertypen werden entweder in der Phrase deklariert (`Zahl`/`Zahlen` $\rightarrow$ `int` oder `double` nach der ersten Zuweisung im Funktionskörper, ohne eindeutige Zuweisung dort `double`, REQ-SYN-01; `Gleitkommazahl` $\rightarrow$ `double`, `Text`/`Texte` $\rightarrow$ `str`, Struktur) oder per Backtracking aus der ersten Zuweisung im Funktionskörper ermittelt. Findet bei einem Parameter ohne Typangabe (`Variable`, `Parameter`) keine Zuweisung statt, ist der Typ `str`. Beispiel:
    ```text
    Emma merkt sich: 'Emma nimmt vier Parameter, wobei die erste "Anna" heißt und eine Zahl ist, die zweite Variable "Auto" heißt, die dritte Variable eine Gleitkommazahl ist und "Haus" heißt, und die vierte "Baum" heißt.
    Anna wird um 5 erhöht.
    Auto bekommt den Wert 0,5.
    '.
    ```
    Ergebnis: Rückgabetyp `void`; `Anna` `int` (`Zahl`, die erste Zuweisung verwendet die Ganzzahl `5`), `Auto` `double`, `Haus` `double`, `Baum` `str`.
  * Unbenannte Parameter werden automatisch nach dem Alphabet benannt: `A` bis `Z`, dann `Ä`, `Ö`, `Ü`, `ẞ` (30 Namen). Diese Reihenfolge (Umlaute und `ẞ` nach `Z`) gilt für alle Längen.
  * Die Namen werden nur an unbenannte Parameter vergeben, der Reihe nach: Bei `Lisa übernimmt drei Zahlen, wobei die erste "Geschwindigkeit" heißt …, und die zweite heißt "Auto".` heißt der dritte Parameter `A`.
  * Auch automatisch erzeugte Namen müssen REQ-LEX-01 entsprechen; Namen aus zwei Großbuchstaben (`AA`, `AB` …) sind daher nicht zulässig.
  * Ab dem 31. unbenannten Parameter: `Aa`, `Ab`, … `Az`, `Aä`, `Aö`, `Aü`, `Aß`, dann `Ba`, `Bb`, … nach demselben Schema. Übersprungen werden die Namen aus der Begleitdatei `Blacklist.txt` (ein Name je Zeile); der Vergleich beachtet die Groß- und Kleinschreibung nicht. Diese Liste gilt nur für die automatische Vergabe; vom Benutzer vergebene Namen werden nicht mit ihr abgeglichen: Wer einen dieser Namen selbst vergibt, darf das.
  * Übersprungen werden außerdem alle Namen, die als Namen verboten sind (REQ-LEX-01): Wertnomen (z. B. `Wert`, `Zahl`, `Name`), Schlüsselnomen (z. B. `Feld`, `Kopf`) sowie Pronomen, Artikel und Schlüsselwörter (z. B. `Er`, `Es`, `Im`, `Am`).
  * Die Anzahl unbenannter Parameter ist (zumindest in der Theorie) unbegrenzt. Sind alle Namen einer Länge vergeben, wird ein Buchstabe mehr verwendet. Auch längere Namen enthalten die Umlaute und `ß`, jeweils nach `z` (`a` … `z`, `ä`, `ö`, `ü`, `ß`; am Anfang `A` … `Z`, `Ä`, `Ö`, `Ü`, `ẞ`): `Aaa`, `Aab`, … `Aaz`, `Aaä`, `Aaö`, `Aaü`, `Aaß`, `Aba`, … bis `ẞßß`, danach `Aaaa`, ….
  * Die Namen werden auch bei gemischt benannten und unbenannten Parametern der Reihe nach an die unbenannten vergeben: Bei `Zug übernimmt vier Texte, wobei der erste "Paul" und der dritte "Anna" heißen.` heißen der zweite und vierte Parameter `A` und `B`; bei `… wobei der erste "Paul" und der zweite "Anna" heißen.` der dritte und vierte; bei `… wobei der dritte "Paul" und der vierte "Anna" heißen.` der erste und zweite.
  * Argumente werden den Parametern nach Typen zugeordnet: Das n-te Argument eines Typs wird dem n-ten Parameter desselben Typs übergeben (Beispiel: Parametertypen `int, int, double, string, int, string`, Argumenttypen `int, int, int, double, string, string` $\rightarrow$ die drei `int`-Argumente gehen der Reihe nach an die drei `int`-Parameter, der `double` an den `double`, die beiden Strings der Reihe nach an die beiden String-Parameter).
  * Reihenfolge der Zuordnung: zuerst die benannten Argumente an die gleichnamigen Parameter, dann die übrigen Argumente nach Typen (wie oben), dann die danach noch übrigen Argumente der Reihe nach an die noch freien Parameter, mit Umwandlung, und Warnung nach REQ-SYN-02.
  * Passt der Typ eines Arguments nicht zum Typ des Parameters, dem es zugeordnet wird, wird es immer nach REQ-SYN-02 umgewandelt. Bei einer Umwandlung zwischen Zahl und Text und bei Double $\rightarrow$ Int wird eine Warnung ausgegeben; Int $\rightarrow$ Double geschieht ohne Warnung (REQ-SYN-02). Text der Warnung: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Übergabewert '<Wert>' für Parameter '<Parametername>' wird implizit von <Typ des Übergabewerts> nach <Typ des Parameters> umgewandelt.`
  * Werden einer Funktion mehr Argumente übergeben, als sie Parameter annimmt, ist das ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Funktion '<Funktionsname>' wurden zu viele Parameter übergeben. Erwartet werden <Anzahl erwartet>, übergeben wurden <Anzahl übergeben>.`
  * Werden einer Funktion weniger Argumente übergeben, als sie Parameter annimmt, ist das ebenfalls ein Fehler; fehlende Parameter erhalten keinen Standardwert: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Funktion '<Funktionsname>' wurden zu wenige Parameter übergeben. Erwartet werden <Anzahl erwartet>, übergeben wurden <Anzahl übergeben>.`
  * Als Parameter ist jeder Typ zulässig, sofern er vor der Funktion deklariert und definiert wurde (eine Struktur, die erst nach der Funktion definiert wird, ist in der Funktion unbekannt $\rightarrow$ Fehler).
  * Eine Funktion hat genau einen Rückgabewert; mehrere Werte werden über eine Struktur zurückgegeben. Der Rückgabetyp ist der Typ des zurückgegebenen Werts; ohne Rückgabe ist er `void`. Mit `Die Funktion endet hier.` endet ein Aufruf vorzeitig und gibt den Standardwert des Rückgabetyps zurück (REQ-SEM-07).
  * Ein Aufruf ohne Verwendung des Rückgabewerts ist erlaubt. Wird das Ergebnis einer Funktion ohne Rückgabewert einer Variable zugewiesen, ist das ein Fehler.
  * Aufrufe ohne Argumente: `<Funktion> wird ausgeführt.` (Ergebnis wird verworfen); mit Ergebnis: `<Funktion> wird von <Variable> ausgeführt und merkt sich das Ergebnis.` bzw. `<Variable> führt <Funktion> aus und speichert das Ergebnis ab.` (Synonyme: `Synonyme.md`, Abschnitt 4).
  * Aufruf mit einem Argument: `Rad wird die Zahl 2 gegeben.` oder mit einer übergebenden Variable `Emma übergibt Flurina "Emma".`: `Emma` ist nur die Übergebende, der Parameter von `Flurina` erhält den String `"Emma"`, das Ergebnis wird verworfen. Platzhalter in Argumenten werden ausgewertet: Bei `Emma übergibt Flurina "<Emma>".` erhält der Parameter den Wert von `Emma`. Ist `Flurina` keine Funktion, sondern eine Variable, wird der Wert in `Flurina` geschrieben, mit der Zuweisung, die zum Typ von `Flurina` passt (`Emma übergibt Paul "Hallo".` $\rightarrow$ `Paul` erhält `Hallo`, bei einer Zahlvariable nach REQ-SYN-02 umgewandelt). Ein Argument in Anführungszeichen ist immer ein String, auch wenn es nur aus einem Platzhalter besteht (`"<Emma>"` $\rightarrow$ `"22"`). Existiert `Paul` weder als Funktion noch als Variable, ist das ein Fehler wie beim Aufruf einer nicht existierenden Funktion (REQ-FILE-08). Aufruf mit Text-Argumenten: `Seilbahn werden die Texte "a" und "b" gegeben.`; die Angabe `die Texte` ist optional.
  * Benannte Argumente (`für <Funktion>.<Parameter>`) werden nur verwendet, wenn die Argumente nicht in der deklarierten Reihenfolge übergeben werden. Bei `Zug übernimmt zwei Zahlen, wobei der erste "Hallo" heißt, und die zweite "Bus".` setzt `Zug werden "eins" für Zug.Bus und "zwei" für Zug.Hallo übergeben.` den Parameter `Bus` auf `"eins"` und `Hallo` auf `"zwei"`; `Zug werden "eins" und "zwei" übergeben.` setzt `Hallo` auf `"eins"` und `Bus` auf `"zwei"`.
  * Da die Parameter von `Zug` als Zahlen deklariert sind, werden die übergebenen Texte in Zahlen umgewandelt (REQ-SYN-02).
  * Benannte und unbenannte Argumente dürfen in einem Aufruf gemischt werden: Zuerst werden die benannten Argumente ihren Parametern zugeordnet, danach die unbenannten der Reihe nach den übrigen Parametern. Beispiel: Bei `Zug werden "eins" und "zwei" für Zug.Hallo übergeben.` erhält `Hallo` den Wert `"zwei"` und `Bus` den Wert `"eins"`, jeweils in eine Zahl umgewandelt.
  * Ein benanntes Argument `für Zug.Hallo` hat dieselbe Form wie der qualifizierte Name der Funktion `Hallo` einer Bibliothek `Zug` (REQ-MOD-05). Besitzt eine eingebundene Bibliothek `Zug` die Funktion `Hallo` und besitzt die Datei (Bibliothek oder Hauptprogramm), die diese Bibliothek einbindet, eine Funktion `Zug` mit dem Parameter `Hallo`, ist das ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Funktion '<Funktionsname>' in der Bibliothek '<Bibliothekname>' in der Zeile <Zeile der Funktion> kann nicht vom Parameter '<Parametername>' von der Funktion '<Funktionsname>' unterschieden werden.` `<Datei>:<Zeile>:<Spalte>` am Anfang der Meldung ist die Stelle, an der der Parameter deklariert ist; die Zeile des Parameters steht damit schon in der Meldung. `<Zeile der Funktion>` ist die Zeile, in der die Funktion der Bibliothek steht.
  * Eine Funktion darf nicht vor ihrer Definition aufgerufen werden; der Parser sammelt dafür einen Fehler, der die Kompilierung verhindert. Wechselseitige Rekursion ist dadurch ausgeschlossen.
  * Direkte Rekursion ist nur erlaubt, wenn zwischen dem Beginn der Funktion und dem eigenen Aufruf eine Variable, die verändert und als Parameter übergeben wird, in der Bedingung einer Wenn-Verzweigung steht. Geprüft wird per Backtracking vom eigenen Aufruf zurück bis zum Funktionsanfang: Alle veränderten Variablen werden gemerkt, dann wird geprüft, ob eine davon, die als Parameter übergeben wird, in einer solchen Bedingung vorkommt. Andernfalls ist die Rekursion ein Fehler.
* REQ-SYN-08 (Gültigkeitsbereiche):
  * Variablen sind nur innerhalb der Funktion, Schleife oder Verzweigung gültig, in der sie definiert wurden.
  * Funktionen dürfen Top-Level-Variablen lesen und ändern.
  * Es gibt keine Verdeckung: Eine Zuweisung in einem inneren Block an einen Namen, der außen bereits existiert, ändert die äußere Variable.
  * Die Bedingung einer do-while-Schleife darf Variablen verwenden, die erst in ihrem Schleifenkörper definiert werden; die Bedingung einer while-Schleife nicht.
  * Funktionen und Strukturen folgen REQ-MOD-05 bis REQ-MOD-07.
  * Eine Funktion sieht nur Top-Level-Variablen, die vor ihr definiert wurden.
  * Ein Parameter mit dem Namen einer Top-Level-Variable ist ein Fehler. Dasselbe gilt für eine Variable, die in einem Block (Funktion, Schleife oder Verzweigung) definiert wird und den Namen einer Top-Level-Variable trägt. Meldung in beiden Fällen: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine Top-Level-Variable noch einmal zu definieren.` Eine Zuweisung an eine dort sichtbare Top-Level-Variable definiert keine Variable, sondern ändert die Top-Level-Variable (keine Verdeckung). Bei einer Variable in einem Block tritt der Fehler daher nur auf, wenn die Top-Level-Variable dort nicht sichtbar ist (z. B. weil sie erst nach der Funktion definiert wird) oder wenn die Variable ausdrücklich deklariert wird (`Anna ist eine Zahl.`).
  * Bibliotheken geben neben Funktionen und Strukturen auch ihre Top-Level-Variablen weiter (REQ-MOD-05, REQ-MOD-06).
  * Da Top-Level-Code einer Bibliothek nie ausgeführt wird (REQ-MOD-08), hat eine exportierte Top-Level-Variable einer Bibliothek den Standardwert ihres Typs (REQ-SYN-01), bis ihr zum ersten Mal ein Wert zugewiesen wird – egal in welcher Datei diese Zuweisung steht (in einer Funktion der Bibliothek, im Hauptprogramm oder in einer anderen Bibliothek, die sie einbindet). Beispiel: Steht in der Bibliothek auf oberster Ebene `Anna ist 5.`, ist `Anna` eine Ganzzahl mit dem Wert `0`, bis diese erste Zuweisung ausgeführt wird.
  * Eine Top-Level-Variable einer eingebundenen Bibliothek wird wie deren Funktionen und Strukturen mit `<Bibliothekname>.<Variablenname>` angesprochen, in der eigenen Datei unqualifiziert. Zuweisung und Verwendung sind dieselben wie bei jeder anderen Variable.
  * Eine Funktion, die Top-Level-Variablen ihrer Bibliothek liest oder ändert, verhält sich überall gleich, egal ob sie in der eigenen Bibliothek, im Hauptprogramm oder in einer anderen Bibliothek aufgerufen wird. Auch die Top-Level-Variable verhält sich überall gleich: Die Funktionen der Bibliothek und alle Dateien, die die Bibliothek einbinden, arbeiten mit derselben Variable.
  * Überschreiben von Parametern: Schreibt eine Funktion einen Parameter, bevor sie seinen übergebenen Wert gelesen hat – egal ob sie ihn danach liest oder nie liest –, erscheint die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable '<Parametername>', die der Funktion '<Funktionsname>' übergeben wird, wird geschrieben, bevor der übergebene Wert verwendet wird.` Die Position der Meldung (NFR-03) ist die Stelle, an der der Parameter geschrieben wird.
    * Die Warnung gilt in jeder Funktion, auch im Hauptprogramm und in Bibliotheken ohne Top-Level-Variablen.
    * `<Parametername>` ist der Name des Parameters (z. B. `A` oder `Anna`), nicht der Name der übergebenen Variable.
    * Die Funktion wird so genannt, wie sie an dieser Stelle aufgerufen würde: in der eigenen Datei nur mit `<Funktionsname>` (REQ-MOD-05). Dort, wo der Name einer anderen Bibliothek nötig ist, qualifiziert (`Mathe_einfach.Multiplizieren` aus `Mathe_schwer.deu`).
* REQ-SYN-09 (Implizite Deklaration): Anweisungen, in denen das Subjekt ein Ergebnis erhält (Zuweisung, Rechnung, Eingabe, Lesen einer Datei, Lesen aus einer Liste, Auswahl, Funktionsaufruf mit „merkt sich“, Zufallszahl), deklarieren das Subjekt bei der ersten Verwendung. Bei `Lisa übergibt Flurina eine Liste …` werden sowohl `Lisa` als auch `Flurina` erzeugt (Beispiel 27). Lesender Zugriff auf eine nicht deklarierte Variable (z. B. `X sagt seinen Wert.` mit unbekanntem `X`) ist ein Fehler. Eine Deklaration ohne Wert (`Anna ist ein Text.`, REQ-SYN-01) deklariert die Variable ebenfalls; lesender Zugriff danach ist kein Fehler.
* REQ-SYN-10 (Wertnomen): Wertnomen wählen aus, was angesprochen wird. Ihre Kategorien legt `Synonyme.md`, Abschnitt 8 fest:
  * Nur Zahlen (z. B. `Alter`, `Größe`, `Gewicht`, `Reichweite`, `Zahl`): beziehen sich auf den Wert einer Zahlvariable (`int` oder `double`).
  * Nur Text (z. B. `Name`, `Namen`, `Eingabe`): beziehen sich auf den Wert einer Textvariable.
  * Jeder Typ (z. B. `Wert`, `Ergebnis`): beziehen sich sowohl auf Text- als auch auf Zahlvariablen.
  * Hat eine Strukturvariable ein Feld mit dem Namen des Wertnomens (z. B. `Alter`), bezieht sich das Wort auf dieses Feld.
  * Passt ein Wertnomen nicht zum Typ der Variable, wird der Wert für diese Verwendung konvertiert; Wert und Typ der Variable ändern sich nicht (z. B. gibt `Flurina ist 55. Flurina sagt ihren Namen.` die Zahl `55` als Text aus). Bei dieser Umwandlung wird eine Warnung ausgegeben. Von Zahl nach Text: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird für das Wertnomen '<Wertnomen>' in einen Text umgewandelt.` Von Text nach Zahl: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Der Text '<Wert>' wird für das Wertnomen '<Wertnomen>' in eine Zahl umgewandelt.` `<Wert>` ist der Wert der Variable vor der Umwandlung; steht er beim Kompilieren noch nicht fest, steht dort der Standardwert des Typs (wie bei der Warnung zu „heißt“, REQ-SYN-01). `<Wertnomen>` ist das Wertnomen in seiner Grundform (Nominativ Singular), ohne Artikel oder Possessivpronomen, auch wenn es in der Anweisung gebeugt steht (im Beispiel steht `Namen`, genannt wird `Name`). Bei der Umwandlung von Text nach Zahl erscheint nur diese Warnung, nicht zusätzlich die Warnung aus REQ-SYN-02. Beim Suchen in Listen, Arrays und Strukturen gelten stattdessen die Warnungen aus REQ-SYN-13.
* REQ-SYN-11 (Strukturen):
  * Unbekannte Felder und doppelt initialisierte Felder bei der Instanziierung sind Fehler.
  * Nicht initialisierte Felder erhalten den Standardwert ihres Typs (REQ-SYN-01) mit Warnung.
  * Ein Feld `Name` oder `Namen` erhält, falls die Struktur es besitzt und es nicht initialisiert wird, standardmäßig den Namen der Variable (Beispiel 30). Für andere Felder gilt das nicht.
  * Feldzugriff: `<Variablenname im Genitiv> <Feldname>` (z. B. `Pauls Alter`, Genitiv nach REQ-LEX-09) oder `<Feldname> von <Variablenname>`.
  * Lesen eines Feldes in eine Variable: `Anna ist der Wert, der im Feld Alter der Struktur Paul steht.` (EBNF `value_read`; `Paul` ist die Strukturvariable). Typ einer neuen Variable: Typ des gelesenen Werts (REQ-SYN-01).
  * Zuweisen an ein Feld: `Das Feld Alter der Struktur Paul ist 5.` (EBNF `struct_field_reassign`; `Paul` ist die Strukturvariable). Hat das Feld schon einen Typ, wird der Wert bei Bedarf nach REQ-SYN-02 in diesen Typ umgewandelt (REQ-SYN-01). Statt `ist` darf jedes Zuweisungsverb mit seinen Synonymen stehen (`Synonyme.md`, Abschnitt 1: „Zuweisung einer Zahl“, „Zuweisung eines Texts“, „Zuweisung (Typ aus dem Wert)“, „Neuzuweisung“; EBNF `element_value`): `Das Feld Name der Struktur Paul heißt "Paul".`, `Das Feld Alter der Struktur Paul hat den Wert 5.`, `Das Feld Alter der Struktur Paul wird nun der Wert 5 übergeben.` Für den Wert gelten die Regeln des Verbs wie bei einer Variable (REQ-SYN-01); danach wird er bei Bedarf in den Typ des Felds umgewandelt.
  * Wert suchen und lesen: `Anna liest aus Paul die Zahl 22.` (EBNF `list_operation`; `Paul` ist die Strukturvariable) liest wie bei Listen (REQ-SYN-13) das erste Vorkommen dieses Werts; `Anna` erhält den Wert, die Struktur bleibt unverändert. Gesucht wird in der Reihenfolge, in der die Felder definiert wurden; durchsucht werden nur die Felder, deren Typ zum Wertnomen passt (REQ-SYN-10). Hat kein Feld einen zum Wertnomen passenden Typ (`die Zahl 22` bei lauter Textfeldern), werden alle Felder durchsucht und wie bei einer Liste verglichen, deren Elementtyp nicht zum Wertnomen passt (REQ-SYN-13): Der gesuchte Wert wird für den Vergleich nach REQ-SYN-02 in einen Text umgewandelt (`22` $\rightarrow$ `"22"`) und mit den Textfeldern verglichen; die Felder werden nicht umgewandelt. Bei einem Treffer erhält `Anna` den ursprünglichen Wert des Felds (den Text `"22"`). Die Warnung der Umwandlung (Text: REQ-SYN-13) erscheint einmal je Anweisung, nicht je verglichenem Feld. Gefunden wird nur ein Feld, das Zeichen für Zeichen dem Text `"22"` gleicht. Für die Gegenrichtung (`den Namen "Anna"` bei lauter Zahlfeldern) gilt dasselbe wie bei Listen: Der gesuchte Text wird in eine Zahl umgewandelt (`382`) und mit den Zahlfeldern verglichen (REQ-SYN-13). Heißt das Wertnomen wie ein Feld der Struktur (`Anna liest aus Paul das Alter 22.`), wird nur dieses Feld durchsucht (REQ-SYN-10), nicht die übrigen Felder mit passendem Typ. Die Synonyme (`Synonyme.md`, Abschnitt 5) und die Wertnomen (`Synonyme.md`, Abschnitt 8) gelten wie bei Listen. Typ einer neuen Variable: Typ des gelesenen Werts (REQ-SYN-01).
    * Steht beim Kompilieren deterministisch fest, dass der Wert in keinem der durchsuchten Felder steht, ist das ein Fehler des Kompilers: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' ist nicht in der Struktur '<Strukturname>' enthalten.` (`<Strukturname>` ist der Name der Strukturvariable). Ergibt es sich erst zur Laufzeit, ist es ein Laufzeitfehler (REQ-SEM-06): `[LAUFZEITFEHLER]: Der Wert '<Wert>' ist nicht in der Struktur enthalten.`
    * Das Herausnehmen (`nimmt aus … heraus`) gilt nur für Listen, da Strukturen eine feste Größe haben.
  * Die Zuweisung eines Einzelwerts an eine Strukturvariable ist ein Fehler, bei jeder Zuweisungsform, auch bei `<Variable> heißt "…"` und `… hat sie in … umbenannt`: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Einzelwert kann nicht für Struktur '<Struktur>' verwendet werden; Felder werden erwartet.` Einzelwerte werden nur einzelnen Feldern zugewiesen.
  * `… hat sie in … umbenannt` ist bei Variablen, die keine Struktur sind, gleichbedeutend mit `heißt` (REQ-SYN-01).
  * Bei der Übergabe wird eine tiefe Kopie erstellt.
  * Verschachtelte Strukturen sind in Version 1 nicht vorgesehen.
* REQ-SYN-12 (Arrays):
  * `<X> * <Y> Feldern` bedeutet X Zeilen mit je Y Feldern (Beispiel 29: `5 * 9` $\rightarrow$ `[5][9]`). Zeilen und Felder werden ab 1 gezählt: `Im <m.> Feld in der <n.> Zeile` adressiert `[n-1][m-1]`. Indizes können als Ordinalzahl (`im ersten Feld`) oder als Zahl (`das Feld 1 von der Zeile 1`) angegeben werden (EBNF `field_ref`). `<N> Feldern` ohne `*` legt ein eindimensionales Array mit N Feldern an.
  * Eindimensionale Arrays werden mit denselben Phrasen ohne die Zeilenangabe gelesen, geschrieben und ausgegeben; `<m.> Feld` adressiert `[m-1]`: `Im ersten Feld vom Regal wird 2 hineingeschrieben.`, `Das Feld 3 vom Regal ist 5.`, `Das dritte Feld vom Regal ist Anna.`, `Anna ist der Wert, der im ersten Feld vom Regal steht.`, `Das Regal gibt das erste Feld aus.`, `Das Regal gibt das Feld 1 aus.` Die Formen mit Zeilenangabe gelten nur für zweidimensionale Arrays.
  * Der Name des Arrays ist bei jedem Zugriff Pflicht (`… vom Spielbrett …`; statt `vom` darf in allen Phrasen für Arrays gleichbedeutend `von dem` oder `von der` stehen: `Das erste Feld von der Tafel ist 5.`, `Im ersten Feld von dem Regal wird 2 hineingeschrieben.`, EBNF `array_of`), auch beim Lesen in eine Variable und beim Schreiben aus einer Variable.
  * Elementtyp: `Buchstaben` $\rightarrow$ `str` (Beispiel 28), `Zahlen` $\rightarrow$ `double` (Beispiel 29), `Ganzzahlen` $\rightarrow$ `int`, `Zeichenketten`/`Text` $\rightarrow$ `str` (Beispiel 40). Fehlt der Zusatz `, wo … hineingeschrieben werden können`, ermittelt der Parser den Elementtyp aus der ersten Zuweisung an das Array. Da das einfache `ist` eine Zahl zuweist (REQ-SYN-01), wird ein Array ohne Elementangabe auch durch `Das erste Feld von der ersten Zeile vom Spielbrett ist "Text".` ein Zahl-Array (`int`, da ein Text zugewiesen wird, REQ-SYN-01); der Text wird mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt. Ein Zahl-String legt den Elementtyp wie seine Zahl fest (`… ist "1,25".` $\rightarrow$ `double`, `… ist "22".` $\rightarrow$ `int`; REQ-SYN-01). In ein Array aus `Zahlen` dürfen Ganzzahlen und Gleitkommazahlen geschrieben werden; eine Ganzzahl wird nach REQ-SYN-02 ohne Warnung in einen `double` umgewandelt. In einem Array aus `Ganzzahlen` wird eine Gleitkommazahl nach REQ-SYN-02 zur geraden Zahl gerundet, mit Warnung.
  * Initialwerte: `""` (leerer String, REQ-SYN-01) bei Strings und Buchstaben, `0` bei Int, `0,0` bei Double.
  * Ausgabe eines Feldes, gleichbedeutende Formen: `Das Spielbrett gibt das erste Feld in der ersten Zeile aus.`, `Das Spielbrett gibt das Feld 1 von der ersten Zeile aus.`, `Das Spielbrett gibt das Feld 1 von der Zeile 1 aus.`
  * Lesen in eine Variable: `Anna ist der Wert, der im ersten Feld in der ersten Zeile vom Spielbrett steht.` (Typ einer neuen Variable: Typ des gelesenen Werts, REQ-SYN-01) Schreiben aus einer Variable: `Das erste Feld von der ersten Zeile vom Spielbrett ist Anna.`
  * Bei eindimensionalen Arrays ist zum Lesen auch `Anna ist der Wert, der an der Position 1 des Arrays Regal steht.` zulässig (EBNF `value_read`), gleichbedeutend mit `Anna ist der Wert, der im ersten Feld vom Regal steht.` Bei zweidimensionalen Arrays lautet diese Form `Anna ist der Wert, der an der Position 1 in der Zeile 2 des Arrays Spielbrett steht.`, gleichbedeutend mit `Anna ist der Wert, der im ersten Feld in der zweiten Zeile vom Spielbrett steht.` Die Form mit `des Arrays` gilt auch beim Zuweisen (EBNF `array_write`): `Die Position 2 des Arrays Regal ist 5.` ist gleichbedeutend mit `Das zweite Feld vom Regal ist 5.`, bei zweidimensionalen Arrays `Die Position 1 in der Zeile 2 des Arrays Spielbrett ist 5.` gleichbedeutend mit `Das erste Feld in der zweiten Zeile vom Spielbrett ist 5.`; der Wert wird bei Bedarf in den Elementtyp des Arrays umgewandelt (REQ-SYN-02). In allen Formen, die mit `ist` an ein Feld zuweisen (`Das … Feld … vom … ist …`, `Die Position … des Arrays … ist …`), darf statt `ist` jedes Zuweisungsverb mit seinen Synonymen stehen (`Synonyme.md`, Abschnitt 1: „Zuweisung einer Zahl“, „Zuweisung eines Texts“, „Zuweisung (Typ aus dem Wert)“, „Neuzuweisung“; EBNF `element_value`): `Die Position 2 des Arrays Regal hat den Wert 5.`, `Das erste Feld vom Regal heißt "Anna".`, `Die Position 2 des Arrays Regal wird nun der Wert 5 übergeben.` Für den Wert gelten die Regeln des Verbs wie bei einer Variable (REQ-SYN-01); danach wird er bei Bedarf in den Elementtyp des Arrays umgewandelt.
  * Wert suchen und lesen: `Anna liest aus dem Regal die Zahl 55.` (bei einem weiblichen Arraynamen `Anna liest aus der Tafel die Zahl 55.`; EBNF `list_operation`) liest wie bei Listen (REQ-SYN-13) das erste Vorkommen dieses Werts; `Anna` erhält den Wert, das Array bleibt unverändert. Bei zweidimensionalen Arrays wird Zeile für Zeile gesucht. Die Synonyme (`Synonyme.md`, Abschnitt 5) und die Wertnomen (`Synonyme.md`, Abschnitt 8) gelten wie bei Listen; passt das Wertnomen nicht zum Elementtyp des Arrays, wird wie bei Listen mit Umwandlung verglichen (REQ-SYN-13): Bei `die Zahl 55` und einem Array aus Texten wird `55` für den Vergleich in den Text `"55"` umgewandelt, `Anna` erhält den ursprünglichen Wert des Felds, und die Warnung erscheint einmal je Anweisung; ihr Text, der Vergleich Zeichen für Zeichen und die Gegenrichtung (`den Namen "Anna"` bei einem Array aus Zahlen) richten sich nach REQ-SYN-13. Bei den Synonymen mit `in` steht vor dem Arraynamen `in dem` oder die Kurzform `im` (`Anna findet im Regal die Zahl 55.` ist gleichbedeutend mit `Anna findet in dem Regal die Zahl 55.`), bei einem weiblichen Arraynamen `in der` (`Anna findet in der Tafel die Zahl 55.`). Für das Subjekt gilt dasselbe wie beim Lesen aus einer Liste (REQ-SYN-13).
    * Steht beim Kompilieren deterministisch fest, dass der Wert nicht im Array ist, ist das ein Fehler des Kompilers: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' ist nicht im Array '<Arrayname>' enthalten.` Ergibt es sich erst zur Laufzeit, ist es ein Laufzeitfehler (REQ-SEM-06): `[LAUFZEITFEHLER]: Der Wert '<Wert>' ist nicht im Array enthalten.`
    * Das Herausnehmen (`nimmt aus … heraus`) gilt nur für Listen, da Arrays eine feste Größe haben.
  * Bereichsprüfung: Ein Zugriff außerhalb der Grenzen mit im Quelltext festen Indizes ist ein Fehler des Kompilers: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Listenindex/Arrayindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge der Liste/des Arrays>.` Ergibt er sich erst zur Laufzeit (z. B. aus einer Eingabe), ist er ein Laufzeitfehler (REQ-SEM-06): `[LAUFZEITFEHLER]: Listenindex/Arrayindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge der Liste/des Arrays>.` Bei einem Array steht `Arrayindex` und die Länge des Arrays, bei einer Liste `Listenindex` und die Länge der Liste (REQ-SYN-13).
* REQ-SYN-13 (Listen):
  * Bei `Lisa übergibt Flurina eine Liste …` werden beide Variablen erzeugt; `Flurina` erhält eine tiefe Kopie.
  * Bestehende Liste weitergeben: `Emma schenkt Flurina ihre Liste.` (bzw. `seine Liste`; EBNF `list_operation`). Die Form gilt für `übergibt`, `kopiert`, `schenkt` und alle Synonyme der Zeile „Tiefe Kopie“ (`Synonyme.md`, Abschnitt 5). `Flurina` erhält eine tiefe Kopie der Liste von `Emma`; gibt es `Flurina` noch nicht, wird sie als Liste angelegt. Bei `schenkt`, `vermacht` und `vererbt` wird `Emma` danach geleert und bleibt als leere Liste bestehen (REQ-SYN-03). Ist `Emma` keine Liste, gibt es die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Eine Variable, die keine Liste ist, sollte einer anderen Variable als Liste übergeben werden.`, und der Wert von `Emma` wird an die Liste `Flurina` angehängt, sofern `Flurina` eine Liste ist; passt der Wert nicht zum Elementtyp der Liste, wird er mit Warnung nach REQ-SYN-02 umgewandelt. Gibt es `Flurina` noch nicht, wird sie als Liste mit dem Wert von `Emma` angelegt. Bei `schenkt`, `vermacht` und `vererbt` erhält `Emma` danach den Standardwert ihres Typs (REQ-SYN-03). Ist `Flurina` eine Variable, die keine Liste ist, ist das ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Eine Variable, die keine Liste ist, sollte eine Liste übergeben werden.`
  * Eine leere Liste ist erlaubt (wie in Python) und wird mit `Lisa ist eine Liste.` angelegt. Ihr Typ ergibt sich per Backtracking aus dem ersten zugeordneten Wert. Nur wenn sich der Typ nicht deterministisch ermitteln lässt, ist er `list<str>`.
  * Ausgabe: Die Elemente werden durch `, ` getrennt, die letzten beiden durch ` und ` (Liste mit 1, 2 und 3 $\rightarrow$ `1, 2 und 3`). Bei einer leeren Liste wird nur der Zeilenumbruch ausgegeben (eine leere Zeile, REQ-SYN-18).
  * Zugriff auf einzelne Elemente (Phrasen und Synonyme: `Synonyme.md`, Abschnitt 5; EBNF `list_operation`):
    * Element herausnehmen: `Flurina nimmt aus sich die Zahl 55 heraus.` entfernt das erste Vorkommen dieses Werts.
    * Element an einer Position herausnehmen: `Flurina nimmt aus sich an Position 2 heraus.` entfernt das Element an der angegebenen Position.
    * Element lesen: `Anna liest aus Flurina die Zahl 55.` liest das erste Vorkommen dieses Werts; `Anna` erhält den Wert, die Liste bleibt unverändert.
    * Element an einer Stelle lesen: `Anna liest aus Flurina die Stelle 2.` liest das Element an der angegebenen Stelle; `Anna` erhält den Wert, die Liste bleibt unverändert.
    * Element an einer Position mit `der Wert` lesen: `Anna ist der Wert, der an der Position 2 von der Liste Flurina steht.` (EBNF `value_read`) liest wie `Anna liest aus Flurina die Stelle 2.` das Element an der angegebenen Position; `Anna` erhält den Wert, die Liste bleibt unverändert.
    * Element an einer Position zuweisen: `Die Position 2 von der Liste Flurina ist 5.` (EBNF `list_write`) ersetzt das Element an der angegebenen Position; die übrigen Elemente und die Länge der Liste bleiben unverändert. Gleichbedeutend ist `Die Stelle 2 von der Liste Flurina ist 5.` Der Wert wird bei Bedarf nach REQ-SYN-02 in den Elementtyp der Liste umgewandelt. Statt `ist` darf jedes Zuweisungsverb mit seinen Synonymen stehen (`Synonyme.md`, Abschnitt 1: „Zuweisung einer Zahl“, „Zuweisung eines Texts“, „Zuweisung (Typ aus dem Wert)“, „Neuzuweisung“; EBNF `element_value`): `Die Position 2 von der Liste Flurina hat den Wert 5.`, `Die Position 2 von der Liste Flurina heißt "Anna".`, `Die Position 2 von der Liste Flurina wird nun der Wert 5 übergeben.` Für den Wert gelten die Regeln des Verbs wie bei einer Variable (REQ-SYN-01); danach wird er bei Bedarf in den Elementtyp der Liste umgewandelt.
    * Positionen und Stellen werden wie bei Arrays ab 1 gezählt (REQ-SYN-12) und als Zahl oder Bezeichner angegeben.
    * Beim Lesen wird das Subjekt bei der ersten Verwendung deklariert (REQ-SYN-09) und erhält den Elementtyp der Liste. Hat es bereits einen anderen Typ, behält es ihn, und der Wert wird mit Warnung nach REQ-SYN-02 umgewandelt (wie beim Lesen aus einem Array, REQ-SYN-01).
    * Wertnomen: Statt `die Zahl` darf bei `nimmt … heraus` und `liest aus …` jedes Wertnomen aus `Synonyme.md`, Abschnitt 8 mit Artikel stehen, also auch die Wertnomen für Texte und für jeden Typ (`Flurina nimmt aus sich den Namen "Anna" heraus.`, `Anna liest aus Flurina den Wert 55.`). Das gilt auch für die Synonyme dieser Phrasen. Passt das Wertnomen nicht zum Elementtyp der Liste, wird mit Umwandlung und Warnung verglichen (REQ-SYN-10):
      * Steht ein Wertnomen für Zahlen und sind die Elemente Texte (`Anna liest aus Flurina die Zahl 22.` bei einer Liste aus Texten), wird der gesuchte Wert für den Vergleich nach REQ-SYN-02 in einen Text umgewandelt (`22` $\rightarrow$ `"22"`) und mit den Elementen verglichen; die Elemente werden nicht umgewandelt. Gefunden wird nur ein Element, das Zeichen für Zeichen diesem Text gleicht: `die Zahl 22` trifft `"22"`, aber nicht `" 22 "`, `"+22"` oder `"22,0"`. Dabei erscheint die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei der Suche in einen Text umgewandelt.`
      * Steht ein Wertnomen für Texte und sind die Elemente Zahlen (`Anna liest aus Flurina den Namen "Anna".` bei einer Liste aus Zahlen), wird der gesuchte Text für den Vergleich nach REQ-SYN-02 in eine Zahl umgewandelt (`"Anna"` $\rightarrow$ `382`) und mit den Elementen verglichen; die Elemente werden nicht umgewandelt. Dabei erscheint die Warnung für die Umwandlung eines Strings in eine Zahl aus REQ-SYN-02: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe).` bzw. bei einem Zahl-String `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: String wird implizit in eine Zahl konvertiert.`, einmal je Anweisung. Steht der gesuchte Text beim Kompilieren nicht fest, erscheint stattdessen ihr Gegenstück zur Laufzeit (REQ-SYN-02).
      * Bei einem Treffer erhält das Subjekt den ursprünglichen Wert des Elements (den Text `"22"` bzw. die Zahl `382`), nicht den umgewandelten gesuchten Wert.
      * Die Warnung der Umwandlung erscheint einmal je Anweisung, nicht je verglichenem Element.
    * Bereichsprüfung (wie bei Arrays in REQ-SYN-12): Steht beim Kompilieren deterministisch fest, dass ein Zugriff nicht möglich ist – die Position bzw. Stelle liegt außerhalb der Liste oder der Wert ist nicht in der Liste –, ist das ein Fehler des Kompilers. Liegt die Position bzw. Stelle außerhalb der Liste, lautet er `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Listenindex/Arrayindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge der Liste/des Arrays>.` (bei einer Liste mit `Listenindex` und der Länge der Liste). Wird ein Wert gelesen, der nicht in der Liste ist, lautet er `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Der Wert '<Wert>' ist nicht in der Liste '<Listenname>'/im Array '<Arrayname>'/in der Struktur '<Strukturname>' enthalten.` (bei einer Liste mit `in der Liste '<Listenname>'`, bei einem Array mit `im Array '<Arrayname>'`, REQ-SYN-12, bei einer Struktur mit `in der Struktur '<Strukturname>'`, REQ-SYN-11). Wird ein Wert herausgenommen, der nicht in der Liste ist, lautet er `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der Liste '<Listenname>' den in der Liste nicht existenten Wert '<Wert>' herauszunehmen.`; ist die Liste leer, lautet er `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der leeren Liste '<Listenname>' den Wert '<Wert>' herauszunehmen.` Ergibt es sich erst zur Laufzeit (z. B. aus einer Eingabe), gilt:
      * Position bzw. Stelle außerhalb der Liste (auch bei einer leeren Liste): Laufzeitfehler (REQ-SEM-06): `[LAUFZEITFEHLER]: Listenindex/Arrayindex '<Index>' liegt außerhalb des gültigen Bereichs. Der Bereich geht von 1 bis <Länge der Liste/des Arrays>.` (bei einer Liste mit `Listenindex` und der Länge der Liste).
      * Lesen eines Werts, der nicht in der Liste ist: Laufzeitfehler (REQ-SEM-06): `[LAUFZEITFEHLER]: Der Wert '<Wert>' ist nicht in der Liste/im Array/in der Struktur enthalten.` (bei einer Liste mit `in der Liste`, bei einem Array mit `im Array`, bei einer Struktur mit `in der Struktur`).
      * Herausnehmen eines Werts, der nicht in der Liste ist: Laufzeitfehler (REQ-SEM-06). Ist die Liste nicht leer, lautet die Meldung `[LAUFZEITFEHLER]: Es wird versucht, aus einer Liste den in der Liste nicht existenten Wert '<Wert>' herauszunehmen.`; ist die Liste leer, lautet sie `[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste den Wert '<Wert>' herauszunehmen.`
  * Letztes Element löschen: `Emma löscht den letzten Wert der Liste.` entfernt das letzte Element. Statt `Wert` darf jedes Wertnomen aus `Synonyme.md`, Abschnitt 8 stehen: `die letzte Zahl` meint eine Liste aus Zahlen, `den letzten Text` eine Liste aus Texten, `den letzten Wert` passt bei jedem Typ. Passt das Wertnomen nicht zum Elementtyp der Liste, gilt REQ-SYN-10. Steht beim Kompilieren deterministisch fest, dass die Liste beim Löschen leer ist, ist das ein Fehler des Kompilers: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der leeren Liste '<Listenname>' einen Wert herauszunehmen.` Ergibt es sich erst zur Laufzeit, führt das Löschen auf einer leeren Liste zu einem Laufzeitfehler (REQ-SEM-06): `[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste einen Wert herauszunehmen.`
* REQ-SYN-14 (Rechnungen):
  * Operanden sind Zahlen oder Bezeichner (`argument`). Die Reihenfolge ist wie geschrieben: `X subtrahiert A und B` $\rightarrow$ `A - B`, Quotient analog `A / B`.
  * Kommen in einer Rechnung mehrere Operationen vor, haben Multiplikation und Division Vorrang vor Addition und Subtraktion (Punkt vor Strich); gleichrangige Operationen werden in der geschriebenen Reihenfolge ausgeführt.
  * `zusammen` ist bei `addiert`, `subtrahiert`, `multipliziert` und `dividiert` verboten. `X rechnet A und B zusammen` (wie `X zählt A und B zusammen`) addiert A und B. `berechnet <Nomen>` verlangt `von` (`X berechnet das Produkt von A und B`); `X berechnet das Produkt A und B` ist ungültig. `X berechnet den Quotienten von A und B aus` ist gültig (Beispiel 41); `X berechnet den Quotienten zwischen A und B aus` ist ungültig.
  * Das Subjekt erhält das Ergebnis. `, und sagt das Ergebnis` gibt anschließend den Wert des Subjekts aus. `… aus und merkt sich das Ergebnis` (Beispiel 41) speichert das Ergebnis ebenfalls im Subjekt.
  * `X zählt A dazu` erhöht den eigenen Wert von X um A; `X zieht A ab` vermindert ihn um A (`Synonyme.md`, Abschnitt 3). Statt X darf ein einzelnes Element einer Liste, eines Arrays oder einer Struktur stehen (EBNF `element_ref`); für Listen, Arrays und Strukturen gelten die Regeln und Fehler aus REQ-SYN-16.
  * Negation: `X ist das Negative von Y` weist X den negierten Wert von Y zu.
  * `X ist minus 3.` weist X die Zahl `-3` zu. `X ist minus -3.` ist gültig und weist X die Zahl `3` zu (wie `X ist 3.`).
  * `, und dividiert <A> durch diese Summe` (Beispiel 42) dividiert A durch das Ergebnis der vorangehenden Rechnung; das Subjekt erhält das Ergebnis.
  * Rechnen mit Texten: Das Ergebnis einer Rechnung ist eine Zahl. Nur bei der Addition von lauter Texten (Ausnahme: Zahl-Strings mit Leerraum, siehe unten) und bei der Multiplikation mit mindestens einem Text, der kein Zahl-String ist (REQ-SYN-02), ist es ein Text. Erhält das Subjekt dabei seinen Typ, ist es der Typ des Ergebnisses: Nach `X addiert "Anna" und 3.` ist `X` eine Zahl, nach `Y addiert "Anna" und "3".` ist `Y` ein Text. Hat das Subjekt schon einen Typ, behält es ihn (REQ-SYN-01).
    * Addition: Sind alle Operanden Texte, werden sie ohne Leerzeichen aneinandergehängt; das Ergebnis ist ein Text (`X addiert "Anna" und "Paul".` $\rightarrow$ `"AnnaPaul"`); das gilt auch für Zahl-Strings, da zwei Texte addiert werden (`X addiert "22" und "3".` $\rightarrow$ `"223"`). Ausnahme: Sind alle Operanden Zahl-Strings und hat mindestens einer führenden oder nachstehenden Leerraum, wird gerechnet und nicht angehängt; das Ergebnis ist eine Zahl (`" 5 " plus " 3 "` $\rightarrow$ `8`; `" 5 " plus "3"` $\rightarrow$ `8`; siehe „Leerraum von Zahl-Strings“). Ist ein Operand eine Zahl, wird jeder Text mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt, und das Ergebnis ist eine Zahl (`X addiert "Anna" und 2.` $\rightarrow$ `382 + 2` $\rightarrow$ `384`; `X addiert 3 und "3".` $\rightarrow$ `3 + 3` $\rightarrow$ `6`).
    * Subtraktion und Division mit mindestens einem Text: Jeder Text wird mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt (ein Zahl-Literal in diese Zahl, jeder andere Text in seine UTF-8-Byte-Summe), die Zahlen werden in der geschriebenen Reihenfolge verrechnet, und das Ergebnis ist eine Zahl (`"Paul"` − `"Anna"` $\rightarrow$ `402 − 382` $\rightarrow$ `20`; `X subtrahiert "Anna" und 3.` $\rightarrow$ `379`; `X subtrahiert "22" und 2.` $\rightarrow$ `22 − 2` $\rightarrow$ `20`).
    * Multiplikation: Ein Zahl-String (REQ-SYN-02) zählt als Zahl und wird mit Warnung nach REQ-SYN-02 umgewandelt (`X multipliziert "22" und 3.` $\rightarrow$ `66`). Jeder andere Text, auch ein String mit gemischtem Inhalt, wird so oft hintereinander geschrieben, wie der andere Operand angibt, auch wenn die Zahl zuerst steht (`X multipliziert "Anna" und 3.` und `X multipliziert 3 und "Anna".` $\rightarrow$ `"AnnaAnnaAnna"`; `X multipliziert "22b" und 3.` $\rightarrow$ `"22b22b22b"`). Sind beide Operanden Texte, die keine Zahl-Strings sind, wird der erste nach REQ-SYN-02 in eine Zahl umgewandelt und der zweite so oft hintereinander geschrieben (`"Anna"` mal `"Paul"` $\rightarrow$ `"Paul"` 382-mal).
      * Mit `0` oder `""` (Byte-Summe `0`) entsteht `""`; eine Gleitkommazahl wird nach REQ-SYN-02 zur geraden Zahl gerundet (`2,5` $\rightarrow$ `2`). Dabei erscheint anstelle der Warnung für Ganzzahlvariablen (REQ-SYN-02) eine eigene Warnung. Steht die Rundung beim Kompilieren fest: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den Text '<Text>' in der Variable '<Variablenname>' '<Gleitkommazahl>' mal zu wiederholen. Der Text wird '<Wert nach der Rundung>' mal wiederholt.` `<Variablenname>` ist die Variable, in der der Text steht. Steht der Text als Literal in der Anweisung (`X multipliziert "Anna" und 2,5.`), gibt es keine solche Variable, und der Teil „in der Variable '<Variablenname>'“ entfällt: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, den Text '<Text>' '<Gleitkommazahl>' mal zu wiederholen. Der Text wird '<Wert nach der Rundung>' mal wiederholt.` Ergibt sich die Rundung erst zur Laufzeit, gibt das Programm sofort die Warnung `[WARNUNG]: Es wird versucht, den Text '<Text>' '<Gleitkommazahl>' mal zu wiederholen. Der Text wird '<Wert nach der Rundung>' mal wiederholt.` aus und läuft weiter; sie erscheint auf stderr, enthält weder Datei noch Zeile und Spalte und nennt keinen Variablennamen (REQ-SEM-06, NFR-03).
      * Mit einer negativen Zahl ist das ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, einen Text weniger als null mal auszugeben.`. Steht die Zahl erst zur Laufzeit fest (z. B. nach einer Eingabe) und ist sie bei der Multiplikation negativ, endet das Programm mit einem Laufzeitfehler (Exit-Code `8`, REQ-SEM-06): `[LAUFZEITFEHLER]: Es wird versucht, einen Text weniger als null mal auszugeben.`. Maßgeblich ist der Wert der Zahl zum Zeitpunkt der Multiplikation; was danach mit der Variable geschieht, spielt keine Rolle. Beispiele:
        * `Anna ist -5. Max rechnet Anna mal "Ich" und merkt sich das Ergebnis. Anna ist 6.` $\rightarrow$ Fehler (der Wert steht beim Kompilieren fest).
        * `Anna ist 5. Max rechnet Anna mal "Ich" und merkt sich das Ergebnis. Anna ist -6.` $\rightarrow$ `Max` ist `"IchIchIchIchIch"`.
    * Leerraum von Zahl-Strings: Hat ein Zahl-String führenden oder nachstehenden Leerraum (REQ-SYN-02) und wird das Ergebnis der Rechnung in einem Text gespeichert, wird der Leerraum mitverrechnet, der führende und der nachstehende je für sich. Dabei zählt nur die Anzahl der Zeichen, nicht ob es Leerzeichen oder Tabulatoren sind. Wird das Ergebnis in einer Zahl gespeichert, zählt der Leerraum nicht (`" 5 " minus " 3"` $\rightarrow$ `2`; `" 5 " plus " 3 "` $\rightarrow$ `8`). In den folgenden Beispielen steht `<Tabulator>` für einen echten Tabulator.
      * Addition und Subtraktion mit einer Zahl: Der Leerraum des Zahl-Strings bleibt auf der Seite, auf der er stand, auch wenn die Zahl zuerst steht (`" 5 " plus 1` $\rightarrow$ `" 6 "`; `" 5" plus 1` $\rightarrow$ `" 6"`; `"5 " plus 1` $\rightarrow$ `"6 "`; `1 plus " 5 "` $\rightarrow$ `" 6 "`; `" 5 " minus 3` $\rightarrow$ `" 2 "`; `3 minus " 5 "` $\rightarrow$ `" -2 "`).
      * Addition zweier Zahl-Strings: Hat mindestens einer der beiden Leerraum, wird gerechnet (siehe „Addition“ oben), und der Leerraum beider Operanden wird auf jeder Seite zusammengezählt (`" 5 " plus " 3 "` $\rightarrow$ `"  8  "`; `" 5 " plus "3"` $\rightarrow$ `" 8 "`).
      * Subtraktion zweier Zahl-Strings: Vom Leerraum des ersten Operanden werden auf jeder Seite so viele Zeichen abgezogen, wie der zweite Operand auf dieser Seite Leerraum hat; hat der zweite Operand dort mehr Leerraum als der erste, bleibt auf dieser Seite keiner. Abgezogen wird auf beiden Seiten direkt an der Zahl: Es entfallen die Zeichen, die der Zahl am nächsten stehen, die äußeren bleiben (`"<Tabulator> 5" minus " 3"` $\rightarrow$ `"<Tabulator>2"`; `"5 <Tabulator>" minus "3 "` $\rightarrow$ `"2<Tabulator>"`; `"<Tabulator> 5" minus "<Tabulator>3"` $\rightarrow$ `"<Tabulator>2"`; in einer Zahl gespeichert jeweils `2`). Weitere Beispiele: `" 5 " minus " 3"` $\rightarrow$ `"2 "`; `" 5 " minus "3 "` $\rightarrow$ `" 2"`; `" 5  " minus "3 "` $\rightarrow$ `" 2 "`; `" 5 " minus "3  "` $\rightarrow$ `" 2"`; `" 5 " minus "  3"` $\rightarrow$ `"2 "`.
      * Multiplikation mit einer Zahl: Der Leerraum wird als Text verarbeitet und auf jeder Seite so oft wiederholt, wie die Zahl angibt, auch wenn die Zahl zuerst steht (`" 5 " mal 3` und `3 mal " 5 "` $\rightarrow$ `"   15   "`).
      * Multiplikation zweier Zahl-Strings: Hat der zweite Operand Leerraum, wird die Summe der UTF-8-Bytes dieses Leerraums (führender und nachstehender zusammen; ein Leerzeichen zählt `32`, ein Tabulator `9`) zu seiner Zahl gezählt: `" 3 "` zählt als `3 + 64` $\rightarrow$ `67`, `"<Tabulator>3"` als `3 + 9` $\rightarrow$ `12`. Mit diesem Wert wird gerechnet, und der Leerraum des ersten Operanden wird auf jeder Seite so oft wiederholt, wie dieser Wert angibt (`"5" mal " 3 "` $\rightarrow$ `"335"`; `" 5 " mal " 3 "` $\rightarrow$ `335` mit 67 Leerzeichen auf jeder Seite; `" 5 " mal "3"` $\rightarrow$ `"   15   "`). Das gilt nur bei zwei Zahl-Strings und nur, wenn das Ergebnis in einem Text gespeichert wird; in einer Zahl gespeichert zählt der Leerraum nicht (`" 5 " mal " 3 "` $\rightarrow$ `15`).
      * Division mit einer Zahl: Der Leerraum des Zahl-Strings bleibt wie bei Addition und Subtraktion auf der Seite, auf der er stand, auch wenn die Zahl zuerst steht (`6 durch " 2 "` $\rightarrow$ `" 3,0 "`; `" 6 " durch 2` $\rightarrow$ `" 3,0 "`).
      * Division zweier Zahl-Strings: Der Leerraum des ersten Operanden bleibt unverändert (`" 6  " durch " 2 "` $\rightarrow$ `" 3,0  "`).
    * Wird bei der Multiplikation ein Text wiederholt (`"22b"` mal 3), wird eine Warnung ausgegeben: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird mit Texten multipliziert.` Wird ein Zahl-String als Zahl multipliziert (`"22"` mal 3), erscheint nur die Warnung der Umwandlung nach REQ-SYN-02. Bei Text mal Text (`"Anna"` mal `"Paul"`) erscheinen beide Warnungen: die Warnung der Umwandlung des ersten Texts nach REQ-SYN-02 und `Es wird mit Texten multipliziert.` für den wiederholten zweiten Text. Bei Subtraktion und Division mit Texten erscheint nur die Warnung der Umwandlung nach REQ-SYN-02.
    * Bei `diese … Zahlen` und `diese … Texte` gelten diese Regeln nicht: Bei `diese … Zahlen` wird jeder Text in eine Zahl umgewandelt, bei `addiert diese … Texte` und `zählt diese … Texte zusammen` jede Zahl in einen Text (siehe unten). Bei `multipliziert diese … Texte` gelten die Regeln der Multiplikation; eine Zahl unter den Werten ist dort ein Fehler (siehe unten).
  * Ganzzahl / Ganzzahl ergibt einen `double`, auch wenn die Division aufgeht (`4 / 2` $\rightarrow$ `2,0`). Wird das Ergebnis direkt ausgegeben, wird die Gleitkommazahl ausgegeben. Erhält eine Variable mit dem Ergebnis ihre erste Zuweisung, ist sie ein `double` (Rechnung ohne Klammern in einer Zuweisung: REQ-SYN-01). Gerundet wird nur, wenn das Ergebnis in einem `int` gespeichert wird, nach REQ-SYN-02 mit Warnung (Beispiel 41: `1,25` $\rightarrow$ `1`).
  * Division durch 0: Steht zur Compile-Zeit deterministisch fest, dass durch 0 dividiert wird, ist das ein Compile-Fehler (`[FEHLER]`). Sonst – z. B. wenn der Divisor aus einer Eingabe stammt – wird vor jeder Division geprüft, ob der Divisor 0 ist; in diesem Fall endet das Programm mit einem Laufzeitfehler. Meldung zur Laufzeit: `[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen.` (REQ-SEM-06; Beispiele 14, 41, 42). Meldung des Compile-Fehlers: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Du hast versucht, durch 0 zu teilen.`
  * In Funktionen: `zählt … zusammen` summiert alle Werte zwischen `zählt` und `zusammen`. Das Verbot von `zusammen` bei `addiert`, `subtrahiert` und `multipliziert` gilt auch in Funktionskörpern; dort gelten für diese Verben dieselben Formen wie außerhalb (EBNF `calculation_stmt`).
  * `dividiert A und B` ist ungültig; gültig ist `dividiert A durch B`.
  * `das Ergebnis` ist der zuletzt berechnete Wert der Funktion. `das Produkt`, `die Summe`, `die Differenz`, `den Quotienten` sind der zuletzt berechnete Wert dieser Operation (Beispiele 23, 24). Wurde davor nichts bzw. keine Rechnung dieser Art ausgeführt, bricht der Kompiler mit einem Fehler ab. Bei der Rückgabe (`gibt … zurück`, EBNF `return_stmt`) lautet er `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, ein Ergebnis zurückzugeben, obwohl in der Funktion kein Ergebnis berechnet wurde.`, bei jedem anderen Zugriff `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, auf das Ergebnis einer Rechnung zuzugreifen, wo noch keine Rechnung ausgeführt wurde.`
    * Steht die Rechnung nur in einem Zweig einer Verzweigung oder in einer Schleife, gilt: Steht beim Kompilieren deterministisch fest, dass sie vor der Rückgabe nie ausgeführt wird, ist das der Fehler des Kompilers für die Rückgabe. Steht es nicht deterministisch fest (z. B. weil die Bedingung von einer Eingabe abhängt), wird zur Laufzeit geprüft: Wurde tatsächlich nichts gerechnet, endet das Programm mit einem Laufzeitfehler (REQ-SEM-06): `[LAUFZEITFEHLER]: Es wird versucht, ein Ergebnis zurückzugeben, obwohl in der Funktion kein Ergebnis berechnet wurde.`
  * In Funktionskörpern darf bei `addiert` und `multipliziert` `diese zwei Zahlen` (EBNF `parameter_ref`) für die Parameter und Variablen der Funktion und die dort sichtbaren Top-Level-Variablen stehen (`Flurina addiert diese zwei Zahlen.`); bei `subtrahiert` und `dividiert` nicht, da dort die Reihenfolge eine Rolle spielt.
    * Statt `zwei` ist jedes Zahlwort bis `zwölf` zulässig (`diese drei Zahlen` …) oder die Anzahl in Ziffern (`diese 2 Zahlen`); über zwölf wird die Anzahl nur in Ziffern geschrieben (`diese 13 Zahlen`, `diese 102 Zahlen`). Die Anzahl muss der Anzahl aller Parameter, aller bis zu dieser Anweisung in der Funktion definierten Variablen und aller in der Funktion sichtbaren Top-Level-Variablen (REQ-SYN-08) entsprechen; sonst ist das ein Fehler (`Flurina addiert diese zwei Zahlen.` bei drei Parametern, bei zwei Parametern und einer Variable oder bei zwei Parametern und einer sichtbaren Top-Level-Variable).
    * `diese Zahlen` ohne Anzahl steht ebenfalls für alle Parameter, alle bis zu dieser Anweisung in der Funktion definierten Variablen und alle in der Funktion sichtbaren Top-Level-Variablen.
    * Texte (Parameter und Variablen) gehören ebenfalls dazu. Da ausdrücklich `Zahlen` dasteht, wird jeder Text mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt, auch wenn alle Werte Texte sind (`addiert diese Zahlen` hängt Texte nicht aneinander). Zum Aneinanderhängen muss `Texte` dastehen.
    * `diese zwei Texte` (EBNF `text_ref`) steht bei `addiert` und bei `zählt … zusammen` für dieselben Parameter und Variablen und hängt ihre Werte aneinander (`Flurina addiert diese zwei Texte.`, `Flurina zählt diese Texte zusammen.`). Zahlen unter den Parametern und Variablen werden nach REQ-SYN-02 in Texte umgewandelt und mit angehängt; das Ergebnis ist ein Text. Für die Anzahl gilt dasselbe wie bei `diese … Zahlen` (Zahlwort oder Ziffern, `diese Texte` ohne Anzahl für alle). Gleichbedeutend sind `summiert diese zwei Texte` und `rechnet diese zwei Texte zusammen` (`Synonyme.md`, Abschnitt 3).
      * Reihenfolge: zuerst die Parameter in der Reihenfolge ihrer Deklaration, dann die Variablen der Funktion in der Reihenfolge ihrer Definition, dann die sichtbaren Top-Level-Variablen in der Reihenfolge ihrer Definition.
      * Wird dabei eine Zahl in einen Text umgewandelt, erscheint die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei „diese … Texte“ in einen Text umgewandelt.`
      * `multipliziert diese zwei Texte` ist ebenfalls zulässig (`Flurina multipliziert diese zwei Texte.`): Die Werte werden in derselben Reihenfolge von links nach rechts multipliziert (zuerst die ersten beiden Werte, dann das Zwischenergebnis mit dem nächsten Wert); dabei gelten die Regeln der Multiplikation mit Texten (siehe oben), Zahl-Strings zählen als Zahl. Beispiel: Bei den Parametern `"ab"` und `"3"` und der Variable `"2"` ist das Ergebnis `"abababababab"` (`"ab"` mal 3 mal 2).
        * Jeder Wert muss ein Text sein. Ist einer der Parameter oder eine der Variablen eine Zahl (`int` oder `double`), ist das ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Bei „multipliziert diese … Texte“ muss jeder Wert ein Text sein. Der Wert '<Wert>' ist jedoch eine Zahl.` Der Fehler wird immer beim Kompilieren gemeldet, da der Typ jedes Werts beim Kompilieren feststeht (REQ-SYN-01); einen Laufzeitfehler dafür gibt es nicht. Die Meldung erscheint für jede Zahl unter den Werten. `<Wert>` ist der Wert der Zahl; steht er beim Kompilieren noch nicht fest, steht dort der Standardwert des Typs (wie bei der Warnung zu „heißt“, REQ-SYN-01). Bei `addiert diese … Texte` und `zählt diese … Texte zusammen` bleiben Zahlen zulässig und werden mit Warnung in Texte umgewandelt (siehe oben).
        * Ist einer von zwei Werten ein Zahl-String und der andere ein Text, der kein Zahl-String ist (`"Anna"` und `"6"`), wird der andere Text so oft hintereinander geschrieben, wie der Zahl-String angibt (`"AnnaAnnaAnnaAnnaAnnaAnna"`).
        * Sind beide Werte Texte, die keine Zahl-Strings sind (`"Anna"` und `"Paul5"`), wird der erste nach REQ-SYN-02 in seine UTF-8-Byte-Summe umgewandelt und der zweite so oft hintereinander geschrieben (`"Paul5"` 382-mal).
        * Sind alle Werte Zahl-Strings (`"3"` und `"2"`), ist das Ergebnis der Text `"6"`, weil `Texte` dasteht. Das gilt auch ohne Ziel mit Typ, etwa bei der Rückgabe: `Flurina multipliziert diese zwei Texte. Flurina gibt das Produkt zurück.` gibt den Text `"6"` zurück (Rückgabetyp: REQ-SYN-07). Nur wenn das Ergebnis in einer Zahlvariable gespeichert wird, ist es die Zahl `6`.
        * Es erscheinen sowohl die Warnungen der Multiplikation (siehe oben) als auch die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl '<Wert>' wird bei „diese … Texte“ in einen Text umgewandelt.` Bei `multipliziert diese … Texte` ist `<Wert>` das Ergebnis der Multiplikation (`6`), nicht ein einzelner Faktor; die Warnung erscheint je Anweisung einmal, wenn das Ergebnis als Zahl berechnet und in einen Text umgewandelt wird (`6` $\rightarrow$ `"6"`). Bei `addiert diese … Texte` und `zählt diese … Texte zusammen` ist `<Wert>` die jeweils umgewandelte Zahl.
  * Bei `… und merkt sich die Zahl …, welches <Funktion> zurückgibt` ist das Subjekt die Zielvariable.
  * `das Ergebnis` ist außerhalb der Funktion nur verwendbar, wenn es zurückgegeben und einer Variable zugewiesen wurde.
* REQ-SYN-15 (Vergleiche):
  * `größer` (>), `kleiner` (<), `größer gleich` (≥), `kleiner gleich` (≤), `gleich` (=), `ungleich` (≠) und ihre Synonyme aus `Synonyme.md`, Abschnitt 6.
  * `größer` und `kleiner` (auch als `größer gleich` und `kleiner gleich`) sind für Zahlen und Strings zulässig. Ein String wird für den Vergleich nach REQ-SYN-02 in eine Zahl umgewandelt: ein Zahl-Literal in diese Zahl (`"22"` $\rightarrow$ `22`, auch mit führendem `+`: `"+5"` $\rightarrow$ `5`), jeder andere String in seine UTF-8-Byte-Summe (Summe der vorzeichenlosen UTF-8-Bytes). Bei jeder solchen Umwandlung wird die Warnung aus REQ-SYN-02 ausgegeben.
  * Für alle übrigen Vergleichswörter für Größer und Kleiner außer `länger` und `kürzer` (z. B. `älter`, `schwerer`, `höher`, `jünger`, `leichter`, `niedriger`) gilt dasselbe: Ein String wird mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt (`"22"` $\rightarrow$ `22`, sonst UTF-8-Byte-Summe) und als Zahl verglichen.
  * `länger` und `kürzer` sind für Zahlen und Strings zulässig; bei Strings wird die Länge der Strings verglichen, nicht ihr Inhalt. Der leere String (`""`) hat dabei die Länge 0 (REQ-LEX-03). Dabei wird nichts umgewandelt; es gibt keine Warnung.
  * Strings können mit `gleich` und `ungleich` verglichen werden sowie mit allen Vergleichswörtern für Größer und Kleiner (als Zahl nach REQ-SYN-02) und mit `länger`/`kürzer` (Länge).
  * Vorrang in Bedingungen: 1. Klammern, 2. `und` vor `oder`, 3. von links nach rechts.
  * Fehlt in einer Bedingung der Vergleichspartner (`falls Anna kleiner ist`, Beispiel 36), gilt der Vergleichspartner der vorhergehenden Bedingung derselben Wenn-Anweisung.
  * `<Operand> <Operand> ist` (z. B. `Wenn Anna 52 ist`, Beispiel 43) prüft auf Gleichheit.
* REQ-SYN-16 (Bewegung):
  * `X befördert Y um N <Einheit>` erhöht den Wert von Y um N. Ist Y ein String, wird er mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt, um N erhöht, und das Ergebnis wird wieder in einen String umgewandelt (`"Anna"` um 2 $\rightarrow$ `382 + 2` $\rightarrow$ `"384"`). Zwischen `int` und `double` wird der Betrag in den Typ von Y umgewandelt (Double$\rightarrow$Int nach REQ-SYN-02).
  * `X verliert N <Einheit> [Wertnomen]` bzw. `X verliert den Wert N` vermindert den Wert von X um N (Beispiele 9, 45).
  * `X wird um N [Einheit] erhöht` erhöht den Wert von X um N (`Synonyme.md`, Abschnitt 3, „Erhöhen“). Ist X ein String, wird er wie bei `befördert` mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt, um N erhöht, und das Ergebnis wird wieder in einen String umgewandelt (`"Anna"` wird um 2 erhöht $\rightarrow$ `"384"`).
  * Ist X ein String, wird er bei `verliert` mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt, um N vermindert, und das Ergebnis wird wieder in einen String umgewandelt (`"Anna"` verliert 2 $\rightarrow$ `382 − 2` $\rightarrow$ `"380"`). Ist X eine Zahl und N ein String, wird N nach REQ-SYN-02 in eine Zahl umgewandelt.
  * Element statt Variable: Wo in diesen Anweisungen der Name der Variable steht, deren Wert erhöht oder vermindert wird, darf auch ein einzelnes Element stehen (EBNF `element_ref`, `modify_target`). Das gilt auch für `zählt … dazu` und `zieht … ab` (REQ-SYN-14). Ein Element darf auch als Subjekt von `befördert` stehen (`Die Position 2 von der Liste Flurina befördert Emma um 2 km und verliert dabei 2 km.`). Für das Element gelten dieselben Regeln wie für eine einzelne Variable (String, `int` oder `double`, bei Bedarf mit Umwandlung nach REQ-SYN-02).
    * Position einer Liste: `Die Position 2 von der Liste Flurina wird um 5 erhöht.`, `Die Position 2 von der Liste Flurina verliert den Wert 2.`, `Emma befördert die Position 2 von der Liste Flurina um 5 km.`
    * Feld eines Arrays: `Das erste Feld vom Regal wird um 5 erhöht.`, `Das Feld 3 vom Regal verliert den Wert 2.`, bei einem zweidimensionalen Array `Das erste Feld von der ersten Zeile vom Spielbrett wird um 5 erhöht.` (EBNF `field_ref`, REQ-SYN-12).
    * Feld einer Struktur: `Pauls Alter wird um 1 erhöht.`, `Das Alter von Max wird um 1 erhöht.`, `Pauls Alter verliert den Wert 1.`, `Emma befördert Pauls Alter um 1 Jahr.` (Feldzugriff nach REQ-SYN-11). Daneben gilt die Form mit Wertnomen (`Paul verliert 2 Jahre Alter.`); das Wertnomen bezeichnet das gleichnamige Feld.
    * Die übrigen Zugriffsformen gelten ebenso: `Die Stelle 2 von der Liste Flurina wird um 5 erhöht.`, `Die Position 2 des Arrays Regal wird um 5 erhöht.`, bei einem zweidimensionalen Array `Die Position 1 in der Zeile 2 des Arrays Spielbrett wird um 5 erhöht.`, `Das Feld Alter der Struktur Paul wird um 1 erhöht.` (REQ-SYN-11, REQ-SYN-12, REQ-SYN-13). Bei Arrays darf statt `vom` auch `von dem` oder `von der` stehen (`Das erste Feld von der Tafel wird um 5 erhöht.`, REQ-SYN-12).
    * Positionen und Felder werden ab 1 gezählt; liegt die Position bzw. das Feld außerhalb der Liste bzw. des Arrays, gilt die Bereichsprüfung aus REQ-SYN-12 und REQ-SYN-13.
  * Listen und Arrays: Erhöht oder vermindert wird nur ein einzelnes Element. Bei einer Liste muss die Position angegeben werden, die erhöht oder vermindert wird, bei einem Array das Feld. Fehlt die Angabe, ist das ein Fehler. In der Meldung steht je nach Anweisung nur `erhöht` (`befördert`, `wird um … erhöht`, `zählt … dazu`) oder nur `vermindert` (`verliert`, `zieht … ab`):
    * bei einer Liste, die erhöht werden sollte: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte eine ganze Liste erhöht werden. Es kann jedoch nicht die ganze Liste erhöht werden. Gib bitte die Position an, die erhöht werden sollte.`
    * bei einer Liste, die vermindert werden sollte: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte eine ganze Liste vermindert werden. Es kann jedoch nicht die ganze Liste vermindert werden. Gib bitte die Position an, die vermindert werden sollte.`
    * bei einem Array, das erhöht werden sollte: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte ein ganzes Array erhöht werden. Es kann jedoch nicht das ganze Array erhöht werden. Gib bitte das Feld an, das erhöht werden sollte.`
    * bei einem Array, das vermindert werden sollte: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es sollte ein ganzes Array vermindert werden. Es kann jedoch nicht das ganze Array vermindert werden. Gib bitte das Feld an, das vermindert werden sollte.`
  * Strukturen: Erhöht oder vermindert wird das angegebene Feld (ein String-Feld wie ein String). Ist kein Feld angegeben, ist das ein Fehler, je nach Anweisung mit `erhöht` oder mit `vermindert`:
    * beim Erhöhen: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Strukturvariable '<Name der Variable, die die Struktur ist>' vertritt die Struktur <Strukturname> und sollte als ganzes erhöht werden, was nicht erlaubt ist, da nicht aufgeschlüsselt werden kann, was von der Struktur erhöht werden sollte.`
    * beim Vermindern: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Strukturvariable '<Name der Variable, die die Struktur ist>' vertritt die Struktur <Strukturname> und sollte als ganzes vermindert werden, was nicht erlaubt ist, da nicht aufgeschlüsselt werden kann, was von der Struktur vermindert werden sollte.`
  * `immer` in `und verliert dabei immer N <Einheit>` bedeutet, dass der Wert in jedem Schleifendurchlauf um N vermindert wird. `immer` außerhalb einer Schleife ist ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Anweisung 'immer' darf nur innerhalb einer Schleife verwendet werden.` Ohne `immer` (`und verliert dabei N <Einheit>`) wird er in einer Schleife nur beim ersten Schleifendurchlauf um N vermindert; wird die Schleife später erneut betreten (z. B. in einer äußeren Schleife), wird beim ersten Durchlauf wieder einmal vermindert.
* REQ-SYN-17 (Einheiten): Einheiten werden geparst und im AST gespeichert, aber nicht geprüft. Ein Wert mit der Einheit `km`, `m`, `g`, `kilo` oder `Kilo` wird wie ein Wert mit Währungsangabe als `double` gespeichert, auch ohne Komma (`5 g` $\rightarrow$ `5,0`; REQ-SYN-02). `Jahr` und `Jahre` haben keinen Einfluss auf Typ oder Ausgabe. Einheiten sind `km`, `m`, `g`, `kilo`, `Kilo`, `Jahr`/`Jahre` und die Währungsangaben (EBNF `unit`). Jede Einheit gilt in der Einzahl und in der Mehrzahl (`1 Jahr`, `2 Jahre`); `km`, `m`, `g`, `kilo` und `Kilo` lauten in beiden gleich (`1 kilo`, `2 kilo`). `Kilo` ist großgeschrieben und deshalb ein Schlüsselnomen (REQ-LEX-01); `km`, `m`, `g` und `kilo` werden nur kleingeschrieben. Eine Einheit steht nach einem Leerzeichen oder direkt an der Zahl (`5 g`, `5g`, `5m`, `5km`, `5Kilo`, `5Jahre`, `5000€`); der Lexer trennt sie von einer direkt vorangehenden Zahl (REQ-LEX-03). Nach einem Zahlwort steht die Einheit getrennt (`zwei km`).
* REQ-SYN-18 (Ein- und Ausgabe):
  * `gibt … aus` und `sagt` sind gleichwertig. `X sagt: "<Text>"` gibt den Text aus. `X sagt.` ohne Wertnomen oder Text ist ungültig. Bei der Ausgabe eines Textes muss vor dem öffnenden Anführungszeichen ein Doppelpunkt gefolgt von einem Leerzeichen stehen; sonst ist die Ausgabe ein Syntaxfehler. Das gilt auch in Inversionsstellung (`sagt Anna: "gleich"`) und mit Plural-Subjekt (`sagen die zwei: "…"`).
  * Jede Ausgabeanweisung endet mit einem Zeilenumbruch `\n`, auch eine Eingabeaufforderung (`fragt nach …: "…"`).
  * Gleitkommazahlen werden mit Dezimalkomma in der kürzesten exakten Darstellung ausgegeben (z. B. `1,25`, `5,0`).
  * Programmausgaben erfolgen auf stdout in UTF-8.
  * Eingabe: Es wird genau eine Zeile gelesen; der Zeilenumbruch bestätigt die Eingabe. Wird ein mehrzeiliger Text eingefügt, wird nur die erste Zeile übernommen und der Rest des Eingabepuffers verworfen.
  * Leere Eingabe (nur Enter): `0` bei `int`, `0,0` bei `double`, bei Strings `""` (leerer String, Länge 0). Bei einer Zahlenabfrage erscheint dabei sofort der Hinweis `[HINWEIS]: Die Eingabe ist leer.`; bei einer Textabfrage gibt es keinen Hinweis. Der Hinweis erscheint bei jeder Zahlenabfrage, auch wenn die Variable eine Textvariable ist; sie erhält dann `""`.
  * Dateiende (EOF): Wie in C++ erhält die Variable den Wert einer leeren Eingabe (`0`, `0,0` bzw. `""`), und das Programm läuft weiter. Zusätzlich gibt das Programm einen Hinweis aus. Stammt die Eingabe aus einer Datei (z. B. `programm < datei.txt`): `[HINWEIS]: Die Datei <Dateiname> ist leer.`; `<Dateiname>` ist der Name der Datei ohne Pfad. Kann das Programm den Namen nicht ermitteln oder wurde die Datei inzwischen gelöscht, steht `<Dateiname>` wörtlich im Text: `[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden.` Stammt sie von der Tastatur oder aus einer Pipe: `[HINWEIS]: Die Eingabe ist leer.` Er erscheint wie der Hinweis bei einer Zahlenabfrage auf stdout und enthält nur diesen Text, ohne Zeile und Spalte (NFR-03).
  * Typ bei der Erstzuweisung durch eine Eingabe: Maßgeblich ist die erste Zuweisung an die Variable nach der Eingabe. Legt sie den Typ nicht eindeutig fest, wird die nächste Zuweisung geprüft, danach die übernächste, bis zur letzten Zuweisung. Legt auch die letzte den Typ nicht eindeutig fest, ergibt eine Zahl-Eingabe („Eingabe einer Zahl“, `Synonyme.md`, Abschnitt 1) `double` und eine Wert-Eingabe („Eingabe eines Werts“) `str`. Lässt sich nicht zwischen Zahl und Wert unterscheiden, ist der Typ `str`.
  * Ist der Typ bereits festgelegt und wird bei einer Zahlenabfrage ein Buchstabe oder Text eingegeben, wird er nach REQ-SYN-02 umgewandelt. Dabei gibt das Programm einen Hinweis aus. Er erscheint auf stdout, beginnt mit dem Präfix `[HINWEIS]:` und enthält nur den Text, ohne Datei, Zeile und Spalte (NFR-03). Text: `[HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die Zahl <Wert> umgewandelt.` `<Eingabe>` ist die Eingabe so, wie sie eingegeben wurde, mit führendem und nachstehendem Leerraum.
  * Jeder Hinweis erscheint sofort, wenn sein Anlass eintritt; das gilt für alle Hinweise.
  * Zahl-Erkennung bei einer Zahlenabfrage: Für die Entscheidung, ob die Eingabe eine Zahl ist, zählt führender und nachstehender Leerraum (Leerzeichen und Tabulatoren) nicht mit (`   5` und `5   ` $\rightarrow$ `5`). Als Zahl gilt ein gültiges Zahl-Literal (EBNF `number_literal`: `12,5`, `-3`), auch in der Schreibweise mit `e` oder `E` (`1e5` für `1 * 10^{5}`, `1,5e3`, `1e-5`, `1e+5`); das `e` bzw. `E` darf dabei nicht am Anfang und nicht am Ende stehen. Ein führendes `+` ist zulässig: Die Eingabe `+5` gilt als `5`, ohne Hinweis. Jede andere Eingabe (`e5`, `5e`, `5.5`, `1s4`) ist keine Zahl und wird mit dem Hinweis in ihre UTF-8-Byte-Summe umgewandelt. In der Byte-Summe zählt alles mit, was eingegeben wurde, auch der Leerraum, und im Hinweis steht die Eingabe mit ihm (` e5 ` $\rightarrow$ `218`, im Hinweis `" e5 "`). Eine Eingabe nur aus Leerzeichen und Tabulatoren ergibt bei einer Zahlenabfrage `0` bzw. `0,0`; dabei erscheint sofort der Hinweis `[HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die Zahl 0 umgewandelt.` (bei einer `double`-Variable mit `0,0`), mit der Eingabe so, wie sie eingegeben wurde. Bei einer Textabfrage ist sie ein String aus diesen Zeichen, ohne Hinweis. Bei einer Zahlenabfrage in eine Textvariable erscheinen dieselben Hinweise wie bei einer Zahlvariable, da nach einer Zahl gefragt wurde: bei einer Eingabe nur aus Leerraum der Hinweis mit `0`, bei jeder anderen Eingabe, die keine Zahl ist, der Hinweis mit ihrer UTF-8-Byte-Summe (Eingabe `abc`: `[HINWEIS]: Die Eingabe "abc" ist keine Zahl und wird in die Zahl 294 umgewandelt.`). Die Eingabe bleibt in der Textvariable ein Text: Die Variable erhält die Eingabe so, wie sie eingegeben wurde (`abc` bzw. die eingegebenen Leerzeichen; siehe unten).
  * Eingegebene Zahl und Typ der Variable: Die Variable behält ihren Typ (REQ-SYN-01); eine eingegebene Zahl wird nach REQ-SYN-02 in diesen Typ umgewandelt, auch in der Schreibweise mit Exponent (`1e5` in einer `double`-Variable $\rightarrow$ `100000,0`; `1e-5` in einer `int`-Variable $\rightarrow$ gerundet `0`; `12,5` in einer `int`-Variable $\rightarrow$ gerundet `12`). Wird eine Gleitkommazahl in eine `int`-Variable eingegeben, gibt das Programm dabei die Warnung zur Laufzeit aus (Text: REQ-SYN-02, Double $\rightarrow$ Int). Nach dem Typ der Variable richtet sich auch die Prüfung des Wertebereichs: `1e80` ist in einer `double`-Variable gültig und liegt in einer `int`-Variable außerhalb des Wertebereichs; in einer `str`-Variable bleibt die Eingabe ein Text. Hat die Variable ihren Typ noch nicht aus einer früheren Zuweisung, legt ihn die Regel zur Erstzuweisung durch eine Eingabe fest (siehe oben). Der Typ wird beim Kompilieren bestimmt; die eingegebene Zahl hat keinen Einfluss auf ihn (REQ-SYN-01).
  * Liegt eine eingegebene Zahl außerhalb des Wertebereichs, endet das Programm mit einem Laufzeitfehler (Exit-Code `7`; Text: REQ-SYN-01; REQ-SEM-06).
  * Eine Eingabe wird nie als Platzhalter ausgewertet: Spitze oder eckige Klammern in einer Eingabe bleiben unverändert (sie werden automatisch escaped), da der Benutzer des Programms dessen Variablen nicht kennt. Gibt der Benutzer bei `Anna fragt nach einem Namen: "Wie heißt du?"` den Text `<Paul>` ein, ist der Wert von `Anna` `<Paul>`: Die Länge ist 6, umgewandelt wird die Byte-Summe von `<Paul>`, `Anna` ist gleich dem Literal `"\<Paul\>"` (das eine wörtliche Klammer schreibt), in eine Datei wird `<Paul>` geschrieben, und die Ausgabe ist `<Paul>`. Bei einer Zahlenabfrage wird jedes Zeichen der Eingabe (auch die Klammern) nach REQ-SYN-02 umgewandelt.
  * Platzhalter werden nur einmal ausgewertet, und zwar im String-Literal des Quelltexts; Werte aus Variablen und Eingaben werden nie erneut ausgewertet.

### Semantik von Dialogen, Schleifen & Zufall
* REQ-SEM-01 (Dialog-Interpolation & Berechnung):
  * Bei `A fragt B: "..."` und B `antwortet: "..."` werden beide Strings im Terminal ausgegeben. B darf auch antworten, ohne gefragt worden zu sein.
  * Platzhalter: Steht im String-Literal einer Ausgabe ein Variablenname oder eine Rechnung in spitzen oder eckigen Klammern (`<Flurina>`, `[Flurina]`, `<Gelgia durch Flurina>`, `<Gelgia + Flurina>`; Beispiele 13, 14, 41), wird zur Laufzeit der aktuelle Wert eingesetzt; eine Rechnung wird dabei dynamisch ausgeführt.
    * Beide Klammerarten sind erlaubt.
    * Rechnungen dürfen mit Rechenzeichen (`+`, `-`, `*`, `/`) oder mit Wörtern (`plus`, `minus`, `mal`, `durch`) geschrieben werden.
    * Eine Rechnung in einem Platzhalter darf mehrere Operationen enthalten (`<A + B * C>`). Multiplikation und Division haben Vorrang vor Addition und Subtraktion; gleichrangige Operationen werden in der geschriebenen Reihenfolge ausgeführt (REQ-SYN-14). `<A + B * C>` ergibt `A + (B * C)`.
    * Platzhalter gelten bei jeder Ausgabe (String-Literale von `sagt:`, `gibt … aus`, `ruft`, `flüstert`, `fragt`, `antwortet:` und ihren Synonymen), im String-Literal einer Eingabeaufforderung (`fragt nach einer Zahl: "…"`), beim Schreiben in Dateien (`notiert sich:`, `schreibt sich auf:`, `wird mit: … überschrieben` und ihre Synonyme) und in allen Argumenten von Funktionsaufrufen, allgemein in allen String-Literalen, auch in Zuweisungen (`Paul heißt "<Emma>".`). Ohne Anführungszeichen ist ein Platzhalter gleichbedeutend mit dem Variablennamen bzw. der Rechnung (REQ-SYN-01). Die Schreibweise mit `\` für wörtliche Klammern gilt damit in allen String-Literalen. Ein eingesetzter Wert wird nicht erneut ausgewertet. Beispiel mit `Flurina merkt sich: 'Flurina übernimmt einen Text, welcher "Anna" heißt. Anna sagt …'` und `Emma ist 22. Emma übergibt Flurina "<Emma>".`:
      * `Anna sagt ihren Wert.` gibt `22` aus.
      * `Anna sagt: "Ich heiße <Anna>.".` gibt `Ich heiße 22.` aus.
      * `Anna sagt: "Ich heiße Anna.".` gibt `Ich heiße Anna.` aus.
      * `Anna` erhält dabei den String `"22"`, da das Argument in Anführungszeichen steht.
    * Wörtliche Klammern werden mit `\` geschrieben (REQ-LEX-03): `Anna sagt: "\[HINWEIS\] 3 \< 5".` gibt `[HINWEIS] 3 < 5` aus. Das gilt für beide Klammerarten und für öffnende und schließende Klammern (`\[`, `\]`, `\<`, `\>`).
    * Unbekannter Name in Klammern: Steht in den Klammern ein Name, der keine bekannte Variable ist (auch innerhalb einer Rechnung), ist das ein Fehler zur Compile-Zeit. Meldung: `[FEHLER]: Es wird eine nicht existierende Variable aufgerufen.` Datei (Hauptprogramm oder Bibliothek), Zeile und Spalte stehen nach NFR-03 vor dem Text.
    * Platzhalter im String-Literal einer Eingabeaufforderung werden ausgewertet: Bei `Anna fragt nach einer Zahl: "Wie alt ist <Paul>?"` wird der Wert von `Paul` ausgegeben; ist `Paul` nicht definiert, ist das ein Fehler.
    * Eingaben des Benutzers werden nie als Platzhalter ausgewertet; Klammern darin werden automatisch escaped (REQ-SYN-18).
  * Text außerhalb dieser Klammern wird unverändert ausgegeben, auch eine Zahl, die einer erfragten Rechnung entspricht: Rechnungen werden nur ausgeführt, wenn sie in spitzen oder eckigen Klammern stehen. Bei `Gelgia fragt nach einer Zahl. Flurina ist 20. Gelgia fragt Flurina: "Wie alt sind wir zusammen?". Flurina antwortet: "Wir sind zusammen 45.".` gibt das Programm bei der Eingabe 30 `Wir sind zusammen 45.` aus.
  * Welche Rechenoperation erfragt wurde, erkennt der Parser anhand der Fragewörter (`Synonyme.md`, Abschnitt 9); wurden mehrere Rechenoperationen durchgeführt, wird die gemeinte per Backtracking ermittelt. Jedes Fragewort zählt gleich; Vergleichswörter (z. B. `älter`, `schwerer`, `größer`) sind Fragewörter der Differenz wie `mehr` und `weniger`. Enthält eine Frage Fragewörter mehrerer Operationen:
    * Eine Rechnung in einem Platzhalter (`<Gelgia durch Flurina>`, Beispiel 14) gibt die Operation selbst an.
    * Sonst (z. B. bei `rechnet es aus`) haben Multiplikation und Division Vorrang vor Addition und Subtraktion. Kommen zwei gleichrangige Operationen vor, gilt die zuerst genannte.
    * `Um welchen Faktor bin ich älter als du?` enthält `Faktor` (Quotient) und `älter` (Differenz) und ergibt den Quotienten. `Wie viel älter bin ich als du?` ergibt die Differenz (Beispiele 12, 13).
    * Dieselbe Rangfolge gilt für Rechnungen außerhalb von Fragen (REQ-SYN-14).
  * Die Werte von A und B müssen zur Compile-Zeit nicht bekannt sein (sie dürfen aus Schleifen, Berechnungen, Eingaben usw. stammen); die Variablen selbst müssen zur Compile-Zeit bekannt sein.
  * Enthält der Antwort-Satz vorab `B rechnet es aus und merkt sich das Ergebnis, und B antwortet:`, wird das Ergebnis der erfragten Operation in B gespeichert: `B = A + B` bzw. `B = A * B` bzw. `B = A - B` bzw. `B = A / B` (je nach erfragter Operation; es gilt immer „Frager op Gefragter“); ein Platzhalter `<B>` gibt danach diesen Wert aus (Beispiel 13). Ohne `und merkt sich das Ergebnis` (`B rechnet es aus, und B antwortet:`) wird die erfragte Operation ebenfalls ausgeführt, bei einer Division mit der Prüfung auf Division durch 0 (REQ-SYN-14); das Ergebnis wird verworfen, und die Antwort ändert keine Variable.
* REQ-SEM-02 (Schleifen-Semantik):
  * Schleifenform: Steht `solange` vor dem Schleifenkörper (`Solange Anna größer als 2 ist, "…"`, `Solange, bis Flurina 6 ist, "…"`), ist es eine while-Schleife. Steht `solange` nach dem Schleifenkörper bzw. der Aktion (`"…", solange Anna größer als 2 ist.`, Beispiele 8, 10, 43–45), ist es eine do-while-Schleife. Das Komma direkt nach `solange` ist optional.
  * Zählschleife (`solange, bis X N ist`): Bedingung `X <= N`; am Ende jedes Schleifendurchlaufs wird automatisch `X += 1` eingefügt (bei `double`: `X += 1,0`). N darf ein Literal oder ein Bezeichner sein. Ist `X` schon vor der Schleife größer als `N`, wird eine while-Schleife gar nicht begonnen; eine do-while-Schleife läuft mindestens einmal durch.
  * Automatische Schrittweite: Es gibt sie nur bei `bis` (siehe oben) und bei einem Vergleich mit `als` (`solange <Variable/Feld> größer als … ist` $\rightarrow$ die Variable wird am Ende jedes Durchlaufs um 1 verringert; `solange <Variable/Feld> kleiner als … ist` $\rightarrow$ um 1 erhöht). Ausschlaggebend ist das Wort `bis` bzw. `als`.
  * Bei `continue` wird die Schrittweite ausgeführt (Beispiel 43). Bei `break` wird sie nicht ausgeführt, weil die Schleife nicht weiterläuft (Beispiel 44).
  * Ohne `bis` bzw. `als` (z. B. `solange, Flurina kleiner 6 ist`, Beispiel 10) gibt es keine automatische Schrittweite; die Schleife ist dann eine gewollte Endlosschleife, in die selbst eine Abbruchbedingung eingebaut werden muss.
  * `kleiner` bedeutet auch in Schleifen `<`, `kleiner gleich` `<=`; entsprechend `größer` und `größer gleich`.
  * Die Schreibweise `solange dass` ist ungültig.
  * Wird die Schleifenvariable im Schleifenkörper nie verändert, wird eine Warnung ausgegeben. Bei einer erkennbaren Endlosschleife wird eine Warnung ausgegeben.
  * `wird dieser Schleifendurchgang übersprungen` (und Synonyme, darunter `abgebrochen`) beendet den aktuellen Durchlauf (`continue`, Beispiel 43); `wird diese Schleife abgebrochen` (und Synonyme, darunter `übersprungen`) beendet die Schleife (`break`, Beispiel 44). Unterschieden wird an `Schleifendurchgang` bzw. `Schleife`. Nur innerhalb von Schleifen zulässig.
* REQ-SEM-03 (Zufallszahlen-Grenzen & Generator):
  * Bei der Phrase `zwischen A und B` gelten strikte (exklusive) Grenzen `(A, B)`:
    * Für Ganzzahlen (`int`): Zufallszahl im effektiven Bereich `[A+1, B-1]` (ganzzahlig).
    * Für Gleitkommazahlen (`double`): Zufallszahl im effektiven Bereich `[A+10^{-70}, B-10^{-70}]`.
    * Sind die Grenzen gemischt (eine Ganzzahl, eine Gleitkommazahl), gilt die Gleitkomma-Regel.
  * Compile-Fehler bei leerem effektiven Intervall oder zu schmalem Bereich:
    * Ganzzahlen: `B - A < 2` (d. h. `A+1 > B-1`). Meldung: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine zufällige Ganzzahl zwischen '<Untergrenze>' und '<Obergrenze>' zu wählen, jedoch liegt keine Ganzzahl in diesem Bereich. Die Obergrenze muss um mindestens 2 größer sein als die Untergrenze.`
    * Gleitkommazahlen (auch bei gemischten Grenzen): `B - A < 0,2`. Die Mindestbreite des Bereichs ist `0,2`; ein Bereich mit genau dieser Breite (z. B. `zwischen 5,0 und 5,2`) ist zulässig. Damit ist auch jedes leere Intervall (`B - A <= 2 * 10^{-70}`) ein Fehler beim Kompilieren. Die Breite wird exakt aus den beiden Zahl-Literalen berechnet, nicht mit gerundeten Gleitkommawerten. Meldung: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, eine zufällige Gleitkommazahl zwischen '<Untergrenze>' und '<Obergrenze>' zu wählen, jedoch ist der Bereich zu schmal. Die Obergrenze muss um mindestens 0,2 größer sein als die Untergrenze.`
    * `<Untergrenze>` ist die erste und `<Obergrenze>` die zweite Zahl der Phrase, jeweils so, wie sie im Quelltext steht. Die Texte gelten auch, wenn die Grenzen vertauscht (`zwischen 55 und 2`) oder gleich (`zwischen 5 und 5`) sind. Sind beide Grenzen Ganzzahlen, erscheint der Text für Ganzzahlen, sonst (auch bei gemischten Grenzen) der Text für Gleitkommazahlen.
  * Konstante Faltung (nur Ganzzahlen): Ist `B - A == 2`, so ist der einzige gültige Wert `A+1 = B-1`; der Kompiler ersetzt den Ausdruck durch dieses konstante Literal (z. B. `zwischen 5 und 7` $\rightarrow$ `6`).
  * Bereichsabbildung für Ganzzahlen: `min_eff + (r_int mod (max_eff - min_eff + 1))`.
  * Gleitkommazahlen: Zuerst wird aus der Ganzzahl-Tabelle eine Ganzzahl im ganzzahligen Teil des Bereichs gewählt (bei `zwischen 5 und 10,1`, effektiv `[5 + 10^{-70}, 10,1 - 10^{-70}]`, eine Zahl von 5 bis 10) und zu `double` umgewandelt. Eine ganzzahlige Obergrenze gehört nicht zum ganzzahligen Teil des Bereichs, da sie kein Ergebnis liefern kann (bei `zwischen 5,5 und 6,0` nur die Zahl 5, bei `zwischen 5,0 und 100,0` eine Zahl von 5 bis 99). Dann wird ein Bruchteil aus der Gleitkomma-Tabelle (Werte im Intervall `(0, 1)`) gewählt und addiert.
    * Ist die Summe aus Ganzzahl und Bruchteil kleiner als die Untergrenze (z. B. bei `zwischen 5,1 und 10,1` die Ganzzahl 5 und ein Bruchteil bis 0,1), wird der Bruchteil angepasst: `(<Bruchteil> / 10) + <Bruchteil der Untergrenze>`; das Ergebnis wird zur Ganzzahl addiert. Untergrenze ist die effektive Untergrenze. Beispiel: `zwischen 5,1 und 10,1` (effektive Untergrenze `5,1 + 10^{-70}`), Ganzzahl 5, Bruchteil 0,08 $\rightarrow$ `(0,08 / 10) + (0,1 + 10^{-70}) = 0,108 + 10^{-70}` $\rightarrow$ Zufallszahl `5,108 + 10^{-70}`.
    * Liegt die Ganzzahl innerhalb des Bereichs (z. B. 8), bleibt der Bruchteil unverändert.
    * Anteile eines berechneten Bruchteils, die kleiner als `10^{-70}` sind, werden abgeschnitten, nicht gerundet.
    * Genauigkeit: Grenzen und Bruchteil behalten die Genauigkeit `10^{-70}` unabhängig davon, wie viele Stellen die Ganzzahl vor dem Komma hat. Die geringere Anzahl der Nachkommastellen bei mehreren Stellen vor dem Komma (REQ-SYN-01) gilt erst nach dem Addieren von Ganzzahl und Bruchteil und ist für die Wahl der Zufallszahl unerheblich.
    * Obere Grenze: Liegt die Summe über der Obergrenze, gilt dieselbe Formel `(<Bruchteil> / 10) + <Bruchteil der Untergrenze>`. Ablauf:
      1. Die Formel wird auf den gewählten Bruchteil angewendet.
      2. Liegt die Summe noch immer über der Obergrenze, wird die Formel ein zweites Mal angewendet, und zwar auf das Ergebnis der ersten Anwendung (kein neuer Bruchteil aus der Tabelle).
      3. Liegt die Summe auch dann über der Obergrenze, wird eine neue Ganzzahl gewählt; der zuletzt berechnete Bruchteil wird beibehalten und zur neuen Ganzzahl addiert. Die neue Ganzzahl wird wie die erste aus der Ganzzahl-Tabelle gewählt und kann dieselbe sein wie zuvor. Für diese Summe gelten wieder die Regeln dieses Abschnitts.
      4. Liegt die Summe nach einer neuen Ganzzahl und zwei weiteren Anwendungen der Formel (Schritte 1 und 2) noch immer über der Obergrenze, wird stattdessen ein neuer Bruchteil aus der Gleitkomma-Tabelle gewählt und zur aktuellen Ganzzahl addiert; dabei zählt der Zähler der Gleitkomma-Tabelle weiter. Für diese Summe gelten wieder die Regeln dieses Abschnitts, beginnend mit Schritt 1: Liegt sie nach Schritt 2 noch über der Obergrenze, folgt wieder Schritt 3. Enthält der ganzzahlige Teil des Bereichs nur eine Ganzzahl, liegt die Summe wegen der Mindestbreite von `0,2` schon nach Schritt 1 im Bereich.
    * Beispiel: `zwischen 5,8 und 10,2`, effektiv `[5,8 + 10^{-70}, 10,2 - 10^{-70}]`; Ganzzahl 10, Bruchteil 0,75. Der Bruchteil der Untergrenze ist `0,8 + 10^{-70}`.
      1. `(0,75 / 10) + (0,8 + 10^{-70}) = 0,875 + 10^{-70}` $\rightarrow$ `10,875 + 10^{-70}` liegt über der Obergrenze.
      2. `((0,875 + 10^{-70}) / 10) + (0,8 + 10^{-70}) = 0,8875 + 10^{-70}` (Anteile, die kleiner als `10^{-70}` sind, fallen weg) $\rightarrow$ `10,8875 + 10^{-70}` liegt über der Obergrenze.
      3. Neue Ganzzahl, z. B. 5: `5 + 0,8875 + 10^{-70}` liegt im Bereich (größer als `5,8 + 10^{-70}`) $\rightarrow$ Zufallszahl `5,8875 + 10^{-70}`.
    * Beispiel mit neuem Bruchteil: `zwischen 5,9 und 6,1`; Ganzzahl 6, Bruchteil 0,5 (die Anteile `10^{-70}` sind hier weggelassen). Der Bruchteil der Untergrenze ist 0,9.
      1. `6 + 0,5 = 6,5` liegt über der Obergrenze $\rightarrow$ `(0,5 / 10) + 0,9 = 0,95` $\rightarrow$ `6,95` liegt über der Obergrenze.
      2. `(0,95 / 10) + 0,9 = 0,995` $\rightarrow$ `6,995` liegt über der Obergrenze.
      3. Neue Ganzzahl, z. B. wieder 6: `6,995` liegt über der Obergrenze $\rightarrow$ `(0,995 / 10) + 0,9 = 0,9995`, dann `(0,9995 / 10) + 0,9 = 0,99995` $\rightarrow$ `6,99995` liegt über der Obergrenze.
      4. Neuer Bruchteil, z. B. 0,04: `6 + 0,04 = 6,04` liegt im Bereich $\rightarrow$ Zufallszahl `6,04`.
  * `X sagt eine zufällige Zahl zwischen A und B` weist X die Zufallszahl zu und gibt sie aus.
  * Bei `wählt ein <Liste> aus` wird ein zufälliges Element im Indexbereich `[0, Länge - 1]` gewählt: Aus dem Werte-Array der Ganzzahl-Tabelle wird ein Wert gelesen und mit der Bereichsabbildung für Ganzzahlen auf den Indexbereich abgebildet (`Wert mod Länge`); dabei zählt der Zähler der Ganzzahl-Tabelle weiter (Beispiel 33).
    * Ist die Liste zur Laufzeit leer, ist das ein Laufzeitfehler (REQ-SEM-06): `[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste einen Wert auszuwählen.`
    * Steht schon beim Kompilieren deterministisch fest, dass die Liste leer ist, ist das ein Fehler des Kompilers: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht, aus der leeren Liste '<Listenname>' einen Wert auszuwählen.`
  * Master-Tabellen: `(Index, Sprung-Index, Wert)` in `Mastertabelle_Ganzzahl.txt` und `Mastertabelle_Gleitkommazahl.txt` (je 250 001 Einträge). Die Sprung-Indizes jeder Tabelle bilden einen einzigen Zyklus über alle Einträge. Sie werden bei der Installation als Textdateien mitgeliefert; jeder Benutzer kann eine eigene Master-Tabelle verwenden.
  * Erzeugung des Werte-Arrays bei der Kompilierung:
    1. Der Kompiler wählt einen zeitabhängigen Startindex (vergleichbar mit `srand(time(NULL)); Startindex = rand() % 250001;` in C).
    2. Der Wert an diesem Index wird in eine 256-Bit-Zahl umgewandelt und an den Anfang des Werte-Arrays geschrieben.
    3. Der Kompiler springt zum angegebenen Sprung-Index und schreibt dessen Wert als nächsten Wert in das Array; dies wird wiederholt, bis der Sprung-Index des aktuellen Index der Startindex ist.
    4. Ein Hilfsarray mit 250 001 Einträgen, mit `-1` initialisiert, merkt sich die besuchten Indizes, damit kein Index doppelt besucht wird. Am Ende müssen alle Indizes besucht worden sein; ein fehlender Index ist damit erkennbar. Bilden die Sprung-Indizes einer Master-Tabelle mehr als einen Zyklus, ist das ein Fehler: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält mehr als nur einen Zyklus, erwartet wird jedoch nur ein Zyklus durch alle Einträge.`
    5. Das Hilfsarray wird nach der Kompilierung verworfen. Dem erzeugten Programm werden beide Werte-Arrays übergeben (je eines aus `Mastertabelle_Ganzzahl.txt` und `Mastertabelle_Gleitkommazahl.txt`), auch wenn es nur eine Art von Zufallszahlen verwendet; die Master-Tabellen selbst werden nicht im erzeugten Programm gespeichert.
  * Ein Programm erhält die Werte-Arrays nur, wenn es eine Zufallsanweisung (Zufallszahl oder `wählt … aus`) enthält, die vom Hauptprogramm aus erreichbar ist. Ein solches Programm erhält immer beide Werte-Arrays, und beide Master-Tabellen werden geprüft. Ist keine Zufallsanweisung erreichbar, erhält das Programm keine Werte-Arrays; die Master-Tabellen werden dann weder gelesen noch geprüft.
    * Erreichbar ist eine Anweisung, wenn es vom Beginn des Hauptprogramms einen Weg zu ihr gibt. Es genügt, dass das Programm theoretisch dorthin gelangen kann, z. B. weil eine Eingabe es über eine Verzweigung zu dieser Anweisung führen könnte; ob das bei einem Programmlauf tatsächlich geschieht, spielt keine Rolle.
    * Als erreichbar zählen damit auch Anweisungen in den Zweigen einer Verzweigung, in Schleifen und in Funktionen, die von einer erreichbaren Stelle aus aufgerufen werden (auch über weitere Funktionen).
    * Nicht erreichbar sind Anweisungen in einem Zweig einer Verzweigung, wenn beim Kompilieren deterministisch feststeht, dass dieser Zweig nie ausgeführt wird (z. B. weil seine Bedingung zwei Konstanten vergleicht und falsch ist). Steht das nicht deterministisch fest (z. B. weil die Bedingung von einer Eingabe abhängt), zählt der Zweig als erreichbar.
    * Dasselbe gilt für den Körper einer Schleife: Steht beim Kompilieren deterministisch fest, dass ihre Bedingung schon vor dem ersten Durchlauf falsch ist und der Körper deshalb nie ausgeführt wird, sind die Anweisungen im Körper nicht erreichbar. Der Körper einer do-while-Schleife läuft mindestens einmal durch (REQ-SEM-02) und zählt deshalb als erreichbar, wenn die Schleife erreichbar ist.
    * Nicht erreichbar sind auch Anweisungen hinter einer Schleife, bei der beim Kompilieren deterministisch feststeht, dass sie nie verlassen wird (REQ-SEM-07). Der Text hinter `Das Programm endet hier.` und hinter `Die Funktion endet hier.` wird dagegen ganz ignoriert, auf oberster Ebene bis zum Ende der Datei, sonst bis zum Ende des Blocks bzw. des Funktionskörpers (REQ-SEM-07). Steht das bei einer Schleife nicht deterministisch fest, zählen die Anweisungen dahinter als erreichbar.
    * Nicht erreichbar sind außerdem Anweisungen in Funktionen, die nie oder nur von nicht erreichbaren Stellen aus aufgerufen werden, und in Funktionen einer eingebundenen Bibliothek, die das Programm nicht verwendet. Eine Zufallsanweisung, die nur an nicht erreichbaren Stellen im Quellcode steht, macht das Programm nicht zu einem Programm mit Zufall.
  * Fehler bei den Master-Tabellen sind Fehler beim Kompilieren; der Kompiler endet mit dem Exit-Code `1` (NFR-04). Der Fehler liegt außerhalb des Quellcodes; die Meldungen nennen deshalb keine Quelldatei und keine Stelle im Quellcode und haben nicht die Form `[FEHLER]: <Datei>:<Zeile>:<Spalte>: <Text>` (NFR-03). Der Kompiler ersetzt oder ergänzt eine Master-Tabelle nie stillschweigend und fährt nicht mit einer unvollständigen Tabelle fort.
    * Jede Meldung zu einer einzelnen Master-Tabelle nennt deren Dateinamen (`Mastertabelle_Ganzzahl.txt` bzw. `Mastertabelle_Gleitkommazahl.txt`). Beide Master-Tabellen werden geprüft; ist jede fehlerhaft, erscheinen zuerst die Meldungen zur Ganzzahl-Tabelle, dann die zur Gleitkomma-Tabelle. Je Tabelle wird in dieser Reihenfolge geprüft: fehlt, nicht lesbar, leer, falsche Anzahl der Einträge, falsche Anzahl der Spalten, Buchstabe anstatt einer Zahl, Sonderzeichen anstatt einer Zahl, Kommazahl anstatt einer Ganzzahl, Index außerhalb des Bereichs, Wert außerhalb des Bereichs, doppelter Index, mehr als ein Zyklus.
    * Fehlt eine Master-Tabelle, ist sie nicht lesbar oder leer, wird zu dieser Tabelle nur dieser Fehler gemeldet; ihre Zeilen werden dann nicht geprüft. Sonst wird jede Zeile geprüft: Je Zeile wird nur der erste Fehler in der Reihenfolge der Prüfung gemeldet, und jede fehlerhafte Zeile erhält eine eigene Meldung; die Meldungen einer Tabelle erscheinen in der Reihenfolge der Zeilen. Hat die Tabelle die falsche Anzahl der Einträge, erscheint zuerst die Meldung zur Anzahl; danach erscheinen zusätzlich die Meldungen zu allen fehlerhaften Zeilen. Der Zyklus wird nur geprüft, wenn die Anzahl der Einträge stimmt und keine Zeile fehlerhaft ist.
    * Fehlt eine Master-Tabelle: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' fehlt. Es konnte kein Array für die Zufallszahlen erzeugt werden.` Dasselbe gilt, wenn statt der Datei ein Verzeichnis vorliegt.
    * Ist eine Master-Tabelle nicht lesbar: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' kann durch fehlende Leserechte nicht gelesen werden. Es konnte kein Array für die Zufallszahlen erzeugt werden.`
    * Ist eine Master-Tabelle leer: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' für die Zufallszahlen ist leer.` Sind beide Master-Tabellen leer, erscheint stattdessen nur: `[FEHLER]: Die Dateien für die Zufallszahlen sind leer.`
    * Hat eine nicht leere Master-Tabelle nicht 250 001 Einträge: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält <Anzahl> Einträge, erwartet werden 250001 Einträge. Es konnte kein Array für die Zufallszahlen erzeugt werden.` `<Anzahl>` ist die Zahl der Einträge dieser Tabelle. Jede nicht leere Zeile zählt als Eintrag, auch eine fehlerhafte; leere Zeilen zählen nicht.
    * Aufbau einer Zeile: drei Spalten (Index, Sprung-Index, Wert), getrennt durch Leerzeichen oder Tabulatoren. Eine Zahl besteht aus Ziffern, optional mit einem Minus davor, optional mit Nachkommastellen nach einem Dezimaltrenner und optional mit einem Exponenten (`e` oder `E`, optional ein Vorzeichen, Ziffern), z. B. `5`, `0,5`, `1E3`, `4,68e-06`. Dezimaltrenner sind in beiden Tabellen und in jeder Spalte das Dezimalkomma und der Dezimalpunkt (z. B. `0.5`, `4.684508066007141e-06`). Ob eine Zahl eine Ganzzahl oder eine Kommazahl ist, richtet sich in beiden Tabellen und in jeder Spalte nach der Regel für Zahl-Literale beim Rechnen (REQ-LEX-03): Ohne Exponent ist eine Zahl mit Nachkommastellen eine Kommazahl (`0,5`, `0.5`, `1,0`) und jede andere eine Ganzzahl. Mit Exponent ist sie eine Kommazahl, wenn nach dem Verschieben des Kommas geschriebene Nachkommastellen übrig bleiben (`1e-5`, `1,55e1`, `1.0e0`), sonst eine Ganzzahl (`1e3` und `1E3` sind `1000`; `1,5e3` und `1.5e3` sind `1500`). Eine Ganzzahl mit Exponent zählt mit ihrem ausgeschriebenen Wert (`1e3` als Index ist der Index `1000`). Eine Kommazahl ist in der Ganzzahl-Tabelle ein Fehler (siehe unten). Ganzzahlen und Kommazahlen sind Zahlen; die Exponentenschreibweise zählt nicht als Buchstabe. Index und Sprung-Index müssen Ganzzahlen sein, ebenso der Wert in der Ganzzahl-Tabelle; der Wert in der Gleitkomma-Tabelle darf eine Kommazahl sein.
    * `<Zeile>` ist in den folgenden Texten die Nummer der Zeile in der Master-Tabelle (die erste Zeile hat die Nummer 1; leere Zeilen werden mitgezählt).
    * Hat eine Zeile nicht drei Spalten: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' zu <wenige/viele> Spalten. Erwartet werden 3, vorhanden sind <Anzahl>.` `<Anzahl>` ist die Zahl der Spalten dieser Zeile.
    * Ist eine Spalte keine Zahl und enthält sie einen Buchstaben: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' einen Buchstaben anstatt einer Zahl.`
    * Ist eine Spalte keine Zahl und enthält sie keinen Buchstaben (z. B. `5#`): `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' ein Sonderzeichen anstatt einer Zahl.`
    * Steht eine Kommazahl, wo eine Ganzzahl stehen muss: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' eine Kommazahl als <Index/Sprung-Index/Wert>, erwartet wird jedoch eine Ganzzahl.` Genannt wird die erste betroffene Spalte der Zeile; `Wert` gilt nur bei der Ganzzahl-Tabelle. Das gilt in beiden Tabellen für jede Kommazahl, also auch für `0,5`, `0.5`, `1e-5` und `1,55e1`. `1e3`, `1E3` und `1.5e3` sind Ganzzahlen und damit kein Fehler.
    * Liegt ein Index außerhalb des Bereichs: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' einen Index außerhalb des zulässigen Bereichs von 0-250000.` Das gilt für den Index und den Sprung-Index.
    * Liegt ein Wert der Gleitkomma-Tabelle außerhalb des Bereichs: `[FEHLER]: Die Mastertabelle 'Mastertabelle_Gleitkommazahl.txt' enthält in der Zeile '<Zeile>' einen Wert außerhalb des zulässigen Bereichs. Der Wert muss größer als 0 und kleiner als 1 sein.` Das gilt auch für den Wert `0`.
    * Liegt ein Wert der Ganzzahl-Tabelle außerhalb des Bereichs: `[FEHLER]: Die Mastertabelle 'Mastertabelle_Ganzzahl.txt' enthält in der Zeile '<Zeile>' einen Wert außerhalb des zulässigen Bereichs. Der Bereich geht von '0' bis '2^{255} - 1'.`
    * Steht ein Index mehrfach in einer Master-Tabelle: `[FEHLER]: Die Mastertabelle 'Mastertabelle_<Ganzzahl/Gleitkommazahl>.txt' enthält in der Zeile '<Zeile>' den Index '<Index>', der schon in der Zeile '<Zeile des ersten Vorkommens>' steht.` Die Meldung erscheint bei jeder weiteren Zeile mit diesem Index; `<Index>` steht so da wie in dieser Zeile. Als erstes Vorkommen zählt die erste Zeile mit drei Spalten, deren Index diese Zahl ist, auch wenn sie selbst einen Fehler im Sprung-Index oder im Wert hat.
    * Bilden die Sprung-Indizes mehr als einen Zyklus, gilt die Meldung aus Schritt 4.
  * Laufzeit: Jeder Programmstart desselben Kompilats verwendet dieselben Werte-Arrays. Jedes der beiden Werte-Arrays (Ganzzahlen, Gleitkommazahlen) hat einen eigenen Zähler. Beim ersten Wert, der aus einem Werte-Array gelesen wird, leitet das erzeugte Programm den Index in dieses Array aus der Systemzeit ab, analog zu `srand(time(NULL))` in C (vergleichbar mit Schritt 1). Für jeden weiteren Wert aus demselben Werte-Array im selben Programmlauf wird dessen Zähler um 1 erhöht; der Eintrag mit dem Index 250 000 wird noch verwendet, danach springt der Zähler auf 0. Index und Sprung-Index der Master-Tabellen werden im erzeugten Programm nicht gespeichert.
  * Der erste Index hängt nur von der Systemzeit ab, nicht von einem gesetzten Seed. Es gibt keine Umgebungsvariable und keine andere Einstellung für einen Seed, auch nicht für Tests und nicht für den Startindex bei der Kompilierung.
* REQ-SEM-04 (Nachgestellte Bedingung): `, wenn dies …` ist bei allen Ausgabeanweisungen zulässig; `dies` bezeichnet das, was die Anweisung ausgibt (in `Flurina sagt sein Alter, wenn dies kleiner als 0 ist.` das Alter), nicht die Variable, die als Subjekt des Satzes steht. In `X sagt …, wenn dies … ist solange, bis …` ist `solange, bis …` eine Schleife um die bedingte Ausgabe (mit Erhöhung am Ende jedes Durchlaufs), `wenn dies …` eine Bedingung vor der Ausgabe.
* REQ-SEM-05 (Verzweigungen):
  * Als einzeilige Aktion sind alle `single_loop_action`s erlaubt (insbesondere alle `io_statement`s) sowie `loop_control`.
  * `sonst` ohne nachgestellte Bedingung (`…, sonst <Aktion>`) fängt alle übrigen Fälle ab und steht als letzte Alternative der Wenn-Anweisung. Mit nachgestellter Bedingung (`…, sonst <Aktion>, falls <Bedingung>`) gilt die Aktion nur, wenn keine der vorhergehenden Bedingungen und diese Bedingung zutrifft.
  * `Falls` ist gleichwertig zu `Wenn` (weitere Synonyme: `Synonyme.md`, Abschnitt 6); `dann` nach der Bedingung ist optional.
* REQ-SEM-06 (Laufzeitfehler):
  * Bei einem Laufzeitfehler gibt das Programm nur einen Text aus, der die Art des Fehlers beschreibt, und endet mit dem Exit-Code `8` (Laufzeitfehler, NFR-04). Beispiel: `[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen.` (Division durch 0).
  * Laufzeitfehler sind nur Fehler, die erst während der Ausführung entstehen (z. B. eine Division durch eine Variable, in die 0 eingegeben wurde). Steht ein Fehler bereits zur Compile-Zeit fest (z. B. eine Division durch das Literal 0), ist er ein Fehler des Kompilers.
  * Ausnahme Dateifehler (Datei kann nicht angelegt werden, keine Rechte, ungültiges UTF-8 beim Lesen): Das Programm endet mit dem Exit-Code `3` (Dateifehler, NFR-04); die internen Fehlercodes liegen im Bereich 200–299 (REQ-SYN-06). Texte: REQ-SYN-06.
  * Ausnahme Überlauf (Zahlenwert außerhalb des Wertebereichs, REQ-SYN-01): Das Programm endet mit dem Exit-Code `7` (Typen und Semantik, NFR-04); die internen Fehlercodes liegen im Bereich 600–699. Text: REQ-SYN-01.
  * Die internen Fehlercodes der übrigen Laufzeitfehler liegen im Bereich 700–799 (NFR-04).
  * Laufzeitfehler und Warnungen zur Laufzeit nennen keine Namen von Variablen oder Listen, da diese Namen im erzeugten Programm nicht mehr vorhanden sind. Meldungen des Kompilers nennen die Namen der Variablen, auch von Listen.
  * Texte der Laufzeitfehler beim Lesen, Löschen und Herausnehmen aus Listen: REQ-SYN-13; bei der Rückgabe eines Ergebnisses ohne Rechnung: REQ-SYN-14; bei einem Index außerhalb der Liste bzw. des Arrays: REQ-SYN-12, REQ-SYN-13.
  * Alle Laufzeitfehler beginnen mit dem Präfix `[LAUFZEITFEHLER]:`, auch die Division durch 0.
  * Eine Warnung zur Laufzeit (Präfix `[WARNUNG]:`, REQ-SYN-02, REQ-SYN-14) beendet das Programm nicht. Sie erscheint auf stderr und enthält weder Datei noch Zeile und Spalte.
  * Bei normalem Programmende ist der Exit-Code `0`.
  * Die Meldung erscheint auf stderr und enthält keine Zeilennummer im `.deu`-Quelltext.
  * Erzeugte Programme erhalten keine Kommandozeilenargumente.
* REQ-SEM-07 (Programmende und Funktionsende):
  * Das Hauptprogramm hat einen festen Endpunkt: die Anweisung `Das Programm endet hier.` (EBNF `program_end`) auf oberster Ebene, vor oder nach dem Marker `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` (REQ-MOD-06). An dieser Stelle endet das Programm mit dem Exit-Code `0` (REQ-SEM-06).
  * Gleichbedeutend sind `Das Programm ist hier zu Ende.`, `Das Programm hört hier auf.`, `Das Programm wird hier beendet.`, `Das Programm stoppt hier.` und `Das Programm endet an dieser Stelle.` (`Synonyme.md`, Abschnitt 11). Alles, was für `Das Programm endet hier.` gilt, gilt auch für diese Schreibweisen.
  * Fehlt die Anweisung im Hauptprogramm, ist das ein Fehler beim Kompilieren: `[FEHLER]: <Dateiname des Hauptprogramms>: Das Programm besitzt keinen festen Endpunkt.` Die Meldung hat keine Stelle im Quelltext; vor dem Text steht nur der Dateiname des Hauptprogramms (NFR-03). Der Kompiler endet mit dem Exit-Code `6` (Syntax und Grammatik, NFR-04). Das gilt auch für ein leeres Hauptprogramm; eine eigene Meldung für ein leeres Hauptprogramm gibt es nicht (REQ-FILE-08). Als fester Endpunkt zählt nur eine Anweisung auf oberster Ebene; eine Anweisung in einem Block (siehe unten) genügt nicht.
  * Alles hinter dem festen Endpunkt wird ignoriert: Der Text des Hauptprogramms hinter der ersten Anweisung `Das Programm endet hier.` auf oberster Ebene wird weder geprüft noch kompiliert noch ausgeführt und führt zu keiner Meldung, auch wenn er fehlerhaft ist. Funktionen, Strukturen und Variablen, die erst dahinter definiert werden, existieren nicht; dasselbe gilt für einen Marker oder eine Einbindung dahinter. Die Prüfungen der ganzen Datei (Dateiendung, Codierung; REQ-FILE-02, REQ-FILE-04) bleiben davon unberührt.
  * Verbindung mit `und`: Die Anweisung darf mit `und` mit anderen Anweisungen in einem Satz stehen (EBNF `statement`); nach `und` wird der Artikel klein geschrieben. Ignoriert wird alles, was hinter ihr steht, auch der Rest des Satzes: Bei `Das Programm endet hier und Anna sagt 5.` wird `und Anna sagt 5.` ignoriert. Was im Satz vor ihr steht, wird ausgeführt: Bei `Anna sagt 5 und das Programm endet hier.` wird `Anna sagt 5` ausgeführt, danach endet das Programm. Dasselbe gilt für `Die Funktion endet hier.`
  * In Blöcken: Die Anweisung darf außerhalb von Funktionen auch im Block einer Verzweigung oder Schleife stehen (`Wenn Anna 5 ist, "Das Programm endet hier.".`). Wird sie dort erreicht, endet das Programm an dieser Stelle mit dem Exit-Code `0`. Der Text hinter dem Block wird wie sonst geprüft und kompiliert. Der Rest des Blocks hinter ihr wird ignoriert wie der Text hinter dem festen Endpunkt: weder geprüft noch kompiliert noch ausgeführt, ohne Meldung. Ignoriert wird bis zum schließenden Anführungszeichen dieses Blocks; das Anführungszeichen dient hier nur dazu, das Ende des ignorierten Texts zu zeigen. Dafür werden im ignorierten Text nur die Anführungszeichen paarweise gezählt, damit das schließende Zeichen des Blocks gefunden wird. Fehlt das schließende Zeichen, gilt der übliche Fehler für einen nicht geschlossenen Block. Sonst erscheint in ignoriertem Text keine Meldung, auch nicht der Fehler für eine vertauschte Anweisung (siehe unten).
  * Bibliotheken: Geprüft wird nur das Hauptprogramm (die erste übergebene Datei, REQ-CLI-01). Eine Bibliothek braucht die Anweisung nicht, und es wird dort nicht geprüft, ob sie vorhanden ist. Steht sie in einer Bibliothek, ist das erlaubt, damit dieselbe Datei als Hauptprogramm und als Bibliothek übergeben werden kann (Beispiele 24, 25). Sie beendet dort das Hauptprogramm nicht, da Top-Level-Code von Bibliotheken nie ausgeführt wird (REQ-MOD-08). Der Text hinter der ersten Anweisung auf oberster Ebene wird aber auch in einer Bibliothek ignoriert: weder geprüft noch kompiliert; Funktionen, Strukturen und Top-Level-Variablen, die erst dahinter definiert werden, werden nicht weitergegeben (REQ-MOD-05, REQ-MOD-06). Dieselbe Datei verhält sich damit als Hauptprogramm und als Bibliothek gleich.
  * Funktionsende: In einem Funktionskörper steht stattdessen die Anweisung `Die Funktion endet hier.` (EBNF `function_end`), direkt im Körper oder im Block einer Verzweigung oder Schleife der Funktion. Wird sie erreicht, endet dieser Aufruf der Funktion an dieser Stelle, und das Programm läuft hinter dem Aufruf weiter. Gleichbedeutend sind `Die Funktion ist hier zu Ende.`, `Die Funktion hört hier auf.`, `Die Funktion wird hier beendet.`, `Die Funktion stoppt hier.` und `Die Funktion endet an dieser Stelle.`.
    * Rückgabewert: Gibt die Funktion sonst nichts zurück (Rückgabetyp `void`, REQ-SYN-07), endet der Aufruf ohne Rückgabewert. Gibt sie sonst eine Ganzzahl zurück, gibt sie an dieser Stelle `0` zurück, bei einer Gleitkommazahl `0,0` und bei einem Text `""`. Bei einer Struktur erhält jedes Feld den Standardwert seines Typs. Der Rückgabetyp ergibt sich weiter nur aus den Rückgaben der Funktion (`gibt … zurück`, REQ-SYN-07); `Die Funktion endet hier.` legt keinen Typ fest.
    * Die Anweisung ist keine Pflicht: Eine Funktion ohne sie endet wie bisher mit einer Rückgabe oder am Ende ihres Körpers.
    * Steht sie direkt im Funktionskörper (nicht in einem Block), wird der Rest des Körpers ignoriert wie der Text hinter dem festen Endpunkt des Hauptprogramms: weder geprüft noch kompiliert noch ausgeführt; eine Rückgabe dahinter bestimmt den Rückgabetyp nicht. Ignoriert wird bis zum schließenden `'` des Funktionskörpers; es dient hier nur dazu, das Ende des ignorierten Texts zu zeigen, und wird wie bei einem Block durch paarweises Zählen gefunden. Fehlt es, gilt der übliche Fehler für einen nicht geschlossenen Funktionskörper. In einem Block der Funktion gilt dasselbe wie bei `Das Programm endet hier.` in einem Block: Der Rest des Blocks wird ignoriert.
    * Sie gilt in Funktionen des Hauptprogramms und in Funktionen von Bibliotheken gleich.
  * Die beiden Anweisungen sind nicht austauschbar. `Das Programm endet hier.` in einem Funktionskörper (auch in einem Block der Funktion) ist ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Anweisung 'Das Programm endet hier.' darf nur außerhalb einer Funktion verwendet werden. Innerhalb einer Funktion lautet die Anweisung 'Die Funktion endet hier.'.` `Die Funktion endet hier.` außerhalb eines Funktionskörpers ist ebenfalls ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Die Anweisung 'Die Funktion endet hier.' darf nur innerhalb einer Funktion verwendet werden. Außerhalb einer Funktion lautet die Anweisung 'Das Programm endet hier.'.` Die Texte gelten auch für die Synonyme und nennen immer die Grundform der Anweisung (`Das Programm endet hier.` bzw. `Die Funktion endet hier.`). Beides sind nur Fehler des Kompilers; einen Laufzeitfehler dafür gibt es nicht. Der Kompiler endet mit dem Exit-Code `6` (Syntax und Grammatik, NFR-04). In ignoriertem Text (siehe oben) erscheint auch dieser Fehler nicht.
  * Endlosschleife: Steht beim Kompilieren deterministisch fest, dass eine Schleife nie verlassen wird, ist diese Schleife das Ende des Programms, und die Anweisungen hinter ihr sind nicht erreichbar (REQ-SEM-03). Die Anweisung `Das Programm endet hier.` muss trotzdem auf oberster Ebene des Hauptprogramms stehen; fehlt sie, erscheint der Fehler für den fehlenden Endpunkt (Beispiel 10).

---

## 5. Nicht-funktionale Anforderungen & Zielarchitektur
* NFR-01 (Zielarchitektur): Erzeugung nativer Binärdateien für x86-64 unter Linux über `AST $\rightarrow$ Zwischencode $\rightarrow$ eigener Codegenerator (x86-64-Maschinencode) $\rightarrow$ eigener Linker (ELF)`. Windows und MacOS werden vorerst nicht unterstützt.
  * Der Kompiler ist ein eigenständiges Produkt: Nach seiner Installation muss auf dem Gerät nichts weiter installiert werden. Das gilt auch für Minimalinstallationen von Linux (z. B. Alpine, Ubuntu, Arch oder Docker-Container), auf denen weder ein Linker noch ein anderer Kompiler vorhanden ist. Der fertige Kompiler ruft deshalb kein externes Werkzeug auf, auch nicht den System-Linker `ld`.
  * Der Kompiler übersetzt die Sprache ohne Zwischenschritt über eine andere Programmiersprache in ein ausführbares Programm.
  * Lizenz: Der Kompiler, die Laufzeitbibliothek und alle mitgelieferten Dateien werden unter der MIT-Lizenz veröffentlicht.
    * Bauen des Kompilers: Zum Bauen dürfen externe Werkzeuge unabhängig von ihrer Lizenz verwendet werden (z. B. der C++-Compiler, der Linker `ld`, CMake). Sie werden nur beim Bauen verwendet und nicht mit dem Kompiler mitgeliefert.
    * Fertiger Kompiler: Der fertige Kompiler verwendet nur Werkzeuge und Bibliotheken, die selbst unter der MIT-Lizenz veröffentlicht wurden. Das gilt für Programme, die er aufruft, ebenso wie für Code, der in ihn eingebunden oder mit ihm mitgeliefert wird. Eine Lizenz, die mit der MIT-Lizenz nur vereinbar ist (z. B. Apache-2.0, BSD), genügt nicht.
    * Eigene Umsetzung: Wird für den fertigen Kompiler eine Funktion benötigt, für die es nur Werkzeuge oder Bibliotheken unter einer anderen Lizenz gibt, wird diese Funktion im Projekt selbst umgesetzt.
    * LLVM und LLD (Apache-2.0 mit LLVM-Ausnahme) sowie GNU `ld` und `gold` (GPL) werden deshalb vom fertigen Kompiler nicht verwendet. Die Erzeugung des Maschinencodes für x86-64 und das Linken zu einer ausführbaren ELF-Datei sind Teil des Kompilers und werden im Projekt selbst umgesetzt.
    * Bestandteile des C++-Compilers, mit dem der Kompiler gebaut wird (C++-Standardbibliothek und Startcode), gehören zum Bauen und dürfen in den fertigen Kompiler gelinkt werden. Als C-Standardbibliothek des veröffentlichten Kompilers wird musl (MIT) statisch eingebunden; glibc (LGPL) wird nicht statisch eingebunden.
    * Erzeugte Programme enthalten keinen fremden Code; aus dem Kompiler entstehen für sie keine Lizenzpflichten.
  * Zum Bauen des Kompilers wird ein C++-Compiler mit C++20-Unterstützung benötigt.
  * Der Kompiler und die von ihm erzeugten Programme sind unabhängig von Systembibliotheken. Erzeugte Programme greifen auf keine C-Standardbibliothek zu, weder auf glibc noch auf musl; außer dem übersetzten Programmcode enthalten sie nur die Laufzeitbibliothek dieses Projekts. Der Kompiler selbst wird vollständig statisch gelinkt. Kompiler und erzeugte Programme laufen dadurch unabhängig davon, ob die Distribution glibc oder musl verwendet und auf welcher Distribution der Kompiler gebaut wurde.
  * Bibliotheken dürfen während der Kompilierung intern als einzelne Objektdateien vorgehalten werden. Diese Objektdateien werden nicht gespeichert: Legt der Kompiler Zwischendateien an, entfernt er sie vor seinem Ende wieder, auch bei einem Fehler (REQ-MOD-09).
  * Ein Installationsskript passt die Umgebungsvariablen so an, dass der Kompiler mit `deutsch …` aufgerufen werden kann. Es installiert auch die Master-Tabellen (REQ-SEM-03).
* NFR-02 (Fehlerdiagnose): Lexikalische, syntaktische und semantische Fehler liefern exakte Zeilen- und Spaltennummern. Zeilen und Spalten werden ab 1 gezählt, Spalten in Unicode-Codepoints; CRLF und LF gelten als ein Zeilenumbruch. Ein Tabulator zählt als eine Spalte.
* NFR-03 (Meldungen):
  * Format: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: <Text>` für Fehler, `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: <Text>` für Warnungen und `[HINWEIS]: <Datei>:<Zeile>:<Spalte>: <Text>` für Hinweise. Hinweise haben dieselbe Schwere wie Warnungen.
    * Das Format gilt für alle Meldungen des Kompilers. Nach dem Präfix steht immer ein Doppelpunkt.
    * Der Dateiname steht immer in der Meldung, auch wenn nur eine Datei übergeben wird. Ausnahmen: der Fehler bei gleichnamigen Bibliotheken (REQ-MOD-07), der keine einzelne Datei betrifft und alle betroffenen Dateinamen im Text nennt, und die Fehler bei den Master-Tabellen (REQ-SEM-03), die außerhalb des Quellcodes liegen.
    * Angaben wie „In der Zeile <Zeilennummer>“ oder „an der Position <Position>“ stehen nicht in den Texten dieser Spezifikation, da Zeile und Spalte vor dem Text stehen. Verweist ein Text auf eine andere Stelle als die der Meldung (z. B. Aufrufe in anderen Bibliotheken in REQ-SYN-08), bleibt diese Angabe im Text.
    * Meldungen ohne Stelle im Quelltext (z. B. falsche Codierung, fehlende Datei, mehrfach übergebenes Hauptprogramm, fehlender Endpunkt des Hauptprogramms; REQ-FILE-04, REQ-FILE-07, REQ-MOD-07, REQ-SEM-07) enthalten nur den Dateinamen statt Datei, Zeile und Spalte: `[FEHLER]: <Datei>: <Text>`, entsprechend `[WARNUNG]: <Datei>: <Text>`.
      * Bei einem mehrfach übergebenen Hauptprogramm steht als `<Datei>` sein absoluter Pfad (REQ-MOD-07).
      * Bei der Warnung zur Dateiendung (REQ-FILE-02) und beim falschen Dateityp (REQ-FILE-05) steht der Dateiname im Text statt davor.
      * Der Hinweis zu einer leeren Bibliothek (REQ-FILE-08) nennt die Stelle `1:1`.
    * Laufzeitfehler des erzeugten Programms (`[LAUFZEITFEHLER]:`, REQ-SEM-06), seine Warnungen zur Laufzeit (REQ-SYN-02, REQ-SYN-14) und die Hinweise bei Eingaben (REQ-SYN-18) sind keine Meldungen des Kompilers; für sie gilt dieses Format nicht.
  * Fehler und Warnungen werden auf stderr ausgegeben, Hinweise auf stdout.
  * Der Parser läuft vollständig durch und sammelt alle Fehler, Warnungen und Hinweise; erst danach werden sie ausgegeben. Liegen nur Warnungen und Hinweise vor, werden diese ausgegeben und die Kompilierung wird fortgesetzt. Das gilt auch für ein nicht existierendes Hauptprogramm (REQ-FILE-07).
  * Im Fehlerfall erscheint vor dem Programmende ein Text, der den Fehler genauer beschreibt; er richtet sich nach dem internen Fehlercode (NFR-04).
  * Die in dieser Spezifikation vorgegebenen Texte sind die Grundlage der Meldungen.
  * Sprache: Deutsch. Fachbegriffe, die in deutschsprachigen Fachkreisen im Alltag international verwendet werden, werden nicht eingedeutscht, alle anderen schon.
  * Alle Fehler, Warnungen und Hinweise werden mit ihrer Bedeutung in `Fehlermeldungen.md` dokumentiert.
  * Die Texte aller Fehler, Warnungen, Hinweise und Laufzeitfehler sind in `include/deutsch/diagnose/Fehlermeldungen.hpp` gespeichert, je Meldung als `#define MELDUNGSNAME "<Meldungstext>"`. Weicht eine Meldung vom Format ab, steht die Begründung dort als Kommentar.
* NFR-04 (Fehlercodes und Exit-Codes):
  * Interne Fehlercodes (Fehlerfamilien):

    | Code | Bedeutung |
    |---|---|
    | `0` | Funktion erfolgreich beendet |
    | `1` | Allgemeiner Kompilierfehler |
    | `100–199` | CLI- und Aufruffehler |
    | `200–299` | Dateifehler |
    | `300–399` | Bibliotheken |
    | `400–499` | Lexik und Formatierung |
    | `500–599` | Syntax und Grammatik |
    | `600–699` | Typen und Semantik |
    | `700–799` | Laufzeitfehler |

  * Die Fehlercodes der Testfunktionen sind die negierten Werte dieser Codes. Negative Codes und Codes über 255 gelten nur als Rückgabewerte von Funktionen, nicht als Exit-Codes.
  * Exit-Codes des Kompilers bzw. der erzeugten Programme:

    | Exit-Code | Bedeutung |
    |---|---|
    | `0` | Erfolgreich beendet |
    | `1` | Allgemeiner Kompilierfehler |
    | `2` | CLI- und Aufruffehler |
    | `3` | Dateifehler |
    | `4` | Bibliotheken |
    | `5` | Lexik und Formatierung |
    | `6` | Syntax und Grammatik |
    | `7` | Typen und Semantik |
    | `8` | Laufzeitfehler |
    | `9–63` | Reserviert für zukünftige Kompilerfehler |
    | `64–78` | Optionale Nutzung gemäß `sysexits.h` |
    | `79–125` | Reserviert für zukünftige Erweiterungen |
    | `126` | Befehl gefunden, aber nicht ausführbar |
    | `127` | Befehl nicht gefunden |
    | `128–192` | Reserviert für Signalkonventionen bzw. Erweiterungen |
    | `193–255` | Reserviert |

  * Die Fehlercodes werden als `#define FEHLERCODENAME <Fehlercode>` in der Header-Datei `include/deutsch/diagnose/Fehlercodes.hpp` geführt (die negativen Codes für die Tests in einer Header-Datei im Ordner `tests`). Die Fehlercodes, die das erzeugte Programm benötigt, fügt der Kompiler fest in das erzeugte Programm ein.
  * Stammen die gesammelten Fehler aus mehreren Familien, endet der Kompiler mit dem Exit-Code `1` (Allgemeiner Kompilierfehler).
  * Stammen sie aus derselben Familie, endet der Kompiler mit dem Exit-Code dieser Familie aus der Tabelle, z. B. `2` bei mehreren CLI- und Aufruffehlern.
  * Alle internen Codes einer Familie werden auf den Exit-Code ihrer Familie abgebildet (z. B. `100–199` $\rightarrow$ `2`, `200–299` $\rightarrow$ `3`, … `700–799` $\rightarrow$ `8`). Die internen Codes bestimmen den Meldungstext (NFR-03); die Meldungen sind verpflichtend.

---

## 6. Beispielphrasen mit deren Äquivalent in klassischen Programmiersprachen:

Jedes Hauptprogramm endet mit der Anweisung `Das Programm endet hier.` auf oberster Ebene (REQ-SEM-07); in den Äquivalenten entspricht ihr das Ende von `main` bzw. des Skripts. In den Beispielen 24 und 25 steht sie in beiden Dateien, da jede der beiden als Hauptprogramm übergeben werden kann.

### Beispiel 1
```text
Flurina heißt "Flurina".
Flurina gibt ihren Namen aus.
Das Programm endet hier.
```

```python
Flurina: str = "Flurina"
print(Flurina)
```

```cpp
#include <iostream>
#include <string>

int main() {
    std::string Flurina = "Flurina";
    std::cout << Flurina << std::endl;
    return 0;
}
```

### Beispiel 2
> `heißt` weist immer einen Text zu (REQ-SYN-01). Da `Flurina` nicht in Anführungszeichen steht, ist die Variable gemeint: `Paul` erhält ihren Wert als String `"55"`. Bei der Umwandlung der Zahl in einen Text gibt der Kompiler die Warnung `[WARNUNG]: <Datei>:2:<Spalte>: Die Zahl '55' wird bei „heißt“ in einen Text umgewandelt.` aus. Das Wertnomen `Namen` passt zum Typ `str`, die Ausgabe braucht daher keine weitere Umwandlung (REQ-SYN-10).

```text
Flurina ist 55.
Paul heißt Flurina.
Paul sagt seinen Namen.
Das Programm endet hier.
```

```python
Flurina: int = 55
Paul: str = str(Flurina)
print(Paul)
```

```cpp
#include <iostream>
#include <string>

int main() {
    int Flurina = 55;
    std::string Paul = std::to_string(Flurina);
    std::cout << Paul << std::endl;
    return 0;
}
```

### Beispiel 3
```text
Paul heißt "Paul".
Paul ruft/schreit/brüllt/etc seinen Namen.
Das Programm endet hier.
```

```python
Paul: str = "Paul"
print(Paul.upper())
```

```cpp
#include <iostream>
#include <string>
#include <cctype>

int main() {
    std::string Paul = "Paul";

    for (char &c : Paul) {
        c = std::toupper(static_cast<unsigned char>(c));
    }

    std::cout << Paul << std::endl;

    return 0;
}
```

### Beispiel 4
> `tuscheln` und `leise sprechen` sind in `Synonyme.md` aufgenommen.

```text
Paul heißt "Paul".
Paul flüstert/tuscheln/leise sprechen/etc seinen Namen.
Das Programm endet hier.
```

```python
Paul: str = "Paul"
print(Paul.lower())
```

```cpp
#include <iostream>
#include <string>
#include <cctype>

int main() {
    std::string Paul = "Paul";

    for (char &c : Paul) {
        c = std::tolower(static_cast<unsigned char>(c));
    }

    std::cout << Paul << std::endl;

    return 0;
}
```

### Beispiel 5
```text
Flurina ist 20.
Flurina sagt ihren Alter/Größe/Wert.
Das Programm endet hier.
```

```python
Flurina: int = 20
print(Flurina)
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    std::cout << Flurina << std::endl;
    return 0;
}
```

### Beispiel 6
> Ableitbar über die Inversionsregel in Abschnitt 3.2 (Pronomen als Subjekt der Aktion, REQ-LEX-02).

```text
Flurina ist 20.
Wenn Flurina größer/älter/schwerer als 25 ist, gibt er ihren Wert/Alter/Größe/Gewicht aus.
Das Programm endet hier.
```

```python
Flurina: int = 20
if Flurina > 25:
    print(Flurina)
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    if (Flurina > 25) {
        std::cout << Flurina << std::endl;
    }
    return 0;
}
```

### Beispiel 7
> `dies` bezeichnet das, was der Satz ausgibt, hier das Alter (REQ-SEM-04).

```text
Flurina ist -8.
Flurina sagt sein Alter/Gewicht/Größe/etc, wenn dies kleiner als 0 ist.
Das Programm endet hier.
```

```python
Flurina: int = -8
if Flurina < 0:
    print(Flurina)
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    if (Flurina < 0) {
        std::cout << Flurina << std::endl;
    }
    return 0;
}
```

### Beispiel 8
> do-while-Schleife, da `solange` nach der Aktion steht (REQ-SEM-02); die Äquivalente sind als do-while-Schleife geschrieben.

```text
Flurina ist -8.
Flurina sagt ihren Wert/ihr Alter/etc solange, bis Flurina 6 ist.
Das Programm endet hier.
```

```python
Flurina: int = -8
while True:
    print(Flurina)
    Flurina += 1
    if not Flurina <= 6:
        break
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    do {
        std::cout << Flurina << std::endl;
        Flurina += 1;
    } while (Flurina <= 6);
    return 0;
}
```

### Beispiel 9
> while-Schleife, da `Solange` vor dem Block steht (REQ-SEM-02). `Auto` ist wegen der Einheit `km` ein `double` (`100,0`; REQ-SYN-17). `Emma` bleibt ein `int`: Der Betrag `2 km` (`2,0`) wird in den Typ von `Emma` umgewandelt, mit Warnung beim Kompilieren (REQ-SYN-16, REQ-SYN-02).

```text
Flurina ist -8.
Emma hat den Wert 0.
Das Auto hat 100 km Reichweite.
Solange, bis Flurina 6 ist, "Flurina sagt ihren Wert/ihr Alter. Das Auto befördert Emma um 2 km und verliert dabei immer 2 km Reichweite.".
Das Programm endet hier.
```

```python
Flurina: int = -8
Emma: int = 0
Auto: float = 100.0 # 100 km: double (REQ-SYN-17)
while Flurina <= 6:
    print(Flurina)
    Emma += 2 # 2 km (2,0) in den Typ von Emma (int) umgewandelt
    Auto -= 2.0
    Flurina += 1
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    int Emma = 0;
    double Auto = 100.0; // 100 km: double (REQ-SYN-17)
    while (Flurina <= 6) {
        std::cout << Flurina << std::endl;
        Emma += 2; // 2 km (2,0) in den Typ von Emma (int) umgewandelt
        Auto -= 2.0;
        Flurina += 1;
    }
    return 0;
}
```

### Beispiel 10
> do-while-Schleife ohne automatische Schrittweite (kein `bis`/`als`): gewollte Endlosschleife; laut REQ-SEM-02 wird eine Warnung ausgegeben. Die Schleife ist das Ende des Programms; `Das Programm endet hier.` steht trotzdem da, sonst fehlt der feste Endpunkt (REQ-SEM-07). Die Äquivalente sind als do-while-Schleife geschrieben.

```text
Flurina ist -8.
Flurina sagt ihren Wert/ihr Alter/etc solange, Flurina kleiner 6 ist.
Das Programm endet hier.
```

```python
Flurina: int = -8
while True:
    print(Flurina)
    if not Flurina < 6:
        break
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    do {
        std::cout << Flurina << std::endl;
    } while (Flurina < 6);
    return 0;
}
```

### Beispiel 11
> Text außerhalb von Platzhaltern wird unverändert ausgegeben, auch die Zahl `45`; gerechnet wird nur in spitzen oder eckigen Klammern (REQ-SEM-01).

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Wie alt/schwer/etc sind wir zusammen?".
Flurina antwortet: "Wir sind zusammen 45.".
Das Programm endet hier.
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie alt sind wir zusammen?")
print(f"Wir sind zusammen 45.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie alt sind wir zusammen?" << std::endl;
    std::cout << "Wir sind zusammen 45." << std::endl;
    return 0;
}
```

### Beispiel 12
> Wie Beispiel 11.

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Wie viel älter/schwerer/etc bin ich als du?".
Flurina antwortet: "Du bist um 5 Jahre/kilo/etc als du.".
Das Programm endet hier.
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie viel älter/schwerer/etc bin ich als du?")
print(f"Du bist um 5 Jahre/kilo/etc als du.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie viel älter/schwerer/etc bin ich als du?" << std::endl;
    std::cout << "Du bist um 5 Jahre/kilo/etc als du." << std::endl;
    return 0;
}
```

### Beispiel 13
> `rechnet es aus und merkt sich das Ergebnis` speichert `Gelgia - Flurina` (Fragewort `älter`, `Synonyme.md`, Abschnitt 9) in `Flurina`; der Platzhalter `<Flurina>` gibt diesen Wert aus (REQ-SEM-01). Ohne `und merkt sich das Ergebnis` würde zwar gerechnet, das Ergebnis aber verworfen: `Flurina` bliebe unverändert `20`.

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Wie viel älter/schwerer/etc bin ich als du?".
Flurina rechnet es aus/berechnet es/etc und merkt sich das Ergebnis, und Flurina antwortet: "Du bist um <Flurina> Jahre/kilo/etc als du.".
Das Programm endet hier.
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie viel älter/schwerer/etc bin ich als du?")
Flurina = Gelgia - Flurina
print(f"Du bist um {Flurina} Jahre/kilo/etc als du.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie viel älter/schwerer/etc bin ich als du?" << std::endl;
    Flurina = Gelgia - Flurina;
    std::cout << "Du bist um " << Flurina << " Jahre/kilo/etc als du." << std::endl;
    return 0;
}
```

### Beispiel 14
> `<Gelgia durch Flurina>` wird zur Laufzeit berechnet (REQ-SEM-01); `1,25` wird mit Dezimalkomma ausgegeben (REQ-SYN-18). Bei Division durch 0 endet das Programm mit dem Exit-Code `8` und der Meldung `[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen.` auf stderr (REQ-SEM-06). Die Frage enthält die Fragewörter `Faktor` (Quotient) und `älter` (Differenz); ausgeführt wird die Rechnung im Platzhalter. Ohne Rechnung im Platzhalter (z. B. mit `rechnet es aus`) gälte ebenfalls der Quotient, da Division Vorrang vor Subtraktion hat (REQ-SEM-01).

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Um welchen Faktor bin ich älter/schwerer/etc als du?".

Flurina antwortet: "Du bist um den Faktor <Gelgia durch Flurina> älter/schwerer/etc als ich.".
Das Programm endet hier.
```

```python
import sys

Flurina: int = 20
Gelgia: int = 25
print(f"Um welchen Faktor bin ich älter/schwerer/etc als du?")

if Flurina != 0:
    print(f"Du bist um den Faktor {str(Gelgia / Flurina).replace('.', ',')} älter/schwerer/etc als ich.")
else:
    print("[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen.", file=sys.stderr)
    sys.exit(8)
```

```cpp
#include <iostream>
#include <string>
#include <format>
#include <algorithm>

std::string Kommazahl(double Wert) {
    // kürzeste exakte Darstellung mit Dezimalkomma (REQ-SYN-18)
    std::string Text = std::format("{}", Wert);
    std::replace(Text.begin(), Text.end(), '.', ',');
    if (Text.find(',') == std::string::npos) {
        Text += ",0";
    }
    return Text;
}

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Um welchen Faktor bin ich älter/schwerer/etc als du?" << std::endl;

    if(Flurina != 0) {
        std::cout << "Du bist um den Faktor " << Kommazahl(Gelgia / (Flurina * 1.0)) << " älter/schwerer/etc als ich." << std::endl;
    }
    else {
        std::cerr << "[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen." << std::endl;
        return 8;
    }
    return 0;
}
```

### Beispiel 15
> Ohne `zusammen` angepasst; `multipliziert Flurina und Gelgia` ist gültig. `berechnet das Produkt` verlangt `von` (REQ-SYN-14).

```text
Flurina ist 20.
Gelgia ist 25.
Emma berechnet das Produkt von/multipliziert Flurina und Gelgia, und sagt das Ergebnis.
Das Programm endet hier.
```

```python
Flurina: int = 20
Gelgia: int = 25
Emma: int = Flurina * Gelgia
print(Emma)
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    int Emma = Flurina * Gelgia;
    std::cout << Emma << std::endl;
    return 0;
}
```

### Beispiel 16
> Wie Beispiel 15.

```text
Flurina ist 20.
Gelgia ist 25.
Emma berechnet das Produkt von/multipliziert Flurina und Gelgia. Emma sagt ihren Wert/Größe/Alter/etc.
Das Programm endet hier.
```

```python
Flurina: int = 20
Gelgia: int = 25
Emma: int = Flurina * Gelgia
print(Emma)
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    int Emma = Flurina * Gelgia;
    std::cout << Emma << std::endl;
    return 0;
}
```

### Beispiel 17
> Die Eingabe ist die erste Zuweisung, und `Flurina` wird danach kein Typ zugewiesen: Typ `double` (REQ-SYN-18). Es wird genau eine Zeile gelesen; leere Eingabe und Dateiende (EOF) ergeben `0,0`, bei leerer Eingabe (nur Enter) mit dem Hinweis `[HINWEIS]: Die Eingabe ist leer.`, bei Dateiende mit dem Hinweis `[HINWEIS]: Die Eingabe ist leer.` (Tastatur oder Pipe) bzw. `[HINWEIS]: Die Datei <Dateiname> ist leer.` (Eingabe aus einer Datei; REQ-SYN-18; `<Dateiname>` ist der Name der Datei ohne Pfad, den die Äquivalente unter Linux über `/proc/self/fd/0` ermitteln; ist er nicht ermittelbar oder wurde die Datei inzwischen gelöscht: `[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden.`), ein Text wird mit einem Hinweis (`[HINWEIS]:`) in die UTF-8-Byte-Summe umgewandelt (REQ-SYN-02). Text des Hinweises: `[HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die Zahl <Wert> umgewandelt.`; `<Wert>` ist eine Gleitkommazahl und wird mit Dezimalkomma ausgegeben (REQ-SYN-18). Für die Zahl-Erkennung zählt führender und nachstehender Leerraum (Leerzeichen und Tabulatoren) nicht mit; eine Eingabe nur aus Leerzeichen und Tabulatoren ergibt `0,0`, mit dem Hinweis `[HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die Zahl 0,0 umgewandelt.` Als Zahl gilt ein gültiges Zahl-Literal (`12,5`, `-3`), auch mit `e` oder `E` (`1e5`, `1,5e3`, `1e-5`, `1e+5`) und mit führendem `+` (`+5` gilt ohne Hinweis als `5`); jede andere Eingabe (`e5`, `5e`, `5.5`, `1s4`) ist ein Text; in seiner UTF-8-Byte-Summe zählt alles mit, was eingegeben wurde, auch der Leerraum (` e5 ` $\rightarrow$ `218,0`), und im Hinweis steht die Eingabe mit dem Leerraum (REQ-SYN-18). Liegt die eingegebene Zahl außerhalb des Wertebereichs, endet das Programm mit einem Laufzeitfehler (Exit-Code `7`, Meldung auf stderr; REQ-SYN-01, REQ-SEM-06); die Äquivalente prüfen dafür die Grenze ihres eigenen `float` bzw. `double`.

```text
Flurina fragt nach einer Zahl/einem Alter/einem Gewicht/etc.
Das Programm endet hier.
```

```python
import math
import os
import re
import stat
import sys

Dateiende: bool = False
try:
    Eingabe: str = input()
except EOFError:
    Eingabe = "" # Dateiende wie leere Eingabe
    Dateiende = True
    if stat.S_ISREG(os.fstat(0).st_mode): # Eingabe aus einer Datei
        try:
            if os.fstat(0).st_nlink == 0: # Datei inzwischen gelöscht: wie nicht ermittelbar
                raise OSError
            Dateiname: str = os.path.basename(os.readlink("/proc/self/fd/0")) # Dateiname ohne Pfad (unter Linux)
            print(f"[HINWEIS]: Die Datei {Dateiname} ist leer.")
        except OSError: # Name nicht ermittelbar
            print("[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden.")
    else: # Tastatur oder Pipe
        print("[HINWEIS]: Die Eingabe ist leer.")
Zahl: str = Eingabe.strip(" \t") # für die Zahl-Erkennung zählt führender und nachstehender Leerraum nicht mit
if Eingabe == "": # leere Eingabe (nur Enter) oder Dateiende
    Flurina: float = 0.0
    if not Dateiende: # nur Enter: Hinweis sofort
        print("[HINWEIS]: Die Eingabe ist leer.")
elif Zahl == "": # Eingabe nur aus Leerzeichen und Tabulatoren
    Flurina = 0.0
    print(f'[HINWEIS]: Die Eingabe "{Eingabe}" ist keine Zahl und wird in die Zahl 0,0 umgewandelt.')
elif re.fullmatch(r"[+-]?[0-9]+(,[0-9]+)?([eE][+-]?[0-9]+)?", Zahl): # Zahl-Literal, auch mit e/E und führendem + (REQ-SYN-18)
    Flurina = float(Zahl.replace(",", "."))
    if math.isinf(Flurina): # im Äquivalent: Grenze von float statt binary256
        print(f"[LAUFZEITFEHLER]: Die Zahl '{Zahl}' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Gleitkommazahlen geht von '-1,61 × 10^{{78913}}' bis '+1,61 × 10^{{78913}}'.", file=sys.stderr)
        sys.exit(7)
else:
    Flurina = float(sum(Eingabe.encode("utf-8"))) # alles Eingegebene zählt mit, auch der Leerraum
    print(f'[HINWEIS]: Die Eingabe "{Eingabe}" ist keine Zahl und wird in die Zahl {str(Flurina).replace(".", ",")} umgewandelt.')
```

```cpp
#include <iostream>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>

// Hinweis bei Dateiende (REQ-SYN-18)
static void hinweis_dateiende() {
    struct stat Zustand;
    if (fstat(0, &Zustand) != 0 || !S_ISREG(Zustand.st_mode)) { // Tastatur oder Pipe
        std::cout << "[HINWEIS]: Die Eingabe ist leer." << std::endl;
        return;
    }
    // Eingabe aus einer Datei: Dateiname ohne Pfad (unter Linux)
    char Pfad[4096];
    ssize_t Laenge = readlink("/proc/self/fd/0", Pfad, sizeof(Pfad));
    if (Zustand.st_nlink == 0 || Laenge <= 0 || static_cast<std::size_t>(Laenge) >= sizeof(Pfad)) { // Name nicht ermittelbar oder Datei inzwischen gelöscht
        std::cout << "[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden." << std::endl;
        return;
    }
    std::string Dateiname(Pfad, static_cast<std::size_t>(Laenge));
    Dateiname = Dateiname.substr(Dateiname.find_last_of('/') + 1);
    std::cout << "[HINWEIS]: Die Datei " << Dateiname << " ist leer." << std::endl;
}

// Ziffernfolge ab Position i; liefert die Anzahl der Ziffern
static std::size_t ziffern(const std::string& Text, std::size_t& i) {
    std::size_t Anzahl = 0;
    for (; i < Text.size() && Text[i] >= '0' && Text[i] <= '9'; ++i) ++Anzahl;
    return Anzahl;
}

// Zahl-Literal, auch mit e/E und führendem + (REQ-SYN-18): [+|-] Ziffern [, Ziffern] [ e|E [+|-] Ziffern ]
static bool ist_zahl(const std::string& Text) {
    std::size_t i = (!Text.empty() && (Text[0] == '-' || Text[0] == '+')) ? 1 : 0;
    if (ziffern(Text, i) == 0) return false;
    if (i < Text.size() && Text[i] == ',') {
        ++i;
        if (ziffern(Text, i) == 0) return false;
    }
    if (i < Text.size() && (Text[i] == 'e' || Text[i] == 'E')) {
        ++i;
        if (i < Text.size() && (Text[i] == '-' || Text[i] == '+')) ++i;
        if (ziffern(Text, i) == 0) return false;
    }
    return i == Text.size();
}

int main() {
    std::string Eingabe;
    bool Dateiende = false;
    if (!std::getline(std::cin, Eingabe)) { // bei Dateiende bleibt Eingabe leer
        Dateiende = true;
        hinweis_dateiende();
    }
    double Flurina = 0.0;

    // für die Zahl-Erkennung zählt führender und nachstehender Leerraum nicht mit
    std::size_t Anfang = Eingabe.find_first_not_of(" \t");
    std::size_t Ende = Eingabe.find_last_not_of(" \t");
    std::string Zahl = (Anfang == std::string::npos) ? "" : Eingabe.substr(Anfang, Ende - Anfang + 1);
    if (Eingabe.empty()) { // leere Eingabe (nur Enter) oder Dateiende: 0,0
        if (!Dateiende) { // nur Enter: Hinweis sofort
            std::cout << "[HINWEIS]: Die Eingabe ist leer." << std::endl;
        }
    } else if (Zahl.empty()) { // Eingabe nur aus Leerzeichen und Tabulatoren: 0,0
        std::cout << "[HINWEIS]: Die Eingabe \"" << Eingabe << "\" ist keine Zahl und wird in die Zahl 0,0 umgewandelt." << std::endl;
    } else if (ist_zahl(Zahl)) {
        std::string Punkt = Zahl;
        std::replace(Punkt.begin(), Punkt.end(), ',', '.');
        Flurina = std::strtod(Punkt.c_str(), nullptr);
        if (std::isinf(Flurina)) { // im Äquivalent: Grenze von double statt binary256
            std::cerr << "[LAUFZEITFEHLER]: Die Zahl '" << Zahl << "' liegt außerhalb des gültigen Wertebereichs. Der Wertebereich für 256-Bit-Gleitkommazahlen geht von '-1,61 × 10^{78913}' bis '+1,61 × 10^{78913}'." << std::endl;
            return 7;
        }
    } else {
        unsigned long long Summe = 0;
        for (unsigned char c : Eingabe) { // alles Eingegebene zählt mit, auch der Leerraum
            Summe += c;
        }
        Flurina = static_cast<double>(Summe);
        // Summe ist ganzzahlig: kürzeste Darstellung mit Dezimalkomma ist "<Summe>,0"
        std::cout << "[HINWEIS]: Die Eingabe \"" << Eingabe << "\" ist keine Zahl und wird in die Zahl " << Summe << ",0 umgewandelt." << std::endl;
    }
    return 0;
}
```

### Beispiel 18
> Wert-Eingabe ohne spätere Typzuweisung: Typ `str` (REQ-SYN-18). Es wird genau eine Zeile gelesen; leere Eingabe und Dateiende (EOF) ergeben den leeren String `""` (Länge 0). Bei Dateiende gibt das Programm zusätzlich den Hinweis `[HINWEIS]: Die Eingabe ist leer.` (Tastatur oder Pipe) bzw. `[HINWEIS]: Die Datei <Dateiname> ist leer.` (Eingabe aus einer Datei) aus (REQ-SYN-18). `<Dateiname>` ist der Name der Datei ohne Pfad; die Äquivalente ermitteln ihn unter Linux über `/proc/self/fd/0`. Ist er nicht ermittelbar oder wurde die Datei inzwischen gelöscht: `[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden.`

```text
Flurina fragt nach einer Eingabe/einem Namen/etc.
Das Programm endet hier.
```

```python
import os
import stat

try:
    Flurina: str = input()
except EOFError:
    Flurina = "" # Dateiende wie leere Eingabe
    if stat.S_ISREG(os.fstat(0).st_mode): # Eingabe aus einer Datei
        try:
            if os.fstat(0).st_nlink == 0: # Datei inzwischen gelöscht: wie nicht ermittelbar
                raise OSError
            Dateiname: str = os.path.basename(os.readlink("/proc/self/fd/0")) # Dateiname ohne Pfad (unter Linux)
            print(f"[HINWEIS]: Die Datei {Dateiname} ist leer.")
        except OSError: # Name nicht ermittelbar
            print("[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden.")
    else: # Tastatur oder Pipe
        print("[HINWEIS]: Die Eingabe ist leer.")
```

```cpp
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

// Hinweis bei Dateiende (REQ-SYN-18)
static void hinweis_dateiende() {
    struct stat Zustand;
    if (fstat(0, &Zustand) != 0 || !S_ISREG(Zustand.st_mode)) { // Tastatur oder Pipe
        std::cout << "[HINWEIS]: Die Eingabe ist leer." << std::endl;
        return;
    }
    // Eingabe aus einer Datei: Dateiname ohne Pfad (unter Linux)
    char Pfad[4096];
    ssize_t Laenge = readlink("/proc/self/fd/0", Pfad, sizeof(Pfad));
    if (Zustand.st_nlink == 0 || Laenge <= 0 || static_cast<std::size_t>(Laenge) >= sizeof(Pfad)) { // Name nicht ermittelbar oder Datei inzwischen gelöscht
        std::cout << "[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden." << std::endl;
        return;
    }
    std::string Dateiname(Pfad, static_cast<std::size_t>(Laenge));
    Dateiname = Dateiname.substr(Dateiname.find_last_of('/') + 1);
    std::cout << "[HINWEIS]: Die Datei " << Dateiname << " ist leer." << std::endl;
}

int main() {
    std::string Flurina;
    if (!std::getline(std::cin, Flurina)) { // Dateiende
        hinweis_dateiende();
    }
    return 0;
}
```

### Beispiel 19
> Wie Beispiel 18; auch die Eingabeaufforderung endet mit einem Zeilenumbruch (REQ-SYN-18). Bei Dateiende bleibt `Flurina` in C++ leer und wird wie eine leere Eingabe behandelt.

```text
Flurina fragt nach einer Eingabe/einem Namen/etc: "Kannst du mir bitte etwas sagen?".
Das Programm endet hier.
```

```python
import os
import stat

try:
    print("Kannst du mir bitte etwas sagen?")
    Flurina: str = input()
except EOFError:
    Flurina = "" # Dateiende wie leere Eingabe
    if stat.S_ISREG(os.fstat(0).st_mode): # Eingabe aus einer Datei
        try:
            if os.fstat(0).st_nlink == 0: # Datei inzwischen gelöscht: wie nicht ermittelbar
                raise OSError
            Dateiname: str = os.path.basename(os.readlink("/proc/self/fd/0")) # Dateiname ohne Pfad (unter Linux)
            print(f"[HINWEIS]: Die Datei {Dateiname} ist leer.")
        except OSError: # Name nicht ermittelbar
            print("[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden.")
    else: # Tastatur oder Pipe
        print("[HINWEIS]: Die Eingabe ist leer.")
```

```cpp
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

// Hinweis bei Dateiende (REQ-SYN-18)
static void hinweis_dateiende() {
    struct stat Zustand;
    if (fstat(0, &Zustand) != 0 || !S_ISREG(Zustand.st_mode)) { // Tastatur oder Pipe
        std::cout << "[HINWEIS]: Die Eingabe ist leer." << std::endl;
        return;
    }
    // Eingabe aus einer Datei: Dateiname ohne Pfad (unter Linux)
    char Pfad[4096];
    ssize_t Laenge = readlink("/proc/self/fd/0", Pfad, sizeof(Pfad));
    if (Zustand.st_nlink == 0 || Laenge <= 0 || static_cast<std::size_t>(Laenge) >= sizeof(Pfad)) { // Name nicht ermittelbar oder Datei inzwischen gelöscht
        std::cout << "[HINWEIS]: Die Datei '<Dateiname>' kann nicht ermittelt werden." << std::endl;
        return;
    }
    std::string Dateiname(Pfad, static_cast<std::size_t>(Laenge));
    Dateiname = Dateiname.substr(Dateiname.find_last_of('/') + 1);
    std::cout << "[HINWEIS]: Die Datei " << Dateiname << " ist leer." << std::endl;
}

int main() {
    std::string Flurina;
    std::cout << "Kannst du mir bitte etwas sagen?" << std::endl;
    if (!std::getline(std::cin, Flurina)) { // Dateiende
        hinweis_dateiende();
    }

    return 0;
}
```

### Beispiel 20
```text
Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.
Flurina ist 22.
Das Programm endet hier.
```

```python
if __name__ == "__main__":
    Flurina: int = 22
```

### Beispiel 21
> Unbenannte Parameter heißen `A`, `B`, … (REQ-SYN-07). Das öffnende `'` steht in derselben Zeile wie `merkt sich folgende Schritte:`, und die Sätze des Funktionskörpers stehen je in einer eigenen Zeile (REQ-LEX-02a); das gilt auch für die Beispiele 22–25. Die Parameter sind als `Zahlen` deklariert und erhalten im Funktionskörper keine Zuweisung: Typ `double` (REQ-SYN-01, REQ-SYN-07), ebenso in den Beispielen 22–25.

```text
Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen.
Flurina zählt diese zwei Zahlen zusammen.
Flurina gibt das Ergebnis zurück.'.

Flurina werden die Zahlen 2 und 3 gegeben/übergeben.
Das Programm endet hier.
```

```python
def Flurina(A: float, B: float) -> float:
    Ergebnis: float = A + B
    return Ergebnis

Flurina(2, 3)
```

```cpp
#include <iostream>

double Flurina(double A, double B) {
    double Ergebnis = A + B;
    return Ergebnis;
}

int main() {
    Flurina(2, 3);
    return 0;
}
```

### Beispiel 22
```text
Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina zählt diese zwei Zahlen zusammen.
Flurina gibt das Ergebnis zurück.'.

Flurina werden die Zahlen 2 und 3 gegeben/übergeben.
Das Programm endet hier.
```

```python
def Flurina(Emma: float, Gelgia: float) -> float:
    Ergebnis: float = Emma + Gelgia
    return Ergebnis

Flurina(2, 3)
```

```cpp
#include <iostream>

double Flurina(double Emma, double Gelgia) {
    double Ergebnis = Emma + Gelgia;
    return Ergebnis;
}

int main() {
    Flurina(2, 3);
    return 0;
}
```

### Beispiel 23
```text
Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina multipliziert diese zwei Zahlen.
Flurina gibt das Produkt zurück.'.

Flurina werden die Zahlen 2 und 3 gegeben/übergeben.
Das Programm endet hier.
```

```python
def Flurina(Emma: float, Gelgia: float) -> float:
    return Emma * Gelgia

Flurina(2, 3)
```

```cpp
#include <iostream>

double Flurina(double Emma, double Gelgia) {
    return Emma * Gelgia;
}

int main() {
    Flurina(2, 3);
    return 0;
}
```

### Beispiel 24
> Nur der Top-Level-Code des Hauptprogramms wird ausgeführt (REQ-MOD-08): bei `deutsch Hauptprogramm.deu Multiplikation.deu` nur `Emma übergibt …`, bei `deutsch Multiplikation.deu Hauptprogramm.deu` nur `Paul übergibt …`. Funktionen der eigenen Datei werden unqualifiziert aufgerufen (REQ-MOD-05); im Python-Äquivalent von `Multiplikation.py` daher `Flurina(2, 3)`.

Bibliothek `Multiplikation`:

`Multiplikation.deu`:
```text
Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina multipliziert diese zwei Zahlen.
Flurina gibt das Produkt zurück.'.
Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Flurina zurückgibt.
Das Programm endet hier.
```

`Multiplikation.py`:
```python
def Flurina(Emma: float, Gelgia: float) -> float:
    return Emma * Gelgia

if __name__ == "__main__":
    Paul: float = Flurina(2, 3)
```

`Hauptprogramm.deu`:
```text
Das Modul Multiplikation wird eingebunden/aufgerufen.
Emma übergibt Multiplikation.Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Multiplikation.Flurina zurückgibt.
Das Programm endet hier.
```

`main.py`:
```python
import Multiplikation

if __name__ == "__main__":
    Emma: float = Multiplikation.Flurina(2, 3)
```


### Beispiel 25
> Im Hauptprogramm voll qualifiziert `Multiplikation.Flurina`, in der Bibliothek unqualifiziert `Flurina` (REQ-MOD-05).

Bibliothek `Multiplikation`:

`Multiplikation.deu`:
```text
Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina multipliziert diese zwei Zahlen.
Flurina gibt das Produkt zurück.'.

Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.
Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Flurina zurückgibt.
Das Programm endet hier.
```

`Multiplikation.py`:
```python
def Flurina(Emma: float, Gelgia: float) -> float:
    return Emma * Gelgia

if __name__ == "__main__":
    Paul: float = Flurina(2, 3)
```

`Hauptprogramm.deu`:
```text
Das Modul Multiplikation wird eingebunden/aufgerufen.
Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.
Emma übergibt Multiplikation.Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Multiplikation.Flurina zurückgibt.
Das Programm endet hier.
```

`main.py`:
```python
import Multiplikation

if __name__ == "__main__":
    Emma: float = Multiplikation.Flurina(2, 3)
```

### Beispiel 26
> Dateinamen stehen mit oder ohne Pfad ohne Anführungszeichen (REQ-LEX-05). `Emma.txt` liegt im Ordner des erzeugten Programms (REQ-SYN-06); die Äquivalente zeigen den Fall, dass das Programm aus diesem Ordner gestartet wird. Existiert `Emma.txt` nicht, wird die Datei angelegt. Bei Dateifehlern zur Laufzeit endet das Programm mit dem Exit-Code `3` (REQ-SEM-06); die Meldung beginnt mit `[LAUFZEITFEHLER]:` und erscheint auf stderr, im Python-Äquivalent daher `file=sys.stderr`. Texte: REQ-SYN-06. Fehlt die Datei beim Lesen, wird sie nicht angelegt; das Programm endet mit `[LAUFZEITFEHLER]: Die Datei Emma.txt ist nicht vorhanden.`.

```text
Emma.txt notiert sich: "Ich muss morgen Eier einkaufen gehen.".
Emma.txt wird mit: "Ich muss morgen Milch einkaufen gehen." überschrieben.
Emma.txt schreibt sich auf: "Morgen muss ich Fleisch kaufen.".
Flurina liest Emma.txt und merkt sich was drinnen steht.
Das Programm endet hier.
```

```python
import sys


def schreibfehler(fehler):
    if isinstance(fehler, PermissionError):
        print("[LAUFZEITFEHLER]: In die Datei Emma.txt kann durch fehlende Schreibrechte nicht geschrieben werden.", file=sys.stderr)
    else:
        print("[LAUFZEITFEHLER]: Die Datei Emma.txt konnte nicht angelegt werden.", file=sys.stderr)
    sys.exit(3)


try:
    with open("Emma.txt", "a", encoding="utf-8") as Emma:
        Emma.write("Ich muss morgen Eier einkaufen gehen.\n")
except OSError as fehler:
    schreibfehler(fehler)

try:
    with open("Emma.txt", "w", encoding="utf-8") as Emma:
        Emma.write("Ich muss morgen Milch einkaufen gehen.\n")
except OSError as fehler:
    schreibfehler(fehler)

try:
    with open("Emma.txt", "a", encoding="utf-8") as Emma:
        Emma.write("Morgen muss ich Fleisch kaufen.\n")
except OSError as fehler:
    schreibfehler(fehler)

try:
    with open("Emma.txt", "r", encoding="utf-8") as Emma:
        Flurina = Emma.read()
except PermissionError:
    print("[LAUFZEITFEHLER]: Die Datei Emma.txt kann durch fehlende Leserechte nicht gelesen werden.", file=sys.stderr)
    sys.exit(3)
except UnicodeDecodeError:
    print("[LAUFZEITFEHLER]: Die Datei Emma.txt ist nicht in UTF-8 codiert.", file=sys.stderr)
    sys.exit(3)
except FileNotFoundError:
    print("[LAUFZEITFEHLER]: Die Datei Emma.txt ist nicht vorhanden.", file=sys.stderr)
    sys.exit(3)
```

```cpp
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

static int schreibfehler() {
    if (!std::filesystem::exists("Emma.txt"))
        std::cerr << "[LAUFZEITFEHLER]: Die Datei Emma.txt konnte nicht angelegt werden." << '\n';
    else
        std::cerr << "[LAUFZEITFEHLER]: In die Datei Emma.txt kann durch fehlende Schreibrechte nicht geschrieben werden." << '\n';
    return 3;
}

int main() {
    try {
        std::ofstream Emma_out;
        Emma_out.exceptions(std::ofstream::failbit | std::ofstream::badbit);

        Emma_out.open("Emma.txt", std::ios::app);
        Emma_out << "Ich muss morgen Eier einkaufen gehen.\n";
        Emma_out.close();
    } catch (const std::ios_base::failure&) {
        return schreibfehler();
    }

    try {
        std::ofstream Emma_out;
        Emma_out.exceptions(std::ofstream::failbit | std::ofstream::badbit);

        Emma_out.open("Emma.txt", std::ios::out);
        Emma_out << "Ich muss morgen Milch einkaufen gehen.\n";
        Emma_out.close();
    } catch (const std::ios_base::failure&) {
        return schreibfehler();
    }

    try {
        std::ofstream Emma_out;
        Emma_out.exceptions(std::ofstream::failbit | std::ofstream::badbit);

        Emma_out.open("Emma.txt", std::ios::app);
        Emma_out << "Morgen muss ich Fleisch kaufen.\n";
        Emma_out.close();
    } catch (const std::ios_base::failure&) {
        return schreibfehler();
    }

    try {
        std::ifstream Emma_in;
        Emma_in.exceptions(std::ifstream::failbit | std::ifstream::badbit);

        Emma_in.open("Emma.txt");
        std::string Flurina((std::istreambuf_iterator<char>(Emma_in)), std::istreambuf_iterator<char>());
        Emma_in.close();
        // Prüfung auf gültiges UTF-8 (REQ-SYN-06) hier nicht ausgeschrieben.
    } catch (const std::ios_base::failure&) {
        if (!std::filesystem::exists("Emma.txt"))
            std::cerr << "[LAUFZEITFEHLER]: Die Datei Emma.txt ist nicht vorhanden." << '\n';
        else
            std::cerr << "[LAUFZEITFEHLER]: Die Datei Emma.txt kann durch fehlende Leserechte nicht gelesen werden." << '\n';
        return 3;
    }

    return 0;
}
```

### Beispiel 27
> Typ der Liste: `list<double>` (REQ-SYN-01). `8` wird beim Hinzufügen mit Warnung (beim Kompilieren) zu `8,0` konvertiert. Steht erst zur Laufzeit fest, dass die Liste beim Löschen leer oder `55` beim Herausnehmen nicht in der Liste ist, endet das Programm mit einem Laufzeitfehler (Exit-Code `8`, Meldung auf stderr; REQ-SYN-13, REQ-SEM-06); die Äquivalente zeigen diese Prüfungen. Steht es schon beim Kompilieren deterministisch fest, ist es ein Fehler des Kompilers (REQ-SYN-13).

```text
Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2, 3, 55, 55,8 und 4.
Flurina zeigt Emma diese Liste.
Emma löscht die letzte Zahl der Liste.
Flurina fügt der Liste 8 hinzu.
Flurina nimmt aus sich die Zahl 55 heraus.
Das Programm endet hier.
```

```python
import sys

Lisa: list = [1.0, 2.0, 3.0, 55.0, 55.8, 4.0]
Flurina: list = Lisa.copy()
Emma: list = Flurina
if len(Emma) == 0:
    print("[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste einen Wert herauszunehmen.", file=sys.stderr)
    sys.exit(8)
Emma.pop()
Flurina.append(8.0)
if 55 in Flurina:
    Flurina.remove(55)
elif len(Flurina) == 0:
    print("[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste den Wert '55' herauszunehmen.", file=sys.stderr)
    sys.exit(8)
else:
    print("[LAUFZEITFEHLER]: Es wird versucht, aus einer Liste den in der Liste nicht existenten Wert '55' herauszunehmen.", file=sys.stderr)
    sys.exit(8)
```

```cpp
#include <iostream>
#include <vector>
#include <algorithm>

int main() {
    std::vector<double> Lisa = {1.0, 2.0, 3.0, 55.0, 55.8, 4.0};
    std::vector<double> Flurina = Lisa;
    std::vector<double>& Emma = Flurina;
    
    if (Emma.empty()) {
        std::cerr << "[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste einen Wert herauszunehmen." << std::endl;
        return 8;
    }
    Emma.pop_back();
    Flurina.push_back(8.0);
    
    auto it = std::find(Flurina.begin(), Flurina.end(), 55);
    if (it != Flurina.end()) {
        Flurina.erase(it);
    }
    else if (Flurina.empty()) {
        std::cerr << "[LAUFZEITFEHLER]: Es wird versucht, aus einer leeren Liste den Wert '55' herauszunehmen." << std::endl;
        return 8;
    }
    else {
        std::cerr << "[LAUFZEITFEHLER]: Es wird versucht, aus einer Liste den in der Liste nicht existenten Wert '55' herauszunehmen." << std::endl;
        return 8;
    }
    return 0;
}
```

### Beispiel 28
> `'a'` ist ein String und wird in einem Array aus Buchstaben als String gespeichert, ohne Warnung (REQ-LEX-03). Nicht beschriebene Felder enthalten den leeren String `""` (REQ-SYN-12).

```text
Ein Spielbrett besteht aus 3 * 3 Feldern, wo Buchstaben hineingeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird 'a' hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird 'b' hineingeschrieben.
Das Programm endet hier.
```

```cpp
#include <string>

int main() {
    std::string Spielbrett[3][3];
    Spielbrett[0][0] = "a";
    Spielbrett[1][2] = "b";
    return 0;
}
```

Hier wurde Python nicht ausgearbeitet, weil ein solches Feld nicht in der Größe verändert werden kann, und man in Python es in der Standard Ausführung über Listen die Größe mit `.append()` verändern kann.

### Beispiel 29
> `Zahlen` ergibt den Elementtyp `double`; `2` und `25` werden ohne Warnung als `2,0` und `25,0` gespeichert (REQ-SYN-02). Nicht beschriebene Felder enthalten `0,0` (REQ-SYN-12).

```text
Ein Spielbrett besteht aus 5 * 9 Feldern, wo Zahlen hineingeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird 2 hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird 25 hineingeschrieben.
Das Programm endet hier.
```

```cpp
int main() {
    double Spielbrett[5][9] = {};
    Spielbrett[0][0] = 2.0;
    Spielbrett[1][2] = 25.0;
    return 0;
}
```

Hier wurde Python nicht ausgearbeitet, weil ein solches Feld nicht in der Größe verändert werden kann, und man in Python es in der Standard Ausführung über Listen die Größe mit `.append()` verändern kann.

### Beispiel 30
> `5000€` wird als `double` gespeichert (REQ-SYN-02); im C++-Äquivalent daher `double` statt `float`.

```text
Eine Person besteht aus einen Namen, hat ein Alter, einen Wohnort und einen Kontostand.
Paul ist eine Person, besitzt den Wohnort "Salzburg", sein Alter ist 25 und hat einen Kontostand von 5000€.
Paul hat seinen Namen in "Chistian" geändert.
Das Programm endet hier.
```

```python
from dataclasses import dataclass

@dataclass
class Person:
    Namen: str
    Alter: int
    Wohnort: str
    Kontostand: float

Paul = Person(Namen="Paul", Wohnort="Salzburg", Alter=25, Kontostand=5000.0)
Paul.Namen = "Chistian"
```

```cpp
#include <string>

typedef struct Person {
    std::string Namen;
    int Alter;
    std::string Wohnort;
    double Kontostand;
} Person;

int main() {
    Person Paul = Person("Paul", 25, "Salzburg", 5000.0);
    Paul.Namen = "Chistian";
    return 0;
}
``` 

### Beispiel 31
> Effektiver Bereich `[6, 99]` (REQ-SEM-03). Die Äquivalente bilden den Zufallsgenerator nach: `Werte_Array` zeigt, was der Kompiler beim Kompilieren aus jeder der beiden Master-Tabellen erzeugt (die Äquivalente lesen die Tabellen dafür aus den Dateien); das erzeugte Programm enthält nur die beiden Werte-Arrays, auch wenn es nur eines verwendet. Jedes Werte-Array hat einen eigenen Zähler: Der Index des ersten Werts stammt aus der Systemzeit, danach zählt der Zähler weiter. Bei einem Fehler in einer Master-Tabelle endet die Kompilierung mit dem Exit-Code `1`; die Meldung nennt die betroffene Tabelle (REQ-SEM-03). Beide Tabellen werden geprüft. Je Tabelle prüfen die Äquivalente in der Reihenfolge aus REQ-SEM-03: Fehlt die Tabelle, ist sie nicht lesbar oder leer, melden sie nur diesen Fehler; sonst melden sie zuerst eine falsche Anzahl der Einträge und dann jede fehlerhafte Zeile mit ihrem ersten Fehler, in der Reihenfolge der Zeilen, und prüfen den Zyklus nur, wenn die Anzahl stimmt und keine Zeile fehlerhaft ist. Dezimalkomma und Dezimalpunkt sind in beiden Tabellen Dezimaltrenner. Ob eine Zahl mit Exponent (`e` oder `E`) eine Ganzzahl oder eine Kommazahl ist, bestimmen die Äquivalente nach REQ-LEX-03 mit `Ganzzahl_Ziffern` (`1e3` ist die Ganzzahl `1000`, `1e-5` eine Kommazahl). Ein Verzeichnis statt der Datei zählt wie eine fehlende Tabelle. Als Eintrag zählen sie jede nicht leere Zeile, auch eine fehlerhafte. Spalten trennen sie an Leerzeichen und Tabulatoren.

```text
Anna sagt eine zufällige Zahl zwischen 5 und 100.
Das Programm endet hier.
```

```python
import os
import re
import sys
import time

ANZAHL: int = 250001 # Einträge je Master-Tabelle

# Die Funktionen bis Werte_Arrays führt der Kompiler beim Kompilieren aus; das erzeugte
# Programm enthält nur die beiden fertigen Werte-Arrays, nicht die Master-Tabellen (REQ-SEM-03).
KEIN_ARRAY: str = " Es konnte kein Array für die Zufallszahlen erzeugt werden."

GROESSTER_WERT: str = str(2 ** 255 - 1) # größter Wert der Ganzzahl-Tabelle

ZAHL_MUSTER: str = r"(-?)([0-9]+)(?:[,.]([0-9]+))?(?:[eE]([-+]?[0-9]+))?"

def Ist_Zahl(Feld: str) -> bool:
    # Ziffern mit optionalem Minus, optional Nachkommastellen nach Dezimalkomma oder Dezimalpunkt
    # und optional ein Exponent mit e oder E (z. B. 5, 0,5, 1e3 oder 4.68e-06), in beiden Tabellen
    return re.fullmatch(ZAHL_MUSTER, Feld) is not None

def Ganzzahl_Ziffern(Feld: str) -> str:
    # liefert die Ziffern einer Ganzzahl (mit Minus, Exponent ausgeschrieben); "" = keine Ganzzahl
    # Ganzzahl nach REQ-LEX-03: Nach dem Verschieben des Kommas um den Exponenten bleibt keine geschriebene
    # Nachkommastelle übrig (1e3 -> 1000, 1.5e3 -> 1500); 0,5, 1,0, 1e-5 und 1,55e1 sind Kommazahlen
    Treffer = re.fullmatch(ZAHL_MUSTER, Feld)
    if Treffer is None:
        return ""
    Nachkomma: str = Treffer.group(3) or ""
    Exponent: int = int(Treffer.group(4) or "0")
    if len(Nachkomma) > Exponent:
        return ""
    # mehr als 100 angehängte Nullen ändern nichts: Die Zahl ist dann 0 oder liegt außerhalb jedes Bereichs
    return Treffer.group(1) + Treffer.group(2) + Nachkomma + "0" * min(Exponent - len(Nachkomma), 100)

def Kommazahl_Wert(Feld: str) -> float:
    return float(Feld.replace(",", ".")) # Dezimalkomma oder Dezimalpunkt

def Hat_Buchstaben(Feld: str) -> bool:
    # Zeichen außerhalb von ASCII zählen hier als Buchstaben
    return any(Zeichen.isalpha() or not Zeichen.isascii() for Zeichen in Feld)

def Ganzzahl_im_Bereich(Feld: str, Groesste: str) -> bool:
    # prüft 0 <= Feld <= Groesste an den Ziffern, damit auch sehr lange Zahlen geprüft werden können
    Ziffern: str = Feld.lstrip("-").lstrip("0")
    if Feld.startswith("-"):
        return Ziffern == "" # nur -0 liegt im Bereich
    return len(Ziffern) < len(Groesste) or (len(Ziffern) == len(Groesste) and Ziffern <= Groesste)

def Zeilenfehler(Felder: list[str], Kommazahl: bool) -> str:
    # liefert das Ende der Meldung zum ersten Fehler der Zeile; "" = kein Fehler
    # Reihenfolge der Prüfung: Spalten, Buchstabe, Sonderzeichen, Kommazahl, Index außerhalb des Bereichs, Wert außerhalb des Bereichs
    if len(Felder) != 3:
        return f"zu {'wenige' if len(Felder) < 3 else 'viele'} Spalten. Erwartet werden 3, vorhanden sind {len(Felder)}."
    Keine_Zahlen: list[str] = [Feld for Feld in Felder if not Ist_Zahl(Feld)]
    if any(Hat_Buchstaben(Feld) for Feld in Keine_Zahlen):
        return "einen Buchstaben anstatt einer Zahl."
    if len(Keine_Zahlen) > 0:
        return "ein Sonderzeichen anstatt einer Zahl."
    for Spalte, Name in enumerate(("Index", "Sprung-Index", "Wert")):
        if Ganzzahl_Ziffern(Felder[Spalte]) == "" and not (Kommazahl and Spalte == 2):
            return f"eine Kommazahl als {Name}, erwartet wird jedoch eine Ganzzahl."
    if not (Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), str(ANZAHL - 1)) and Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[1]), str(ANZAHL - 1))):
        return "einen Index außerhalb des zulässigen Bereichs von 0-250000."
    if Kommazahl and not 0 < Kommazahl_Wert(Felder[2]) < 1:
        return "einen Wert außerhalb des zulässigen Bereichs. Der Wert muss größer als 0 und kleiner als 1 sein."
    if not Kommazahl and not Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[2]), GROESSTER_WERT):
        return "einen Wert außerhalb des zulässigen Bereichs. Der Bereich geht von '0' bis '2^{255} - 1'."
    return ""

def Werte_Array(Dateiname: str, Kommazahl: bool) -> tuple[list[str], list]:
    # liefert (Meldungen, Werte-Array); [] = kein Fehler, ["leer"] = die Tabelle ist leer
    # Reihenfolge der Prüfung: fehlt, nicht lesbar, leer, falsche Anzahl, fehlerhafte Zeilen, Zyklus
    # bei falscher Anzahl werden auch die fehlerhaften Zeilen gemeldet
    if not os.path.isfile(Dateiname): # ein Verzeichnis zählt wie eine fehlende Tabelle
        return [f"[FEHLER]: Die Mastertabelle '{Dateiname}' fehlt." + KEIN_ARRAY], []
    try:
        with open(Dateiname, encoding="utf-8", newline="\n") as Tabelle:
            Zeilen: list[str] = Tabelle.read().split("\n")
    except (OSError, ValueError): # Datei ist nicht lesbar
        return [f"[FEHLER]: Die Mastertabelle '{Dateiname}' kann durch fehlende Leserechte nicht gelesen werden." + KEIN_ARRAY], []
    Eintraege: int = sum(1 for Zeile in Zeilen if len(Zeile.split()) > 0) # jede nicht leere Zeile ist ein Eintrag
    if Eintraege == 0:
        return ["leer"], []
    Meldungen: list[str] = [] # zuerst die Meldung zur Anzahl, dann je fehlerhafter Zeile eine Meldung
    if Eintraege != ANZAHL: # falsche Länge
        Meldungen.append(f"[FEHLER]: Die Mastertabelle '{Dateiname}' enthält {Eintraege} Einträge, erwartet werden 250001 Einträge." + KEIN_ARRAY)
    Sprung: list[int] = [0] * ANZAHL
    Wert: list = [0] * ANZAHL
    Erste_Zeile: list[int] = [0] * ANZAHL # Zeile, in der ein Index zum ersten Mal steht; 0 = noch nicht
    for Nummer, Zeile in enumerate(Zeilen, 1): # Zeilennummern ab 1
        Felder: list[str] = Zeile.split()
        if len(Felder) == 0:
            continue # leere Zeile
        Fehler: str = Zeilenfehler(Felder, Kommazahl)
        Index: int = -1 # -1 = die Zeile hat keinen gültigen Index
        if len(Felder) == 3 and Ganzzahl_Ziffern(Felder[0]) != "" and Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), str(ANZAHL - 1)):
            Index = int(Ganzzahl_Ziffern(Felder[0]))
            if Erste_Zeile[Index] == 0:
                Erste_Zeile[Index] = Nummer
            elif Fehler == "":
                Fehler = f"den Index '{Felder[0]}', der schon in der Zeile '{Erste_Zeile[Index]}' steht."
        if Fehler != "":
            Meldungen.append(f"[FEHLER]: Die Mastertabelle '{Dateiname}' enthält in der Zeile '{Nummer}' " + Fehler)
        else:
            Wert[Index] = Kommazahl_Wert(Felder[2]) if Kommazahl else int(Ganzzahl_Ziffern(Felder[2]))
            Sprung[Index] = int(Ganzzahl_Ziffern(Felder[1]))
    if len(Meldungen) > 0:
        return Meldungen, [] # der Zyklus wird nur geprüft, wenn die Anzahl stimmt und keine Zeile fehlerhaft ist
    Startindex: int = int(time.time()) % ANZAHL # zeitabhängiger Startindex
    Besucht: list[int] = [-1] * ANZAHL # Hilfsarray: -1 = noch nicht besucht
    Werte: list = []
    Index = Startindex
    while Besucht[Index] == -1:
        Besucht[Index] = len(Werte)
        Werte.append(Wert[Index])
        Index = Sprung[Index] # weiter zum Sprung-Index
    if Index != Startindex or len(Werte) != ANZAHL:
        return [f"[FEHLER]: Die Mastertabelle '{Dateiname}' enthält mehr als nur einen Zyklus, erwartet wird jedoch nur ein Zyklus durch alle Einträge."], []
    return [], Werte

def Werte_Arrays() -> tuple[list[int], list[float]]:
    # immer beide Werte-Arrays, auch wenn das Programm nur eines verwendet; beide Tabellen werden geprüft
    Fehler_Ganzzahl, Ganzzahl_Werte = Werte_Array("Mastertabelle_Ganzzahl.txt", False)
    Fehler_Gleitkomma, Gleitkomma_Werte = Werte_Array("Mastertabelle_Gleitkommazahl.txt", True)
    if Fehler_Ganzzahl == ["leer"] and Fehler_Gleitkomma == ["leer"]:
        print("[FEHLER]: Die Dateien für die Zufallszahlen sind leer.", file=sys.stderr)
        sys.exit(1) # Fehler beim Kompilieren
    for Dateiname, Fehler in (("Mastertabelle_Ganzzahl.txt", Fehler_Ganzzahl), ("Mastertabelle_Gleitkommazahl.txt", Fehler_Gleitkomma)):
        if Fehler == ["leer"]:
            Fehler = [f"[FEHLER]: Die Mastertabelle '{Dateiname}' für die Zufallszahlen ist leer."]
        for Meldung in Fehler:
            print(Meldung, file=sys.stderr)
    if len(Fehler_Ganzzahl) > 0 or len(Fehler_Gleitkomma) > 0:
        sys.exit(1) # Fehler beim Kompilieren
    return Ganzzahl_Werte, Gleitkomma_Werte

Ganzzahlen, Bruchteile = Werte_Arrays()
# je Werte-Array ein eigener Zähler; -1 = noch kein Wert aus diesem Array gelesen
Zaehler: dict[str, int] = {"Ganzzahl": -1, "Gleitkomma": -1}

def Naechster_Index(Tabelle: str) -> int:
    if Zaehler[Tabelle] == -1:
        Zaehler[Tabelle] = int(time.time()) % ANZAHL # erster Wert: Index aus der Systemzeit
    elif Zaehler[Tabelle] == ANZAHL - 1:
        Zaehler[Tabelle] = 0 # nach dem Index 250 000 geht es bei 0 weiter
    else:
        Zaehler[Tabelle] += 1
    return Zaehler[Tabelle]

# effektiver Bereich [6, 99]: min_eff + (r_int mod (max_eff - min_eff + 1))
Anna: int = 6 + (Ganzzahlen[Naechster_Index("Ganzzahl")] % (99 - 6 + 1))
print(Anna)
```

```cpp
#include <algorithm>
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include <type_traits>

const int ANZAHL = 250001; // Einträge je Master-Tabelle

// Die Funktionen bis Werte_Arrays führt der Kompiler beim Kompilieren aus; das erzeugte
// Programm enthält nur die beiden fertigen Werte-Arrays, nicht die Master-Tabellen (REQ-SEM-03).
const std::string KEIN_ARRAY = " Es konnte kein Array für die Zufallszahlen erzeugt werden.";

// größter Wert der Ganzzahl-Tabelle: 2^{255} - 1
const std::string GROESSTER_WERT = "57896044618658097711785492504343953926634992332820282019728792003956564819967";

// Ziffern mit optionalem Minus, optional Nachkommastellen nach Dezimalkomma oder Dezimalpunkt
// und optional ein Exponent mit e oder E (z. B. 5, 0,5, 1e3 oder 4.68e-06), in beiden Tabellen
bool Ist_Zahl(const std::string& Feld) {
    std::size_t Stelle = 0;
    auto Ziffern = [&]() {
        std::size_t Anfang = Stelle;
        while (Stelle < Feld.size() && Feld[Stelle] >= '0' && Feld[Stelle] <= '9') {
            Stelle += 1;
        }
        return Stelle > Anfang;
    };
    if (Stelle < Feld.size() && Feld[Stelle] == '-') {
        Stelle += 1;
    }
    if (!Ziffern()) {
        return false;
    }
    if (Stelle < Feld.size() && (Feld[Stelle] == ',' || Feld[Stelle] == '.')) {
        Stelle += 1;
        if (!Ziffern()) {
            return false;
        }
    }
    if (Stelle < Feld.size() && (Feld[Stelle] == 'e' || Feld[Stelle] == 'E')) {
        Stelle += 1;
        if (Stelle < Feld.size() && (Feld[Stelle] == '-' || Feld[Stelle] == '+')) {
            Stelle += 1;
        }
        if (!Ziffern()) {
            return false;
        }
    }
    return Stelle == Feld.size();
}

// Liefert die Ziffern einer Ganzzahl (mit Minus, Exponent ausgeschrieben); "" = keine Ganzzahl.
// Ganzzahl nach REQ-LEX-03: Nach dem Verschieben des Kommas um den Exponenten bleibt keine geschriebene
// Nachkommastelle übrig (1e3 -> 1000, 1.5e3 -> 1500); 0,5, 1,0, 1e-5 und 1,55e1 sind Kommazahlen.
std::string Ganzzahl_Ziffern(const std::string& Feld) {
    if (!Ist_Zahl(Feld)) {
        return "";
    }
    std::size_t Exponent_Stelle = Feld.find_first_of("eE");
    std::string Mantisse = Feld.substr(0, Exponent_Stelle);
    std::string Exponent_Text = Exponent_Stelle == std::string::npos ? "0" : Feld.substr(Exponent_Stelle + 1);
    std::size_t Trenner = Mantisse.find_first_of(",.");
    std::string Nachkomma = Trenner == std::string::npos ? "" : Mantisse.substr(Trenner + 1);
    bool Negativ = Exponent_Text[0] == '-';
    std::size_t Anfang = Exponent_Text.find_first_not_of("+-0");
    std::string Exponent_Ziffern = Anfang == std::string::npos ? "" : Exponent_Text.substr(Anfang);
    // mehr als 100 angehängte Nullen ändern nichts: Die Zahl ist dann 0 oder liegt außerhalb jedes Bereichs
    std::size_t Exponent = Exponent_Ziffern.size() > 3 ? 1000 : static_cast<std::size_t>(std::atoi(("0" + Exponent_Ziffern).c_str()));
    if ((Negativ && Exponent > 0) || Nachkomma.size() > Exponent) {
        return "";
    }
    return Mantisse.substr(0, Trenner) + Nachkomma + std::string(std::min<std::size_t>(Exponent - Nachkomma.size(), 100), '0');
}

// Wert einer Kommazahl mit Dezimalkomma oder Dezimalpunkt
double Kommazahl_Wert(std::string Feld) {
    for (char& Zeichen : Feld) {
        if (Zeichen == ',') {
            Zeichen = '.';
        }
    }
    return std::strtod(Feld.c_str(), nullptr);
}

// Zeichen außerhalb von ASCII zählen hier als Buchstaben
bool Hat_Buchstaben(const std::string& Feld) {
    for (unsigned char Zeichen : Feld) {
        if (std::isalpha(Zeichen) || Zeichen > 127) {
            return true;
        }
    }
    return false;
}

// prüft 0 <= Feld <= Groesste an den Ziffern, damit auch sehr lange Zahlen geprüft werden können
bool Ganzzahl_im_Bereich(const std::string& Feld, const std::string& Groesste) {
    std::size_t Anfang = Feld.find_first_not_of('-');
    Anfang = Feld.find_first_not_of('0', Anfang);
    std::string Ziffern = Anfang == std::string::npos ? "" : Feld.substr(Anfang);
    if (Feld[0] == '-') {
        return Ziffern == ""; // nur -0 liegt im Bereich
    }
    return Ziffern.size() < Groesste.size() || (Ziffern.size() == Groesste.size() && Ziffern <= Groesste);
}

std::vector<std::string> Spalten(const std::string& Zeile) {
    std::istringstream Strom(Zeile);
    std::vector<std::string> Felder;
    std::string Feld;
    while (Strom >> Feld) {
        Felder.push_back(Feld);
    }
    return Felder;
}

// Liefert das Ende der Meldung zum ersten Fehler der Zeile; "" = kein Fehler.
// Reihenfolge der Prüfung: Spalten, Buchstabe, Sonderzeichen, Kommazahl, Index außerhalb des Bereichs, Wert außerhalb des Bereichs.
std::string Zeilenfehler(const std::vector<std::string>& Felder, bool Kommazahl) {
    if (Felder.size() != 3) {
        return std::string("zu ") + (Felder.size() < 3 ? "wenige" : "viele") + " Spalten. Erwartet werden 3, vorhanden sind " + std::to_string(Felder.size()) + ".";
    }
    bool Buchstabe = false;
    bool Alles_Zahlen = true;
    for (const std::string& Feld : Felder) {
        if (!Ist_Zahl(Feld)) {
            Alles_Zahlen = false;
            Buchstabe = Buchstabe || Hat_Buchstaben(Feld);
        }
    }
    if (Buchstabe) {
        return "einen Buchstaben anstatt einer Zahl.";
    }
    if (!Alles_Zahlen) {
        return "ein Sonderzeichen anstatt einer Zahl.";
    }
    const std::string Namen[3] = {"Index", "Sprung-Index", "Wert"};
    for (std::size_t Spalte = 0; Spalte < 3; Spalte += 1) {
        if (Ganzzahl_Ziffern(Felder[Spalte]) == "" && !(Kommazahl && Spalte == 2)) {
            return "eine Kommazahl als " + Namen[Spalte] + ", erwartet wird jedoch eine Ganzzahl.";
        }
    }
    if (!Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), std::to_string(ANZAHL - 1)) || !Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[1]), std::to_string(ANZAHL - 1))) {
        return "einen Index außerhalb des zulässigen Bereichs von 0-250000.";
    }
    if (Kommazahl && !(Kommazahl_Wert(Felder[2]) > 0 && Kommazahl_Wert(Felder[2]) < 1)) {
        return "einen Wert außerhalb des zulässigen Bereichs. Der Wert muss größer als 0 und kleiner als 1 sein.";
    }
    if (!Kommazahl && !Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[2]), GROESSTER_WERT)) {
        return "einen Wert außerhalb des zulässigen Bereichs. Der Bereich geht von '0' bis '2^{255} - 1'.";
    }
    return "";
}

// Liefert die Meldungen: keine = kein Fehler, nur "leer" = die Tabelle ist leer.
// Reihenfolge der Prüfung: fehlt, nicht lesbar, leer, falsche Anzahl, fehlerhafte Zeilen, Zyklus.
// Bei falscher Anzahl werden auch die fehlerhaften Zeilen gemeldet.
// Die Ganzzahlen sind 256-Bit-Zahlen; für die Werte der Tabelle genügt hier long long.
template <typename Typ>
std::vector<std::string> Werte_Array(const std::string& Dateiname, std::vector<Typ>& Werte) {
    const bool Kommazahl = std::is_floating_point_v<Typ>;
    if (!std::filesystem::is_regular_file(Dateiname)) { // ein Verzeichnis zählt wie eine fehlende Tabelle
        return {"[FEHLER]: Die Mastertabelle '" + Dateiname + "' fehlt." + KEIN_ARRAY};
    }
    std::ifstream Tabelle(Dateiname);
    if (!Tabelle) { // Datei ist nicht lesbar
        return {"[FEHLER]: Die Mastertabelle '" + Dateiname + "' kann durch fehlende Leserechte nicht gelesen werden." + KEIN_ARRAY};
    }
    std::vector<std::string> Zeilen;
    std::string Zeile;
    int Eintraege = 0;
    while (std::getline(Tabelle, Zeile)) {
        Zeilen.push_back(Zeile);
        if (!Spalten(Zeile).empty()) {
            Eintraege += 1; // jede nicht leere Zeile ist ein Eintrag
        }
    }
    if (Eintraege == 0) {
        return {"leer"};
    }
    std::vector<std::string> Meldungen; // zuerst die Meldung zur Anzahl, dann je fehlerhafter Zeile eine Meldung
    if (Eintraege != ANZAHL) { // falsche Länge
        Meldungen.push_back("[FEHLER]: Die Mastertabelle '" + Dateiname + "' enthält " + std::to_string(Eintraege) + " Einträge, erwartet werden 250001 Einträge." + KEIN_ARRAY);
    }
    std::vector<int> Sprung(ANZAHL, 0);
    std::vector<Typ> Wert(ANZAHL, 0);
    std::vector<int> Erste_Zeile(ANZAHL, 0); // Zeile, in der ein Index zum ersten Mal steht; 0 = noch nicht
    for (std::size_t Nummer = 1; Nummer <= Zeilen.size(); Nummer += 1) { // Zeilennummern ab 1
        std::vector<std::string> Felder = Spalten(Zeilen[Nummer - 1]);
        if (Felder.empty()) {
            continue; // leere Zeile
        }
        std::string Fehler = Zeilenfehler(Felder, Kommazahl);
        int Index = -1; // -1 = die Zeile hat keinen gültigen Index
        if (Felder.size() == 3 && Ganzzahl_Ziffern(Felder[0]) != "" && Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), std::to_string(ANZAHL - 1))) {
            Index = std::atoi(Ganzzahl_Ziffern(Felder[0]).c_str());
            if (Erste_Zeile[Index] == 0) {
                Erste_Zeile[Index] = static_cast<int>(Nummer);
            } else if (Fehler == "") {
                Fehler = "den Index '" + Felder[0] + "', der schon in der Zeile '" + std::to_string(Erste_Zeile[Index]) + "' steht.";
            }
        }
        if (Fehler != "") {
            Meldungen.push_back("[FEHLER]: Die Mastertabelle '" + Dateiname + "' enthält in der Zeile '" + std::to_string(Nummer) + "' " + Fehler);
        } else {
            Wert[Index] = Kommazahl ? static_cast<Typ>(Kommazahl_Wert(Felder[2])) : static_cast<Typ>(std::strtoll(Ganzzahl_Ziffern(Felder[2]).c_str(), nullptr, 10));
            Sprung[Index] = std::atoi(Ganzzahl_Ziffern(Felder[1]).c_str());
        }
    }
    if (!Meldungen.empty()) {
        return Meldungen; // der Zyklus wird nur geprüft, wenn die Anzahl stimmt und keine Zeile fehlerhaft ist
    }
    int Startindex = static_cast<int>(std::time(nullptr) % ANZAHL); // zeitabhängiger Startindex
    std::vector<int> Besucht(ANZAHL, -1); // Hilfsarray: -1 = noch nicht besucht
    int Index = Startindex;
    while (Besucht[Index] == -1) {
        Besucht[Index] = static_cast<int>(Werte.size());
        Werte.push_back(Wert[Index]);
        Index = Sprung[Index]; // weiter zum Sprung-Index
    }
    if (Index != Startindex || Werte.size() != static_cast<std::size_t>(ANZAHL)) {
        return {"[FEHLER]: Die Mastertabelle '" + Dateiname + "' enthält mehr als nur einen Zyklus, erwartet wird jedoch nur ein Zyklus durch alle Einträge."};
    }
    return {};
}

std::vector<long long> Ganzzahlen;
std::vector<double> Bruchteile;

// immer beide Werte-Arrays, auch wenn das Programm nur eines verwendet; beide Tabellen werden geprüft
bool Werte_Arrays() {
    const std::string Dateinamen[2] = {"Mastertabelle_Ganzzahl.txt", "Mastertabelle_Gleitkommazahl.txt"};
    std::vector<std::string> Fehler[2] = {Werte_Array(Dateinamen[0], Ganzzahlen), Werte_Array(Dateinamen[1], Bruchteile)};
    const std::vector<std::string> Leer = {"leer"};
    if (Fehler[0] == Leer && Fehler[1] == Leer) {
        std::cerr << "[FEHLER]: Die Dateien für die Zufallszahlen sind leer." << std::endl;
        std::exit(1); // Fehler beim Kompilieren
    }
    for (int Nummer = 0; Nummer < 2; Nummer += 1) {
        if (Fehler[Nummer] == Leer) {
            Fehler[Nummer] = {"[FEHLER]: Die Mastertabelle '" + Dateinamen[Nummer] + "' für die Zufallszahlen ist leer."};
        }
        for (const std::string& Meldung : Fehler[Nummer]) {
            std::cerr << Meldung << std::endl;
        }
    }
    if (!Fehler[0].empty() || !Fehler[1].empty()) {
        std::exit(1); // Fehler beim Kompilieren
    }
    return true;
}

const bool Werte_Arrays_erzeugt = Werte_Arrays();
// je Werte-Array ein eigener Zähler; -1 = noch kein Wert aus diesem Array gelesen
int Zaehler_Ganzzahl = -1;
int Zaehler_Gleitkomma = -1;

int Naechster_Index(int& Zaehler) {
    if (Zaehler == -1) {
        Zaehler = static_cast<int>(std::time(nullptr) % ANZAHL); // erster Wert: Index aus der Systemzeit
    } else if (Zaehler == ANZAHL - 1) {
        Zaehler = 0; // nach dem Index 250 000 geht es bei 0 weiter
    } else {
        Zaehler += 1;
    }
    return Zaehler;
}

int main() {
    // effektiver Bereich [6, 99]: min_eff + (r_int mod (max_eff - min_eff + 1))
    int Anna = 6 + static_cast<int>(Ganzzahlen[Naechster_Index(Zaehler_Ganzzahl)] % (99 - 6 + 1));
    std::cout << Anna << std::endl;
    return 0;
}
```

### Beispiel 32
> Effektiver Bereich `[5,0 + 10^{-70}, 100,0 - 10^{-70}]` (REQ-SEM-03); Typ `double`, Ausgabe mit Dezimalkomma (REQ-SYN-18). Generator wie in Beispiel 31; die Ganzzahl stammt aus der Ganzzahl-Tabelle, der Bruchteil aus der Gleitkomma-Tabelle. Die Äquivalente lesen die Ganzzahl mit dem Zähler der Ganzzahl-Tabelle und den Bruchteil mit dem Zähler der Gleitkomma-Tabelle; eine neue Ganzzahl erhöht nur den Zähler der Ganzzahl-Tabelle. Eine ganzzahlige Obergrenze gehört nicht zu den wählbaren Ganzzahlen (hier 5 bis 99). Liegt die Summe auch nach einer neuen Ganzzahl und zwei weiteren Anwendungen der Formel über der Obergrenze, lesen sie einen neuen Bruchteil; das erhöht nur den Zähler der Gleitkomma-Tabelle. Die Mindestbreite des Bereichs von `0,2` prüft der Kompiler beim Kompilieren; sie ist hier nicht nachgebildet. Sie nähern den Abstand zur Grenze mit dem jeweils nächsten darstellbaren `double`-Wert an.

```text
Anna sagt eine zufällige Zahl zwischen 5,0 und 100,0.
Das Programm endet hier.
```

```python
import math
import os
import re
import sys
import time

ANZAHL: int = 250001 # Einträge je Master-Tabelle

# Die Funktionen bis Werte_Arrays führt der Kompiler beim Kompilieren aus; das erzeugte
# Programm enthält nur die beiden fertigen Werte-Arrays, nicht die Master-Tabellen (REQ-SEM-03).
KEIN_ARRAY: str = " Es konnte kein Array für die Zufallszahlen erzeugt werden."

GROESSTER_WERT: str = str(2 ** 255 - 1) # größter Wert der Ganzzahl-Tabelle

ZAHL_MUSTER: str = r"(-?)([0-9]+)(?:[,.]([0-9]+))?(?:[eE]([-+]?[0-9]+))?"

def Ist_Zahl(Feld: str) -> bool:
    # Ziffern mit optionalem Minus, optional Nachkommastellen nach Dezimalkomma oder Dezimalpunkt
    # und optional ein Exponent mit e oder E (z. B. 5, 0,5, 1e3 oder 4.68e-06), in beiden Tabellen
    return re.fullmatch(ZAHL_MUSTER, Feld) is not None

def Ganzzahl_Ziffern(Feld: str) -> str:
    # liefert die Ziffern einer Ganzzahl (mit Minus, Exponent ausgeschrieben); "" = keine Ganzzahl
    # Ganzzahl nach REQ-LEX-03: Nach dem Verschieben des Kommas um den Exponenten bleibt keine geschriebene
    # Nachkommastelle übrig (1e3 -> 1000, 1.5e3 -> 1500); 0,5, 1,0, 1e-5 und 1,55e1 sind Kommazahlen
    Treffer = re.fullmatch(ZAHL_MUSTER, Feld)
    if Treffer is None:
        return ""
    Nachkomma: str = Treffer.group(3) or ""
    Exponent: int = int(Treffer.group(4) or "0")
    if len(Nachkomma) > Exponent:
        return ""
    # mehr als 100 angehängte Nullen ändern nichts: Die Zahl ist dann 0 oder liegt außerhalb jedes Bereichs
    return Treffer.group(1) + Treffer.group(2) + Nachkomma + "0" * min(Exponent - len(Nachkomma), 100)

def Kommazahl_Wert(Feld: str) -> float:
    return float(Feld.replace(",", ".")) # Dezimalkomma oder Dezimalpunkt

def Hat_Buchstaben(Feld: str) -> bool:
    # Zeichen außerhalb von ASCII zählen hier als Buchstaben
    return any(Zeichen.isalpha() or not Zeichen.isascii() for Zeichen in Feld)

def Ganzzahl_im_Bereich(Feld: str, Groesste: str) -> bool:
    # prüft 0 <= Feld <= Groesste an den Ziffern, damit auch sehr lange Zahlen geprüft werden können
    Ziffern: str = Feld.lstrip("-").lstrip("0")
    if Feld.startswith("-"):
        return Ziffern == "" # nur -0 liegt im Bereich
    return len(Ziffern) < len(Groesste) or (len(Ziffern) == len(Groesste) and Ziffern <= Groesste)

def Zeilenfehler(Felder: list[str], Kommazahl: bool) -> str:
    # liefert das Ende der Meldung zum ersten Fehler der Zeile; "" = kein Fehler
    # Reihenfolge der Prüfung: Spalten, Buchstabe, Sonderzeichen, Kommazahl, Index außerhalb des Bereichs, Wert außerhalb des Bereichs
    if len(Felder) != 3:
        return f"zu {'wenige' if len(Felder) < 3 else 'viele'} Spalten. Erwartet werden 3, vorhanden sind {len(Felder)}."
    Keine_Zahlen: list[str] = [Feld for Feld in Felder if not Ist_Zahl(Feld)]
    if any(Hat_Buchstaben(Feld) for Feld in Keine_Zahlen):
        return "einen Buchstaben anstatt einer Zahl."
    if len(Keine_Zahlen) > 0:
        return "ein Sonderzeichen anstatt einer Zahl."
    for Spalte, Name in enumerate(("Index", "Sprung-Index", "Wert")):
        if Ganzzahl_Ziffern(Felder[Spalte]) == "" and not (Kommazahl and Spalte == 2):
            return f"eine Kommazahl als {Name}, erwartet wird jedoch eine Ganzzahl."
    if not (Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), str(ANZAHL - 1)) and Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[1]), str(ANZAHL - 1))):
        return "einen Index außerhalb des zulässigen Bereichs von 0-250000."
    if Kommazahl and not 0 < Kommazahl_Wert(Felder[2]) < 1:
        return "einen Wert außerhalb des zulässigen Bereichs. Der Wert muss größer als 0 und kleiner als 1 sein."
    if not Kommazahl and not Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[2]), GROESSTER_WERT):
        return "einen Wert außerhalb des zulässigen Bereichs. Der Bereich geht von '0' bis '2^{255} - 1'."
    return ""

def Werte_Array(Dateiname: str, Kommazahl: bool) -> tuple[list[str], list]:
    # liefert (Meldungen, Werte-Array); [] = kein Fehler, ["leer"] = die Tabelle ist leer
    # Reihenfolge der Prüfung: fehlt, nicht lesbar, leer, falsche Anzahl, fehlerhafte Zeilen, Zyklus
    # bei falscher Anzahl werden auch die fehlerhaften Zeilen gemeldet
    if not os.path.isfile(Dateiname): # ein Verzeichnis zählt wie eine fehlende Tabelle
        return [f"[FEHLER]: Die Mastertabelle '{Dateiname}' fehlt." + KEIN_ARRAY], []
    try:
        with open(Dateiname, encoding="utf-8", newline="\n") as Tabelle:
            Zeilen: list[str] = Tabelle.read().split("\n")
    except (OSError, ValueError): # Datei ist nicht lesbar
        return [f"[FEHLER]: Die Mastertabelle '{Dateiname}' kann durch fehlende Leserechte nicht gelesen werden." + KEIN_ARRAY], []
    Eintraege: int = sum(1 for Zeile in Zeilen if len(Zeile.split()) > 0) # jede nicht leere Zeile ist ein Eintrag
    if Eintraege == 0:
        return ["leer"], []
    Meldungen: list[str] = [] # zuerst die Meldung zur Anzahl, dann je fehlerhafter Zeile eine Meldung
    if Eintraege != ANZAHL: # falsche Länge
        Meldungen.append(f"[FEHLER]: Die Mastertabelle '{Dateiname}' enthält {Eintraege} Einträge, erwartet werden 250001 Einträge." + KEIN_ARRAY)
    Sprung: list[int] = [0] * ANZAHL
    Wert: list = [0] * ANZAHL
    Erste_Zeile: list[int] = [0] * ANZAHL # Zeile, in der ein Index zum ersten Mal steht; 0 = noch nicht
    for Nummer, Zeile in enumerate(Zeilen, 1): # Zeilennummern ab 1
        Felder: list[str] = Zeile.split()
        if len(Felder) == 0:
            continue # leere Zeile
        Fehler: str = Zeilenfehler(Felder, Kommazahl)
        Index: int = -1 # -1 = die Zeile hat keinen gültigen Index
        if len(Felder) == 3 and Ganzzahl_Ziffern(Felder[0]) != "" and Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), str(ANZAHL - 1)):
            Index = int(Ganzzahl_Ziffern(Felder[0]))
            if Erste_Zeile[Index] == 0:
                Erste_Zeile[Index] = Nummer
            elif Fehler == "":
                Fehler = f"den Index '{Felder[0]}', der schon in der Zeile '{Erste_Zeile[Index]}' steht."
        if Fehler != "":
            Meldungen.append(f"[FEHLER]: Die Mastertabelle '{Dateiname}' enthält in der Zeile '{Nummer}' " + Fehler)
        else:
            Wert[Index] = Kommazahl_Wert(Felder[2]) if Kommazahl else int(Ganzzahl_Ziffern(Felder[2]))
            Sprung[Index] = int(Ganzzahl_Ziffern(Felder[1]))
    if len(Meldungen) > 0:
        return Meldungen, [] # der Zyklus wird nur geprüft, wenn die Anzahl stimmt und keine Zeile fehlerhaft ist
    Startindex: int = int(time.time()) % ANZAHL # zeitabhängiger Startindex
    Besucht: list[int] = [-1] * ANZAHL # Hilfsarray: -1 = noch nicht besucht
    Werte: list = []
    Index = Startindex
    while Besucht[Index] == -1:
        Besucht[Index] = len(Werte)
        Werte.append(Wert[Index])
        Index = Sprung[Index] # weiter zum Sprung-Index
    if Index != Startindex or len(Werte) != ANZAHL:
        return [f"[FEHLER]: Die Mastertabelle '{Dateiname}' enthält mehr als nur einen Zyklus, erwartet wird jedoch nur ein Zyklus durch alle Einträge."], []
    return [], Werte

def Werte_Arrays() -> tuple[list[int], list[float]]:
    # immer beide Werte-Arrays, auch wenn das Programm nur eines verwendet; beide Tabellen werden geprüft
    Fehler_Ganzzahl, Ganzzahl_Werte = Werte_Array("Mastertabelle_Ganzzahl.txt", False)
    Fehler_Gleitkomma, Gleitkomma_Werte = Werte_Array("Mastertabelle_Gleitkommazahl.txt", True)
    if Fehler_Ganzzahl == ["leer"] and Fehler_Gleitkomma == ["leer"]:
        print("[FEHLER]: Die Dateien für die Zufallszahlen sind leer.", file=sys.stderr)
        sys.exit(1) # Fehler beim Kompilieren
    for Dateiname, Fehler in (("Mastertabelle_Ganzzahl.txt", Fehler_Ganzzahl), ("Mastertabelle_Gleitkommazahl.txt", Fehler_Gleitkomma)):
        if Fehler == ["leer"]:
            Fehler = [f"[FEHLER]: Die Mastertabelle '{Dateiname}' für die Zufallszahlen ist leer."]
        for Meldung in Fehler:
            print(Meldung, file=sys.stderr)
    if len(Fehler_Ganzzahl) > 0 or len(Fehler_Gleitkomma) > 0:
        sys.exit(1) # Fehler beim Kompilieren
    return Ganzzahl_Werte, Gleitkomma_Werte

Ganzzahlen, Bruchteile = Werte_Arrays()
# je Werte-Array ein eigener Zähler; -1 = noch kein Wert aus diesem Array gelesen
Zaehler: dict[str, int] = {"Ganzzahl": -1, "Gleitkomma": -1}

def Naechster_Index(Tabelle: str) -> int:
    if Zaehler[Tabelle] == -1:
        Zaehler[Tabelle] = int(time.time()) % ANZAHL # erster Wert: Index aus der Systemzeit
    elif Zaehler[Tabelle] == ANZAHL - 1:
        Zaehler[Tabelle] = 0 # nach dem Index 250 000 geht es bei 0 weiter
    else:
        Zaehler[Tabelle] += 1
    return Zaehler[Tabelle]

def Zufallszahl_zwischen(A: float, B: float) -> float:
    Untergrenze: float = math.nextafter(A, B) # A + 10^{-70}, hier angenähert
    Obergrenze: float = math.nextafter(B, A) # B - 10^{-70}, hier angenähert
    Kleinste: int = math.floor(Untergrenze) # ganzzahliger Teil des Bereichs
    Groesste: int = math.ceil(B) - 1 # eine ganzzahlige Obergrenze gehört nicht dazu
    Bruchteil_Untergrenze: float = Untergrenze - Kleinste

    Ganzzahl: int = Kleinste + (Ganzzahlen[Naechster_Index("Ganzzahl")] % (Groesste - Kleinste + 1))
    Bruchteil: float = Bruchteile[Naechster_Index("Gleitkomma")] # Wert im Intervall (0, 1)
    Anwendungen: int = 0 # Anwendungen der Formel an der Obergrenze
    Neue_Ganzzahl: bool = False # zuletzt wurde eine neue Ganzzahl gewählt
    while True:
        if Ganzzahl + Bruchteil < Untergrenze:
            Bruchteil = (Bruchteil / 10) + Bruchteil_Untergrenze
        elif Ganzzahl + Bruchteil > Obergrenze:
            if Anwendungen < 2:
                Bruchteil = (Bruchteil / 10) + Bruchteil_Untergrenze
                Anwendungen += 1
            elif not Neue_Ganzzahl:
                # neue Ganzzahl, der zuletzt berechnete Bruchteil bleibt
                Ganzzahl = Kleinste + (Ganzzahlen[Naechster_Index("Ganzzahl")] % (Groesste - Kleinste + 1))
                Anwendungen = 0
                Neue_Ganzzahl = True
            else:
                # die Summe liegt auch nach einer neuen Ganzzahl und zwei weiteren Anwendungen der
                # Formel noch über der Obergrenze: neuer Bruchteil aus der Gleitkomma-Tabelle
                Bruchteil = Bruchteile[Naechster_Index("Gleitkomma")]
                Anwendungen = 0
                Neue_Ganzzahl = False
        else:
            return Ganzzahl + Bruchteil

Anna: float = Zufallszahl_zwischen(5.0, 100.0)
print(str(Anna).replace(".", ","))
```

```cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include <type_traits>
#include <cmath>
#include <format>
#include <algorithm>

const int ANZAHL = 250001; // Einträge je Master-Tabelle

std::string Kommazahl(double Wert) {
    // kürzeste exakte Darstellung mit Dezimalkomma (REQ-SYN-18)
    std::string Text = std::format("{}", Wert);
    std::replace(Text.begin(), Text.end(), '.', ',');
    if (Text.find(',') == std::string::npos) {
        Text += ",0";
    }
    return Text;
}

// Die Funktionen bis Werte_Arrays führt der Kompiler beim Kompilieren aus; das erzeugte
// Programm enthält nur die beiden fertigen Werte-Arrays, nicht die Master-Tabellen (REQ-SEM-03).
const std::string KEIN_ARRAY = " Es konnte kein Array für die Zufallszahlen erzeugt werden.";

// größter Wert der Ganzzahl-Tabelle: 2^{255} - 1
const std::string GROESSTER_WERT = "57896044618658097711785492504343953926634992332820282019728792003956564819967";

// Ziffern mit optionalem Minus, optional Nachkommastellen nach Dezimalkomma oder Dezimalpunkt
// und optional ein Exponent mit e oder E (z. B. 5, 0,5, 1e3 oder 4.68e-06), in beiden Tabellen
bool Ist_Zahl(const std::string& Feld) {
    std::size_t Stelle = 0;
    auto Ziffern = [&]() {
        std::size_t Anfang = Stelle;
        while (Stelle < Feld.size() && Feld[Stelle] >= '0' && Feld[Stelle] <= '9') {
            Stelle += 1;
        }
        return Stelle > Anfang;
    };
    if (Stelle < Feld.size() && Feld[Stelle] == '-') {
        Stelle += 1;
    }
    if (!Ziffern()) {
        return false;
    }
    if (Stelle < Feld.size() && (Feld[Stelle] == ',' || Feld[Stelle] == '.')) {
        Stelle += 1;
        if (!Ziffern()) {
            return false;
        }
    }
    if (Stelle < Feld.size() && (Feld[Stelle] == 'e' || Feld[Stelle] == 'E')) {
        Stelle += 1;
        if (Stelle < Feld.size() && (Feld[Stelle] == '-' || Feld[Stelle] == '+')) {
            Stelle += 1;
        }
        if (!Ziffern()) {
            return false;
        }
    }
    return Stelle == Feld.size();
}

// Liefert die Ziffern einer Ganzzahl (mit Minus, Exponent ausgeschrieben); "" = keine Ganzzahl.
// Ganzzahl nach REQ-LEX-03: Nach dem Verschieben des Kommas um den Exponenten bleibt keine geschriebene
// Nachkommastelle übrig (1e3 -> 1000, 1.5e3 -> 1500); 0,5, 1,0, 1e-5 und 1,55e1 sind Kommazahlen.
std::string Ganzzahl_Ziffern(const std::string& Feld) {
    if (!Ist_Zahl(Feld)) {
        return "";
    }
    std::size_t Exponent_Stelle = Feld.find_first_of("eE");
    std::string Mantisse = Feld.substr(0, Exponent_Stelle);
    std::string Exponent_Text = Exponent_Stelle == std::string::npos ? "0" : Feld.substr(Exponent_Stelle + 1);
    std::size_t Trenner = Mantisse.find_first_of(",.");
    std::string Nachkomma = Trenner == std::string::npos ? "" : Mantisse.substr(Trenner + 1);
    bool Negativ = Exponent_Text[0] == '-';
    std::size_t Anfang = Exponent_Text.find_first_not_of("+-0");
    std::string Exponent_Ziffern = Anfang == std::string::npos ? "" : Exponent_Text.substr(Anfang);
    // mehr als 100 angehängte Nullen ändern nichts: Die Zahl ist dann 0 oder liegt außerhalb jedes Bereichs
    std::size_t Exponent = Exponent_Ziffern.size() > 3 ? 1000 : static_cast<std::size_t>(std::atoi(("0" + Exponent_Ziffern).c_str()));
    if ((Negativ && Exponent > 0) || Nachkomma.size() > Exponent) {
        return "";
    }
    return Mantisse.substr(0, Trenner) + Nachkomma + std::string(std::min<std::size_t>(Exponent - Nachkomma.size(), 100), '0');
}

// Wert einer Kommazahl mit Dezimalkomma oder Dezimalpunkt
double Kommazahl_Wert(std::string Feld) {
    for (char& Zeichen : Feld) {
        if (Zeichen == ',') {
            Zeichen = '.';
        }
    }
    return std::strtod(Feld.c_str(), nullptr);
}

// Zeichen außerhalb von ASCII zählen hier als Buchstaben
bool Hat_Buchstaben(const std::string& Feld) {
    for (unsigned char Zeichen : Feld) {
        if (std::isalpha(Zeichen) || Zeichen > 127) {
            return true;
        }
    }
    return false;
}

// prüft 0 <= Feld <= Groesste an den Ziffern, damit auch sehr lange Zahlen geprüft werden können
bool Ganzzahl_im_Bereich(const std::string& Feld, const std::string& Groesste) {
    std::size_t Anfang = Feld.find_first_not_of('-');
    Anfang = Feld.find_first_not_of('0', Anfang);
    std::string Ziffern = Anfang == std::string::npos ? "" : Feld.substr(Anfang);
    if (Feld[0] == '-') {
        return Ziffern == ""; // nur -0 liegt im Bereich
    }
    return Ziffern.size() < Groesste.size() || (Ziffern.size() == Groesste.size() && Ziffern <= Groesste);
}

std::vector<std::string> Spalten(const std::string& Zeile) {
    std::istringstream Strom(Zeile);
    std::vector<std::string> Felder;
    std::string Feld;
    while (Strom >> Feld) {
        Felder.push_back(Feld);
    }
    return Felder;
}

// Liefert das Ende der Meldung zum ersten Fehler der Zeile; "" = kein Fehler.
// Reihenfolge der Prüfung: Spalten, Buchstabe, Sonderzeichen, Kommazahl, Index außerhalb des Bereichs, Wert außerhalb des Bereichs.
std::string Zeilenfehler(const std::vector<std::string>& Felder, bool Kommazahl) {
    if (Felder.size() != 3) {
        return std::string("zu ") + (Felder.size() < 3 ? "wenige" : "viele") + " Spalten. Erwartet werden 3, vorhanden sind " + std::to_string(Felder.size()) + ".";
    }
    bool Buchstabe = false;
    bool Alles_Zahlen = true;
    for (const std::string& Feld : Felder) {
        if (!Ist_Zahl(Feld)) {
            Alles_Zahlen = false;
            Buchstabe = Buchstabe || Hat_Buchstaben(Feld);
        }
    }
    if (Buchstabe) {
        return "einen Buchstaben anstatt einer Zahl.";
    }
    if (!Alles_Zahlen) {
        return "ein Sonderzeichen anstatt einer Zahl.";
    }
    const std::string Namen[3] = {"Index", "Sprung-Index", "Wert"};
    for (std::size_t Spalte = 0; Spalte < 3; Spalte += 1) {
        if (Ganzzahl_Ziffern(Felder[Spalte]) == "" && !(Kommazahl && Spalte == 2)) {
            return "eine Kommazahl als " + Namen[Spalte] + ", erwartet wird jedoch eine Ganzzahl.";
        }
    }
    if (!Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), std::to_string(ANZAHL - 1)) || !Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[1]), std::to_string(ANZAHL - 1))) {
        return "einen Index außerhalb des zulässigen Bereichs von 0-250000.";
    }
    if (Kommazahl && !(Kommazahl_Wert(Felder[2]) > 0 && Kommazahl_Wert(Felder[2]) < 1)) {
        return "einen Wert außerhalb des zulässigen Bereichs. Der Wert muss größer als 0 und kleiner als 1 sein.";
    }
    if (!Kommazahl && !Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[2]), GROESSTER_WERT)) {
        return "einen Wert außerhalb des zulässigen Bereichs. Der Bereich geht von '0' bis '2^{255} - 1'.";
    }
    return "";
}

// Liefert die Meldungen: keine = kein Fehler, nur "leer" = die Tabelle ist leer.
// Reihenfolge der Prüfung: fehlt, nicht lesbar, leer, falsche Anzahl, fehlerhafte Zeilen, Zyklus.
// Bei falscher Anzahl werden auch die fehlerhaften Zeilen gemeldet.
// Die Ganzzahlen sind 256-Bit-Zahlen; für die Werte der Tabelle genügt hier long long.
template <typename Typ>
std::vector<std::string> Werte_Array(const std::string& Dateiname, std::vector<Typ>& Werte) {
    const bool Kommazahl = std::is_floating_point_v<Typ>;
    if (!std::filesystem::is_regular_file(Dateiname)) { // ein Verzeichnis zählt wie eine fehlende Tabelle
        return {"[FEHLER]: Die Mastertabelle '" + Dateiname + "' fehlt." + KEIN_ARRAY};
    }
    std::ifstream Tabelle(Dateiname);
    if (!Tabelle) { // Datei ist nicht lesbar
        return {"[FEHLER]: Die Mastertabelle '" + Dateiname + "' kann durch fehlende Leserechte nicht gelesen werden." + KEIN_ARRAY};
    }
    std::vector<std::string> Zeilen;
    std::string Zeile;
    int Eintraege = 0;
    while (std::getline(Tabelle, Zeile)) {
        Zeilen.push_back(Zeile);
        if (!Spalten(Zeile).empty()) {
            Eintraege += 1; // jede nicht leere Zeile ist ein Eintrag
        }
    }
    if (Eintraege == 0) {
        return {"leer"};
    }
    std::vector<std::string> Meldungen; // zuerst die Meldung zur Anzahl, dann je fehlerhafter Zeile eine Meldung
    if (Eintraege != ANZAHL) { // falsche Länge
        Meldungen.push_back("[FEHLER]: Die Mastertabelle '" + Dateiname + "' enthält " + std::to_string(Eintraege) + " Einträge, erwartet werden 250001 Einträge." + KEIN_ARRAY);
    }
    std::vector<int> Sprung(ANZAHL, 0);
    std::vector<Typ> Wert(ANZAHL, 0);
    std::vector<int> Erste_Zeile(ANZAHL, 0); // Zeile, in der ein Index zum ersten Mal steht; 0 = noch nicht
    for (std::size_t Nummer = 1; Nummer <= Zeilen.size(); Nummer += 1) { // Zeilennummern ab 1
        std::vector<std::string> Felder = Spalten(Zeilen[Nummer - 1]);
        if (Felder.empty()) {
            continue; // leere Zeile
        }
        std::string Fehler = Zeilenfehler(Felder, Kommazahl);
        int Index = -1; // -1 = die Zeile hat keinen gültigen Index
        if (Felder.size() == 3 && Ganzzahl_Ziffern(Felder[0]) != "" && Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), std::to_string(ANZAHL - 1))) {
            Index = std::atoi(Ganzzahl_Ziffern(Felder[0]).c_str());
            if (Erste_Zeile[Index] == 0) {
                Erste_Zeile[Index] = static_cast<int>(Nummer);
            } else if (Fehler == "") {
                Fehler = "den Index '" + Felder[0] + "', der schon in der Zeile '" + std::to_string(Erste_Zeile[Index]) + "' steht.";
            }
        }
        if (Fehler != "") {
            Meldungen.push_back("[FEHLER]: Die Mastertabelle '" + Dateiname + "' enthält in der Zeile '" + std::to_string(Nummer) + "' " + Fehler);
        } else {
            Wert[Index] = Kommazahl ? static_cast<Typ>(Kommazahl_Wert(Felder[2])) : static_cast<Typ>(std::strtoll(Ganzzahl_Ziffern(Felder[2]).c_str(), nullptr, 10));
            Sprung[Index] = std::atoi(Ganzzahl_Ziffern(Felder[1]).c_str());
        }
    }
    if (!Meldungen.empty()) {
        return Meldungen; // der Zyklus wird nur geprüft, wenn die Anzahl stimmt und keine Zeile fehlerhaft ist
    }
    int Startindex = static_cast<int>(std::time(nullptr) % ANZAHL); // zeitabhängiger Startindex
    std::vector<int> Besucht(ANZAHL, -1); // Hilfsarray: -1 = noch nicht besucht
    int Index = Startindex;
    while (Besucht[Index] == -1) {
        Besucht[Index] = static_cast<int>(Werte.size());
        Werte.push_back(Wert[Index]);
        Index = Sprung[Index]; // weiter zum Sprung-Index
    }
    if (Index != Startindex || Werte.size() != static_cast<std::size_t>(ANZAHL)) {
        return {"[FEHLER]: Die Mastertabelle '" + Dateiname + "' enthält mehr als nur einen Zyklus, erwartet wird jedoch nur ein Zyklus durch alle Einträge."};
    }
    return {};
}

std::vector<long long> Ganzzahlen;
std::vector<double> Bruchteile;

// immer beide Werte-Arrays, auch wenn das Programm nur eines verwendet; beide Tabellen werden geprüft
bool Werte_Arrays() {
    const std::string Dateinamen[2] = {"Mastertabelle_Ganzzahl.txt", "Mastertabelle_Gleitkommazahl.txt"};
    std::vector<std::string> Fehler[2] = {Werte_Array(Dateinamen[0], Ganzzahlen), Werte_Array(Dateinamen[1], Bruchteile)};
    const std::vector<std::string> Leer = {"leer"};
    if (Fehler[0] == Leer && Fehler[1] == Leer) {
        std::cerr << "[FEHLER]: Die Dateien für die Zufallszahlen sind leer." << std::endl;
        std::exit(1); // Fehler beim Kompilieren
    }
    for (int Nummer = 0; Nummer < 2; Nummer += 1) {
        if (Fehler[Nummer] == Leer) {
            Fehler[Nummer] = {"[FEHLER]: Die Mastertabelle '" + Dateinamen[Nummer] + "' für die Zufallszahlen ist leer."};
        }
        for (const std::string& Meldung : Fehler[Nummer]) {
            std::cerr << Meldung << std::endl;
        }
    }
    if (!Fehler[0].empty() || !Fehler[1].empty()) {
        std::exit(1); // Fehler beim Kompilieren
    }
    return true;
}

const bool Werte_Arrays_erzeugt = Werte_Arrays();
// je Werte-Array ein eigener Zähler; -1 = noch kein Wert aus diesem Array gelesen
int Zaehler_Ganzzahl = -1;
int Zaehler_Gleitkomma = -1;

int Naechster_Index(int& Zaehler) {
    if (Zaehler == -1) {
        Zaehler = static_cast<int>(std::time(nullptr) % ANZAHL); // erster Wert: Index aus der Systemzeit
    } else if (Zaehler == ANZAHL - 1) {
        Zaehler = 0; // nach dem Index 250 000 geht es bei 0 weiter
    } else {
        Zaehler += 1;
    }
    return Zaehler;
}

double Zufallszahl_zwischen(double A, double B) {
    double Untergrenze = std::nextafter(A, B); // A + 10^{-70}, hier angenähert
    double Obergrenze = std::nextafter(B, A); // B - 10^{-70}, hier angenähert
    long long Kleinste = static_cast<long long>(std::floor(Untergrenze)); // ganzzahliger Teil des Bereichs
    long long Groesste = static_cast<long long>(std::ceil(B)) - 1; // eine ganzzahlige Obergrenze gehört nicht dazu
    double Bruchteil_Untergrenze = Untergrenze - Kleinste;

    long long Ganzzahl = Kleinste + (Ganzzahlen[Naechster_Index(Zaehler_Ganzzahl)] % (Groesste - Kleinste + 1));
    double Bruchteil = Bruchteile[Naechster_Index(Zaehler_Gleitkomma)]; // Wert im Intervall (0, 1)
    int Anwendungen = 0; // Anwendungen der Formel an der Obergrenze
    bool Neue_Ganzzahl = false; // zuletzt wurde eine neue Ganzzahl gewählt
    while (true) {
        if (Ganzzahl + Bruchteil < Untergrenze) {
            Bruchteil = (Bruchteil / 10) + Bruchteil_Untergrenze;
        } else if (Ganzzahl + Bruchteil > Obergrenze) {
            if (Anwendungen < 2) {
                Bruchteil = (Bruchteil / 10) + Bruchteil_Untergrenze;
                Anwendungen += 1;
            } else if (!Neue_Ganzzahl) {
                // neue Ganzzahl, der zuletzt berechnete Bruchteil bleibt
                Ganzzahl = Kleinste + (Ganzzahlen[Naechster_Index(Zaehler_Ganzzahl)] % (Groesste - Kleinste + 1));
                Anwendungen = 0;
                Neue_Ganzzahl = true;
            } else {
                // die Summe liegt auch nach einer neuen Ganzzahl und zwei weiteren Anwendungen der
                // Formel noch über der Obergrenze: neuer Bruchteil aus der Gleitkomma-Tabelle
                Bruchteil = Bruchteile[Naechster_Index(Zaehler_Gleitkomma)];
                Anwendungen = 0;
                Neue_Ganzzahl = false;
            }
        } else {
            return Ganzzahl + Bruchteil;
        }
    }
}

int main() {
    double Anna = Zufallszahl_zwischen(5.0, 100.0);
    std::cout << Kommazahl(Anna) << std::endl;
    return 0;
}
```

### Beispiel 33
> Zufälliges Element im Indexbereich `[0, 4]` (REQ-SEM-03). Generator wie in Beispiel 31: Die Äquivalente bilden einen Wert des Werte-Arrays der Ganzzahl-Tabelle (mit dem Zähler der Ganzzahl-Tabelle) mit der Bereichsabbildung für Ganzzahlen auf den Indexbereich ab. Die Liste ist beim Kompilieren bekannt und nicht leer; für eine leere Liste gelten die Meldungen aus REQ-SEM-03.

```text
"Äpfel", "Bananen", "Erdbeeren", "Orangen" und "Trauben" sind Obst.
Der Verkäufer wählt ein Obst aus.
Das Programm endet hier.
```

```python
import os
import re
import sys
import time

ANZAHL: int = 250001 # Einträge je Master-Tabelle

# Die Funktionen bis Werte_Arrays führt der Kompiler beim Kompilieren aus; das erzeugte
# Programm enthält nur die beiden fertigen Werte-Arrays, nicht die Master-Tabellen (REQ-SEM-03).
KEIN_ARRAY: str = " Es konnte kein Array für die Zufallszahlen erzeugt werden."

GROESSTER_WERT: str = str(2 ** 255 - 1) # größter Wert der Ganzzahl-Tabelle

ZAHL_MUSTER: str = r"(-?)([0-9]+)(?:[,.]([0-9]+))?(?:[eE]([-+]?[0-9]+))?"

def Ist_Zahl(Feld: str) -> bool:
    # Ziffern mit optionalem Minus, optional Nachkommastellen nach Dezimalkomma oder Dezimalpunkt
    # und optional ein Exponent mit e oder E (z. B. 5, 0,5, 1e3 oder 4.68e-06), in beiden Tabellen
    return re.fullmatch(ZAHL_MUSTER, Feld) is not None

def Ganzzahl_Ziffern(Feld: str) -> str:
    # liefert die Ziffern einer Ganzzahl (mit Minus, Exponent ausgeschrieben); "" = keine Ganzzahl
    # Ganzzahl nach REQ-LEX-03: Nach dem Verschieben des Kommas um den Exponenten bleibt keine geschriebene
    # Nachkommastelle übrig (1e3 -> 1000, 1.5e3 -> 1500); 0,5, 1,0, 1e-5 und 1,55e1 sind Kommazahlen
    Treffer = re.fullmatch(ZAHL_MUSTER, Feld)
    if Treffer is None:
        return ""
    Nachkomma: str = Treffer.group(3) or ""
    Exponent: int = int(Treffer.group(4) or "0")
    if len(Nachkomma) > Exponent:
        return ""
    # mehr als 100 angehängte Nullen ändern nichts: Die Zahl ist dann 0 oder liegt außerhalb jedes Bereichs
    return Treffer.group(1) + Treffer.group(2) + Nachkomma + "0" * min(Exponent - len(Nachkomma), 100)

def Kommazahl_Wert(Feld: str) -> float:
    return float(Feld.replace(",", ".")) # Dezimalkomma oder Dezimalpunkt

def Hat_Buchstaben(Feld: str) -> bool:
    # Zeichen außerhalb von ASCII zählen hier als Buchstaben
    return any(Zeichen.isalpha() or not Zeichen.isascii() for Zeichen in Feld)

def Ganzzahl_im_Bereich(Feld: str, Groesste: str) -> bool:
    # prüft 0 <= Feld <= Groesste an den Ziffern, damit auch sehr lange Zahlen geprüft werden können
    Ziffern: str = Feld.lstrip("-").lstrip("0")
    if Feld.startswith("-"):
        return Ziffern == "" # nur -0 liegt im Bereich
    return len(Ziffern) < len(Groesste) or (len(Ziffern) == len(Groesste) and Ziffern <= Groesste)

def Zeilenfehler(Felder: list[str], Kommazahl: bool) -> str:
    # liefert das Ende der Meldung zum ersten Fehler der Zeile; "" = kein Fehler
    # Reihenfolge der Prüfung: Spalten, Buchstabe, Sonderzeichen, Kommazahl, Index außerhalb des Bereichs, Wert außerhalb des Bereichs
    if len(Felder) != 3:
        return f"zu {'wenige' if len(Felder) < 3 else 'viele'} Spalten. Erwartet werden 3, vorhanden sind {len(Felder)}."
    Keine_Zahlen: list[str] = [Feld for Feld in Felder if not Ist_Zahl(Feld)]
    if any(Hat_Buchstaben(Feld) for Feld in Keine_Zahlen):
        return "einen Buchstaben anstatt einer Zahl."
    if len(Keine_Zahlen) > 0:
        return "ein Sonderzeichen anstatt einer Zahl."
    for Spalte, Name in enumerate(("Index", "Sprung-Index", "Wert")):
        if Ganzzahl_Ziffern(Felder[Spalte]) == "" and not (Kommazahl and Spalte == 2):
            return f"eine Kommazahl als {Name}, erwartet wird jedoch eine Ganzzahl."
    if not (Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), str(ANZAHL - 1)) and Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[1]), str(ANZAHL - 1))):
        return "einen Index außerhalb des zulässigen Bereichs von 0-250000."
    if Kommazahl and not 0 < Kommazahl_Wert(Felder[2]) < 1:
        return "einen Wert außerhalb des zulässigen Bereichs. Der Wert muss größer als 0 und kleiner als 1 sein."
    if not Kommazahl and not Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[2]), GROESSTER_WERT):
        return "einen Wert außerhalb des zulässigen Bereichs. Der Bereich geht von '0' bis '2^{255} - 1'."
    return ""

def Werte_Array(Dateiname: str, Kommazahl: bool) -> tuple[list[str], list]:
    # liefert (Meldungen, Werte-Array); [] = kein Fehler, ["leer"] = die Tabelle ist leer
    # Reihenfolge der Prüfung: fehlt, nicht lesbar, leer, falsche Anzahl, fehlerhafte Zeilen, Zyklus
    # bei falscher Anzahl werden auch die fehlerhaften Zeilen gemeldet
    if not os.path.isfile(Dateiname): # ein Verzeichnis zählt wie eine fehlende Tabelle
        return [f"[FEHLER]: Die Mastertabelle '{Dateiname}' fehlt." + KEIN_ARRAY], []
    try:
        with open(Dateiname, encoding="utf-8", newline="\n") as Tabelle:
            Zeilen: list[str] = Tabelle.read().split("\n")
    except (OSError, ValueError): # Datei ist nicht lesbar
        return [f"[FEHLER]: Die Mastertabelle '{Dateiname}' kann durch fehlende Leserechte nicht gelesen werden." + KEIN_ARRAY], []
    Eintraege: int = sum(1 for Zeile in Zeilen if len(Zeile.split()) > 0) # jede nicht leere Zeile ist ein Eintrag
    if Eintraege == 0:
        return ["leer"], []
    Meldungen: list[str] = [] # zuerst die Meldung zur Anzahl, dann je fehlerhafter Zeile eine Meldung
    if Eintraege != ANZAHL: # falsche Länge
        Meldungen.append(f"[FEHLER]: Die Mastertabelle '{Dateiname}' enthält {Eintraege} Einträge, erwartet werden 250001 Einträge." + KEIN_ARRAY)
    Sprung: list[int] = [0] * ANZAHL
    Wert: list = [0] * ANZAHL
    Erste_Zeile: list[int] = [0] * ANZAHL # Zeile, in der ein Index zum ersten Mal steht; 0 = noch nicht
    for Nummer, Zeile in enumerate(Zeilen, 1): # Zeilennummern ab 1
        Felder: list[str] = Zeile.split()
        if len(Felder) == 0:
            continue # leere Zeile
        Fehler: str = Zeilenfehler(Felder, Kommazahl)
        Index: int = -1 # -1 = die Zeile hat keinen gültigen Index
        if len(Felder) == 3 and Ganzzahl_Ziffern(Felder[0]) != "" and Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), str(ANZAHL - 1)):
            Index = int(Ganzzahl_Ziffern(Felder[0]))
            if Erste_Zeile[Index] == 0:
                Erste_Zeile[Index] = Nummer
            elif Fehler == "":
                Fehler = f"den Index '{Felder[0]}', der schon in der Zeile '{Erste_Zeile[Index]}' steht."
        if Fehler != "":
            Meldungen.append(f"[FEHLER]: Die Mastertabelle '{Dateiname}' enthält in der Zeile '{Nummer}' " + Fehler)
        else:
            Wert[Index] = Kommazahl_Wert(Felder[2]) if Kommazahl else int(Ganzzahl_Ziffern(Felder[2]))
            Sprung[Index] = int(Ganzzahl_Ziffern(Felder[1]))
    if len(Meldungen) > 0:
        return Meldungen, [] # der Zyklus wird nur geprüft, wenn die Anzahl stimmt und keine Zeile fehlerhaft ist
    Startindex: int = int(time.time()) % ANZAHL # zeitabhängiger Startindex
    Besucht: list[int] = [-1] * ANZAHL # Hilfsarray: -1 = noch nicht besucht
    Werte: list = []
    Index = Startindex
    while Besucht[Index] == -1:
        Besucht[Index] = len(Werte)
        Werte.append(Wert[Index])
        Index = Sprung[Index] # weiter zum Sprung-Index
    if Index != Startindex or len(Werte) != ANZAHL:
        return [f"[FEHLER]: Die Mastertabelle '{Dateiname}' enthält mehr als nur einen Zyklus, erwartet wird jedoch nur ein Zyklus durch alle Einträge."], []
    return [], Werte

def Werte_Arrays() -> tuple[list[int], list[float]]:
    # immer beide Werte-Arrays, auch wenn das Programm nur eines verwendet; beide Tabellen werden geprüft
    Fehler_Ganzzahl, Ganzzahl_Werte = Werte_Array("Mastertabelle_Ganzzahl.txt", False)
    Fehler_Gleitkomma, Gleitkomma_Werte = Werte_Array("Mastertabelle_Gleitkommazahl.txt", True)
    if Fehler_Ganzzahl == ["leer"] and Fehler_Gleitkomma == ["leer"]:
        print("[FEHLER]: Die Dateien für die Zufallszahlen sind leer.", file=sys.stderr)
        sys.exit(1) # Fehler beim Kompilieren
    for Dateiname, Fehler in (("Mastertabelle_Ganzzahl.txt", Fehler_Ganzzahl), ("Mastertabelle_Gleitkommazahl.txt", Fehler_Gleitkomma)):
        if Fehler == ["leer"]:
            Fehler = [f"[FEHLER]: Die Mastertabelle '{Dateiname}' für die Zufallszahlen ist leer."]
        for Meldung in Fehler:
            print(Meldung, file=sys.stderr)
    if len(Fehler_Ganzzahl) > 0 or len(Fehler_Gleitkomma) > 0:
        sys.exit(1) # Fehler beim Kompilieren
    return Ganzzahl_Werte, Gleitkomma_Werte

Ganzzahlen, Bruchteile = Werte_Arrays()
# je Werte-Array ein eigener Zähler; -1 = noch kein Wert aus diesem Array gelesen
Zaehler: dict[str, int] = {"Ganzzahl": -1, "Gleitkomma": -1}

def Naechster_Index(Tabelle: str) -> int:
    if Zaehler[Tabelle] == -1:
        Zaehler[Tabelle] = int(time.time()) % ANZAHL # erster Wert: Index aus der Systemzeit
    elif Zaehler[Tabelle] == ANZAHL - 1:
        Zaehler[Tabelle] = 0 # nach dem Index 250 000 geht es bei 0 weiter
    else:
        Zaehler[Tabelle] += 1
    return Zaehler[Tabelle]

Obst: list[str] = ["Äpfel", "Bananen", "Erdbeeren", "Orangen", "Trauben"]
# Indexbereich [0, 4]: min_eff + (r_int mod (max_eff - min_eff + 1))
Verkaeufer: str = Obst[(Ganzzahlen[Naechster_Index("Ganzzahl")] % (4 - 0 + 1))]
```

```cpp
#include <algorithm>
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include <type_traits>

const int ANZAHL = 250001; // Einträge je Master-Tabelle

// Die Funktionen bis Werte_Arrays führt der Kompiler beim Kompilieren aus; das erzeugte
// Programm enthält nur die beiden fertigen Werte-Arrays, nicht die Master-Tabellen (REQ-SEM-03).
const std::string KEIN_ARRAY = " Es konnte kein Array für die Zufallszahlen erzeugt werden.";

// größter Wert der Ganzzahl-Tabelle: 2^{255} - 1
const std::string GROESSTER_WERT = "57896044618658097711785492504343953926634992332820282019728792003956564819967";

// Ziffern mit optionalem Minus, optional Nachkommastellen nach Dezimalkomma oder Dezimalpunkt
// und optional ein Exponent mit e oder E (z. B. 5, 0,5, 1e3 oder 4.68e-06), in beiden Tabellen
bool Ist_Zahl(const std::string& Feld) {
    std::size_t Stelle = 0;
    auto Ziffern = [&]() {
        std::size_t Anfang = Stelle;
        while (Stelle < Feld.size() && Feld[Stelle] >= '0' && Feld[Stelle] <= '9') {
            Stelle += 1;
        }
        return Stelle > Anfang;
    };
    if (Stelle < Feld.size() && Feld[Stelle] == '-') {
        Stelle += 1;
    }
    if (!Ziffern()) {
        return false;
    }
    if (Stelle < Feld.size() && (Feld[Stelle] == ',' || Feld[Stelle] == '.')) {
        Stelle += 1;
        if (!Ziffern()) {
            return false;
        }
    }
    if (Stelle < Feld.size() && (Feld[Stelle] == 'e' || Feld[Stelle] == 'E')) {
        Stelle += 1;
        if (Stelle < Feld.size() && (Feld[Stelle] == '-' || Feld[Stelle] == '+')) {
            Stelle += 1;
        }
        if (!Ziffern()) {
            return false;
        }
    }
    return Stelle == Feld.size();
}

// Liefert die Ziffern einer Ganzzahl (mit Minus, Exponent ausgeschrieben); "" = keine Ganzzahl.
// Ganzzahl nach REQ-LEX-03: Nach dem Verschieben des Kommas um den Exponenten bleibt keine geschriebene
// Nachkommastelle übrig (1e3 -> 1000, 1.5e3 -> 1500); 0,5, 1,0, 1e-5 und 1,55e1 sind Kommazahlen.
std::string Ganzzahl_Ziffern(const std::string& Feld) {
    if (!Ist_Zahl(Feld)) {
        return "";
    }
    std::size_t Exponent_Stelle = Feld.find_first_of("eE");
    std::string Mantisse = Feld.substr(0, Exponent_Stelle);
    std::string Exponent_Text = Exponent_Stelle == std::string::npos ? "0" : Feld.substr(Exponent_Stelle + 1);
    std::size_t Trenner = Mantisse.find_first_of(",.");
    std::string Nachkomma = Trenner == std::string::npos ? "" : Mantisse.substr(Trenner + 1);
    bool Negativ = Exponent_Text[0] == '-';
    std::size_t Anfang = Exponent_Text.find_first_not_of("+-0");
    std::string Exponent_Ziffern = Anfang == std::string::npos ? "" : Exponent_Text.substr(Anfang);
    // mehr als 100 angehängte Nullen ändern nichts: Die Zahl ist dann 0 oder liegt außerhalb jedes Bereichs
    std::size_t Exponent = Exponent_Ziffern.size() > 3 ? 1000 : static_cast<std::size_t>(std::atoi(("0" + Exponent_Ziffern).c_str()));
    if ((Negativ && Exponent > 0) || Nachkomma.size() > Exponent) {
        return "";
    }
    return Mantisse.substr(0, Trenner) + Nachkomma + std::string(std::min<std::size_t>(Exponent - Nachkomma.size(), 100), '0');
}

// Wert einer Kommazahl mit Dezimalkomma oder Dezimalpunkt
double Kommazahl_Wert(std::string Feld) {
    for (char& Zeichen : Feld) {
        if (Zeichen == ',') {
            Zeichen = '.';
        }
    }
    return std::strtod(Feld.c_str(), nullptr);
}

// Zeichen außerhalb von ASCII zählen hier als Buchstaben
bool Hat_Buchstaben(const std::string& Feld) {
    for (unsigned char Zeichen : Feld) {
        if (std::isalpha(Zeichen) || Zeichen > 127) {
            return true;
        }
    }
    return false;
}

// prüft 0 <= Feld <= Groesste an den Ziffern, damit auch sehr lange Zahlen geprüft werden können
bool Ganzzahl_im_Bereich(const std::string& Feld, const std::string& Groesste) {
    std::size_t Anfang = Feld.find_first_not_of('-');
    Anfang = Feld.find_first_not_of('0', Anfang);
    std::string Ziffern = Anfang == std::string::npos ? "" : Feld.substr(Anfang);
    if (Feld[0] == '-') {
        return Ziffern == ""; // nur -0 liegt im Bereich
    }
    return Ziffern.size() < Groesste.size() || (Ziffern.size() == Groesste.size() && Ziffern <= Groesste);
}

std::vector<std::string> Spalten(const std::string& Zeile) {
    std::istringstream Strom(Zeile);
    std::vector<std::string> Felder;
    std::string Feld;
    while (Strom >> Feld) {
        Felder.push_back(Feld);
    }
    return Felder;
}

// Liefert das Ende der Meldung zum ersten Fehler der Zeile; "" = kein Fehler.
// Reihenfolge der Prüfung: Spalten, Buchstabe, Sonderzeichen, Kommazahl, Index außerhalb des Bereichs, Wert außerhalb des Bereichs.
std::string Zeilenfehler(const std::vector<std::string>& Felder, bool Kommazahl) {
    if (Felder.size() != 3) {
        return std::string("zu ") + (Felder.size() < 3 ? "wenige" : "viele") + " Spalten. Erwartet werden 3, vorhanden sind " + std::to_string(Felder.size()) + ".";
    }
    bool Buchstabe = false;
    bool Alles_Zahlen = true;
    for (const std::string& Feld : Felder) {
        if (!Ist_Zahl(Feld)) {
            Alles_Zahlen = false;
            Buchstabe = Buchstabe || Hat_Buchstaben(Feld);
        }
    }
    if (Buchstabe) {
        return "einen Buchstaben anstatt einer Zahl.";
    }
    if (!Alles_Zahlen) {
        return "ein Sonderzeichen anstatt einer Zahl.";
    }
    const std::string Namen[3] = {"Index", "Sprung-Index", "Wert"};
    for (std::size_t Spalte = 0; Spalte < 3; Spalte += 1) {
        if (Ganzzahl_Ziffern(Felder[Spalte]) == "" && !(Kommazahl && Spalte == 2)) {
            return "eine Kommazahl als " + Namen[Spalte] + ", erwartet wird jedoch eine Ganzzahl.";
        }
    }
    if (!Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), std::to_string(ANZAHL - 1)) || !Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[1]), std::to_string(ANZAHL - 1))) {
        return "einen Index außerhalb des zulässigen Bereichs von 0-250000.";
    }
    if (Kommazahl && !(Kommazahl_Wert(Felder[2]) > 0 && Kommazahl_Wert(Felder[2]) < 1)) {
        return "einen Wert außerhalb des zulässigen Bereichs. Der Wert muss größer als 0 und kleiner als 1 sein.";
    }
    if (!Kommazahl && !Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[2]), GROESSTER_WERT)) {
        return "einen Wert außerhalb des zulässigen Bereichs. Der Bereich geht von '0' bis '2^{255} - 1'.";
    }
    return "";
}

// Liefert die Meldungen: keine = kein Fehler, nur "leer" = die Tabelle ist leer.
// Reihenfolge der Prüfung: fehlt, nicht lesbar, leer, falsche Anzahl, fehlerhafte Zeilen, Zyklus.
// Bei falscher Anzahl werden auch die fehlerhaften Zeilen gemeldet.
// Die Ganzzahlen sind 256-Bit-Zahlen; für die Werte der Tabelle genügt hier long long.
template <typename Typ>
std::vector<std::string> Werte_Array(const std::string& Dateiname, std::vector<Typ>& Werte) {
    const bool Kommazahl = std::is_floating_point_v<Typ>;
    if (!std::filesystem::is_regular_file(Dateiname)) { // ein Verzeichnis zählt wie eine fehlende Tabelle
        return {"[FEHLER]: Die Mastertabelle '" + Dateiname + "' fehlt." + KEIN_ARRAY};
    }
    std::ifstream Tabelle(Dateiname);
    if (!Tabelle) { // Datei ist nicht lesbar
        return {"[FEHLER]: Die Mastertabelle '" + Dateiname + "' kann durch fehlende Leserechte nicht gelesen werden." + KEIN_ARRAY};
    }
    std::vector<std::string> Zeilen;
    std::string Zeile;
    int Eintraege = 0;
    while (std::getline(Tabelle, Zeile)) {
        Zeilen.push_back(Zeile);
        if (!Spalten(Zeile).empty()) {
            Eintraege += 1; // jede nicht leere Zeile ist ein Eintrag
        }
    }
    if (Eintraege == 0) {
        return {"leer"};
    }
    std::vector<std::string> Meldungen; // zuerst die Meldung zur Anzahl, dann je fehlerhafter Zeile eine Meldung
    if (Eintraege != ANZAHL) { // falsche Länge
        Meldungen.push_back("[FEHLER]: Die Mastertabelle '" + Dateiname + "' enthält " + std::to_string(Eintraege) + " Einträge, erwartet werden 250001 Einträge." + KEIN_ARRAY);
    }
    std::vector<int> Sprung(ANZAHL, 0);
    std::vector<Typ> Wert(ANZAHL, 0);
    std::vector<int> Erste_Zeile(ANZAHL, 0); // Zeile, in der ein Index zum ersten Mal steht; 0 = noch nicht
    for (std::size_t Nummer = 1; Nummer <= Zeilen.size(); Nummer += 1) { // Zeilennummern ab 1
        std::vector<std::string> Felder = Spalten(Zeilen[Nummer - 1]);
        if (Felder.empty()) {
            continue; // leere Zeile
        }
        std::string Fehler = Zeilenfehler(Felder, Kommazahl);
        int Index = -1; // -1 = die Zeile hat keinen gültigen Index
        if (Felder.size() == 3 && Ganzzahl_Ziffern(Felder[0]) != "" && Ganzzahl_im_Bereich(Ganzzahl_Ziffern(Felder[0]), std::to_string(ANZAHL - 1))) {
            Index = std::atoi(Ganzzahl_Ziffern(Felder[0]).c_str());
            if (Erste_Zeile[Index] == 0) {
                Erste_Zeile[Index] = static_cast<int>(Nummer);
            } else if (Fehler == "") {
                Fehler = "den Index '" + Felder[0] + "', der schon in der Zeile '" + std::to_string(Erste_Zeile[Index]) + "' steht.";
            }
        }
        if (Fehler != "") {
            Meldungen.push_back("[FEHLER]: Die Mastertabelle '" + Dateiname + "' enthält in der Zeile '" + std::to_string(Nummer) + "' " + Fehler);
        } else {
            Wert[Index] = Kommazahl ? static_cast<Typ>(Kommazahl_Wert(Felder[2])) : static_cast<Typ>(std::strtoll(Ganzzahl_Ziffern(Felder[2]).c_str(), nullptr, 10));
            Sprung[Index] = std::atoi(Ganzzahl_Ziffern(Felder[1]).c_str());
        }
    }
    if (!Meldungen.empty()) {
        return Meldungen; // der Zyklus wird nur geprüft, wenn die Anzahl stimmt und keine Zeile fehlerhaft ist
    }
    int Startindex = static_cast<int>(std::time(nullptr) % ANZAHL); // zeitabhängiger Startindex
    std::vector<int> Besucht(ANZAHL, -1); // Hilfsarray: -1 = noch nicht besucht
    int Index = Startindex;
    while (Besucht[Index] == -1) {
        Besucht[Index] = static_cast<int>(Werte.size());
        Werte.push_back(Wert[Index]);
        Index = Sprung[Index]; // weiter zum Sprung-Index
    }
    if (Index != Startindex || Werte.size() != static_cast<std::size_t>(ANZAHL)) {
        return {"[FEHLER]: Die Mastertabelle '" + Dateiname + "' enthält mehr als nur einen Zyklus, erwartet wird jedoch nur ein Zyklus durch alle Einträge."};
    }
    return {};
}

std::vector<long long> Ganzzahlen;
std::vector<double> Bruchteile;

// immer beide Werte-Arrays, auch wenn das Programm nur eines verwendet; beide Tabellen werden geprüft
bool Werte_Arrays() {
    const std::string Dateinamen[2] = {"Mastertabelle_Ganzzahl.txt", "Mastertabelle_Gleitkommazahl.txt"};
    std::vector<std::string> Fehler[2] = {Werte_Array(Dateinamen[0], Ganzzahlen), Werte_Array(Dateinamen[1], Bruchteile)};
    const std::vector<std::string> Leer = {"leer"};
    if (Fehler[0] == Leer && Fehler[1] == Leer) {
        std::cerr << "[FEHLER]: Die Dateien für die Zufallszahlen sind leer." << std::endl;
        std::exit(1); // Fehler beim Kompilieren
    }
    for (int Nummer = 0; Nummer < 2; Nummer += 1) {
        if (Fehler[Nummer] == Leer) {
            Fehler[Nummer] = {"[FEHLER]: Die Mastertabelle '" + Dateinamen[Nummer] + "' für die Zufallszahlen ist leer."};
        }
        for (const std::string& Meldung : Fehler[Nummer]) {
            std::cerr << Meldung << std::endl;
        }
    }
    if (!Fehler[0].empty() || !Fehler[1].empty()) {
        std::exit(1); // Fehler beim Kompilieren
    }
    return true;
}

const bool Werte_Arrays_erzeugt = Werte_Arrays();
// je Werte-Array ein eigener Zähler; -1 = noch kein Wert aus diesem Array gelesen
int Zaehler_Ganzzahl = -1;
int Zaehler_Gleitkomma = -1;

int Naechster_Index(int& Zaehler) {
    if (Zaehler == -1) {
        Zaehler = static_cast<int>(std::time(nullptr) % ANZAHL); // erster Wert: Index aus der Systemzeit
    } else if (Zaehler == ANZAHL - 1) {
        Zaehler = 0; // nach dem Index 250 000 geht es bei 0 weiter
    } else {
        Zaehler += 1;
    }
    return Zaehler;
}

int main() {
    std::vector<std::string> Obst = {"Äpfel", "Bananen", "Erdbeeren", "Orangen", "Trauben"};
    // Indexbereich [0, 4]: min_eff + (r_int mod (max_eff - min_eff + 1))
    std::string Verkaeufer = Obst[0 + static_cast<int>(Ganzzahlen[Naechster_Index(Zaehler_Ganzzahl)] % (4 - 0 + 1))];
    return 0;
}
```

### Beispiel 34
```text
Flurina ist 20.

Flurina wird nun der Wert "Apfel" übergeben.
Das Programm endet hier.
```

```python
Flurina: int = 20

Flurina = 0
for c in "Apfel":
    if len(list(c.encode('utf-8'))) == 1:
        Flurina += c.encode('utf-8')[0]
    elif len(list(c.encode('utf-8'))) == 2:
        Flurina += c.encode('utf-8')[0] + c.encode('utf-8')[1]
    elif  len(list(c.encode('utf-8'))) == 3:
        Flurina += c.encode('utf-8')[0] + c.encode('utf-8')[1] + c.encode('utf-8')[2]
    else:
        Flurina += c.encode('utf-8')[0] + c.encode('utf-8')[1] + c.encode('utf-8')[2] + c.encode('utf-8')[3]
```

Hier hab ich mal nur den Python Code zur Veranschaulichung für diese Funktionalität verwendet, da es hier primär um die Veranschaulichung der Funktionalität geht anstatt um ein Äquvalent in beiden Programmiersprachen.

Die leere Zeile im Code ist für die Veranschaulichung hinzugefügt worden, damit man einfacher sieht, was zusammengehört.

### Beispiel 35
```text
Anna hat den Wert 55 und Paula hat den Wert 26.
Wenn Anna größer als Paula ist, dann sagt Anna ihren Wert.
Das Programm endet hier.
```

```python
Anna: int = 55
Paula: int = 26
if Anna > Paula:
    print(Anna)
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Paula = 26;
    if(Anna > Paula) {
        std::cout << Anna << std::endl;
    }
    return 0;
}
```

### Beispiel 36
> `die zwei` bezieht sich auf `Anna` und `Paula` aus der Bedingung desselben Satzes (REQ-LEX-09). Der Text wird einmal ausgegeben, wie in den Äquivalenten; `sagen` ist die Pluralform von `sagt`. Text-Ausgaben stehen mit Doppelpunkt vor dem Anführungszeichen.

```text
Anna hat den Wert 55 und Paula hat den Wert 26.
Wenn Anna größer als Paula ist, dann sagt Anna ihren Wert, sonst sagt Paula ihren Wert, falls Anna kleiner ist.
Falls Anna und Paula gleich groß sind, sagen die zwei: "Wir sind gleich groß.".
Das Programm endet hier.
```

```python
Anna: int = 55
Paula: int = 26
if Anna > Paula:
    print(Anna)
elif Anna < Paula:
    print(Paula)
if Anna == Paula:
    print(f"Wir sind gleich groß.")
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Paula = 26;
    if(Anna > Paula) {
        std::cout << Anna << std::endl;
    }
    else if(Anna < Paula) {
        std::cout << Paula << std::endl;
    }
    if(Anna == Paula) {
        std::cout << "Wir sind gleich groß." << std::endl;
    }
    return 0;
}
```

### Beispiel 37
> Jede Ausgabe endet mit einem Zeilenumbruch (REQ-SYN-18); im C++-Äquivalent daher `std::cout … << std::endl` statt `printf`.

```text
Anna hat den Wert 55.
Paula hat den Wert 55.
Auto hat den Wert 26.
Bus hat den Wert 26.

Falls Anna gleich Paula ist und das Auto den gleichen Wert wie der Bus hat, dann sagt Anna: "gleich".
Das Programm endet hier.
```

```python
Anna: int = 55
Paula: int = 55
Auto: int = 26
Bus: int = 26

if Anna == Paula and Auto == Bus:
    print("gleich")
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Paula = 55;
    int Auto = 26;
    int Bus =26;

    if(Anna == Paula && Auto == Bus) {
        std::cout << "gleich" << std::endl;
    }
    return 0;
}    
```

### Beispiel 38
> Jede Ausgabe endet mit einem Zeilenumbruch (REQ-SYN-18); im C++-Äquivalent daher `std::cout … << std::endl` statt `printf`.

```text
Anna hat den Wert 55. Bus hat den Wert 26.
Wenn Anna ungleich Bus ist, sagt Anna: "ungleich".
Das Programm endet hier.
```

```python
Anna: int = 55
Bus: int = 26

if Anna != Bus:
    print("ungleich")
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Bus =26;

    if(Anna != Bus) {
        std::cout << "ungleich" << std::endl;
    }
    return 0;
}    
```

### Beispiel 39
> Jede Ausgabe endet mit einem Zeilenumbruch (REQ-SYN-18); im C++-Äquivalent daher `std::cout … << std::endl` statt `printf`.

```text
Anna hat den Wert 55.
Auto hat den Wert 26.
Bus besitzt den Wert 26.

Wenn Anna gleich groß ist wie der Bus, oder der Bus gleich groß ist wie das Auto, dann sagt Anna: "stimmt".
Das Programm endet hier.
```

```python
Anna: int = 55
Auto: int = 26
Bus: int = 26

if Anna == Bus or Bus == Auto:
    print("stimmt")
```

```cpp
#include <iostream>

int main() {
    int Anna = 55;
    int Auto = 26;
    int Bus =26;

    if(Anna == Bus || Bus == Auto) {
        std::cout << "stimmt" << std::endl;
    }
    return 0;
}    
```

### Beispiel 40
> Nicht beschriebene Felder enthalten den leeren String `""` mit der Länge 0 (REQ-SYN-01, REQ-SYN-12).

```text
Ein Spielbrett besteht aus 3 * 3 Feldern, wo Zeichenketten/Text hineingeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird "Apfel" hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird "Birne" hineingeschrieben.
Das Programm endet hier.
```

```cpp
#include <string>

int main() {
    std::string Spielbrett[3][3];
    Spielbrett[0][0] = "Apfel";
    Spielbrett[1][2] = "Birne";
    return 0;
}
```

### Beispiel 41
> Speichern von `1,25` in `Flurina` (`int`): Rundung zur geraden Zahl ergibt `1`, mit der Warnung `Es wird versucht, '1,25' in die Ganzzahlvariable 'Flurina' zu speichern. Es wird der Wert '1' in die Variable gespeichert.` beim Kompilieren (REQ-SYN-02); `<Flurina>` gibt `1` aus. Die Frage in den Äquivalenten ist an den Text angepasst. `berechnet den Quotienten von Gelgia und Flurina aus` ist gültig (REQ-SYN-14). Bei Division durch 0: Exit-Code `8`, Meldung `[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen.` auf stderr (REQ-SEM-06).

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Um welchen Faktor bin ich älter/schwerer/etc als du?".

Flurina berechnet den Quotienten von Gelgia und Flurina aus und merkt sich das Ergebnis.

Flurina antwortet: "Du bist um den Faktor <Flurina> älter/schwerer/etc als ich.".
Das Programm endet hier.
```

```python
import sys

Flurina: int = 20
Gelgia: int = 25
print(f"Um welchen Faktor bin ich älter/schwerer/etc als du?")

if Flurina != 0:
    Flurina = round(Gelgia / Flurina) # round() rundet zur geraden Zahl
else:
    print("[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen.", file=sys.stderr)
    sys.exit(8)

print(f"Du bist um den Faktor {Flurina} älter/schwerer/etc als ich.")
```

```cpp
#include <iostream>
#include <cmath>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Um welchen Faktor bin ich älter/schwerer/etc als du?" << std::endl;

    if(Flurina != 0) {
        Flurina = static_cast<int>(std::nearbyint(Gelgia / (Flurina * 1.0))); // rundet zur geraden Zahl
    }
    else {
        std::cerr << "[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen." << std::endl;
        return 8;
    }

    std::cout << "Du bist um den Faktor " << Flurina << " älter/schwerer/etc als ich." << std::endl;
    return 0;
}
```

### Beispiel 42
> `25 / 25 = 1,0` wird in `Flurina` (`int`) gespeichert (REQ-SYN-02). Bei Division durch 0: Exit-Code `8`, Meldung `[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen.` auf stderr (REQ-SEM-06). `addiert` steht ohne `zusammen` (REQ-SYN-14).

```text
Flurina ist 20.
Gelgia ist 25.
Emma besitzt den Wert 5.

Flurina addiert Emma und Flurina, und dividiert Gelgia durch diese Summe.
Das Programm endet hier.
```

```python
import sys

Flurina: int = 20
Gelgia: int = 25
Emma: int = 5

if (Emma + Flurina) != 0:
    Flurina = round(Gelgia / (Emma + Flurina)) # round() rundet zur geraden Zahl
else:
    print("[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen.", file=sys.stderr)
    sys.exit(8)

```

```cpp
#include <iostream>
#include <cmath>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    int Emma = 5;

    if((Emma + Flurina) != 0) {
        Flurina = static_cast<int>(std::nearbyint(Gelgia / ((Emma + Flurina) * 1.0))); // rundet zur geraden Zahl
    }
    else {
        std::cerr << "[LAUFZEITFEHLER]: Du hast versucht, durch 0 zu teilen." << std::endl;
        return 8;
    }
    return 0;
}
```

### Beispiel 43
> Bei `continue` wird `Anna` vor dem nächsten Durchlauf verringert (REQ-SEM-02); die Äquivalente sind angepasst. do-while-Schleife; für diesen Startwert ist die while-Schleife der Äquivalente gleichwertig.

```text
Anna ist 55.
Paula ist 90.
"Anna sagt ihren Wert. Wenn Anna 52 ist, wird dieser Schleifendurchgang übersprungen/abgebrochen. Paula sagt ihren Wert." solange Anna größer als 50 ist.
Das Programm endet hier.
```

```python
Anna: int = 55
Paula: int = 90
while Anna > 50:
    print(Anna)
    if Anna == 52:
        Anna -= 1
        continue
    print(Paula)
    Anna -= 1
```

```cpp
#include <iostream>
#include <stdexcept>

int main() {
    int Anna = 55;
    int Paula = 90;
    while(Anna > 50) {
        std::cout << Anna << std::endl;
        if(Anna == 52) {
            Anna--;
            continue;
        }
        std::cout << Paula << std::endl;
        Anna--;
    }
    return 0;
}
```
Bei `abgebrochen` wird bei `... dieser Schleifendurchgang abgebrochen.` zu continue.

### Beispiel 44
> Bei `break` wird `Anna` nicht verringert (REQ-SEM-02); nach der Schleife hat `Anna` den Wert 52.

```text
Anna ist 55.
Paula ist 90.
"Anna sagt ihren Wert. Wenn Anna 52 ist, wird diese Schleife übersprungen/abgebrochen. Paula sagt ihren Wert." solange Anna größer als 50 ist.
Das Programm endet hier.
```

```python
Anna: int = 55
Paula: int = 90
while Anna > 50:
    print(Anna)
    if Anna == 52:
        break
    print(Paula)
    Anna -= 1
```

```cpp
#include <iostream>
#include <stdexcept>

int main() {
    int Anna = 55;
    int Paula = 90;
    while(Anna > 50) {
        std::cout << Anna << std::endl;
        if(Anna == 52) {
            break;
        }
        std::cout << Paula << std::endl;
        Anna--;
    }
    return 0;
}
```
Bei `abgebrochen` wird bei `... diese Schleife abgebrochen.` zu break.

### Beispiel 45
> do-while-Schleife mit automatischer Verringerung um 1 (`größer als`, REQ-SEM-02).

```text
Anna hat den Wert 2.
"Anna verliert den Wert 2. Anna sagt ihren Wert.", solange Anna größer als 2 ist.
Das Programm endet hier.
```
```cpp
#include <iostream>
#include <stdexcept>

int main() {
    int Anna = 2;
    do {
        Anna -= 2;
        std::cout << Anna << std::endl;
        Anna--;
    } while(Anna > 2);
    return 0;
}
```
Python wurde hier nicht als Äquivalent angegeben, da eine do-while Schleife in Python etwas unübersichtlich ist.

### Beispiel 46
> Ein leerer Block, z. B. eine leere Funktionsdefinition wie hier, ist erlaubt und führt zu keiner Warnung (REQ-LEX-06a); es kann vorkommen, dass man diesen Block erst später ausarbeitet.

```text
Anna merkt sich: ''.
Das Programm endet hier.
```

```cpp
void Anna() {}
```

```python
def Anna():
    pass
```
