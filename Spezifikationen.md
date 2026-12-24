# Technische Projektspezifikation: Deutsch-Kompiler (Core Engine)

## 1. Einführung und Geltungsbereich

### 1.1 Versionierung und Kompatibilität

- **REQ-VER-01 (Semantische Versionierung):** Spezifikation, Sprachstandard (`.deu`) und Kompiler-Releases folgen **Semantic Versioning (`MAJOR.MINOR.PATCH`)**:
  - **MAJOR:** Breaking Changes an Grammatik (EBNF), Schlüsselwörtern, Typ-/Speichersemantik oder CLI-Flags.
  - **MINOR:** Rückwärtskompatible Erweiterungen (neue Sprachkonstrukte, zusätzliche Verben/Einheiten, neue Warnungen).
  - **PATCH:** Fehlerbehebungen, Klarstellungen in der Spezifikation und interne Optimierungen ohne Änderung der Sprache.
- **REQ-VER-02 (Startversion):** Der Kompiler startet mit der Version `0.1.0`. Die Version `1.0.0` wird vergeben, sobald drei vom Projektverantwortlichen geschriebene Referenzprogramme erfolgreich und korrekt kompiliert werden. Alle Beispiele aus Abschnitt 6 und die Plural-Subjekte (REQ-LEX-09) gehören zum Umfang vor `1.0.0`.

### 1.2 Begleitdokumente und Lesart

- `Fragen.txt` – Klärungsstand aller Fragen zur Spezifikation. Die Abschnitte **Follow-up-Fragen** enthalten die noch offenen Punkte (IDs `FF-xxx`).
- **Kennzeichnung offener Punkte:** Stellen dieser Spezifikation, die mit **(offen: FF-xxx)** markiert sind, sind noch nicht verbindlich und dürfen erst nach Beantwortung der genannten Follow-up-Frage umgesetzt werden.
- `Synonyme.md` – verbindliche Liste der zulässigen Alternativen (Synonyme) je Operation und der Wertnomen-Kategorien (REQ-LEX-08, REQ-SYN-10). Alle Phrasen der EBNF (Abschnitt 3.2) sind dort aufgeführt (FF-079). Alle Fragen sind derzeit geklärt (Stand Iteration 16).
- `Fehlermeldungen.md` – Dokumentation aller Fehler, Warnungen und Hinweise mit ihrer Bedeutung (NFR-03). Wird mit der Implementierung erstellt.
- `Mastertabelle_Ganzzahl.txt`, `Mastertabelle_Gleitkommazahl.txt` – Master-Tabellen des Zufallsgenerators (REQ-SEM-03). Sie werden bei der Installation als Textdateien mitgeliefert.
- Header-Datei der Fehlercodes – siehe NFR-04.

---

## 2. Präprozessierung & Datei-Validierung (Pre-Flight Pipeline)
Bevor der Lexer den Quelltext verarbeitet, durchläuft jede Eingabedatei eine strikte Validierungs-Pipeline.

**Compiler-Aufrufe:**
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

* REQ-CLI-01 (Reihenfolge der Dateien): Die erste übergebene Datei ist immer das Hauptprogramm. Alle weiteren Dateien sind Bibliotheken; ihre Reihenfolge auf der Kommandozeile ist nicht relevant.
  * Relative Pfade, die dem Kompiler auf der Kommandozeile übergeben werden (Hauptprogramm, Bibliotheken, `--Ziel`/`-z`), gelten ab dem Arbeitsverzeichnis, in dem der Kompiler aufgerufen wird.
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
  * Bei falschen oder fehlenden Argumenten endet der Kompiler mit dem Exit-Code `2` (CLI- und Aufruffehler, NFR-04).
  * Bei ausdrücklichem `--Hilfe`/`-h` liegt kein Fehler vor; der Kompiler endet mit dem Exit-Code `0`.
* REQ-CLI-04 (Versionsausgabe): `--Version` und `-v` geben ausschließlich die Versionsnummer in der Form `<Major Update>.<Minor Update>.<Bugfix>` aus.
* REQ-CLI-05 (Ausgabe): Der Kompiler erzeugt genau ein ausführbares Programm (in Version 1.0.0 keine Bibliotheken).
  * Name: standardmäßig der Dateiname des Hauptprogramms ohne Endung (`deutsch Hauptprogramm.deu Multiplikation.deu` → `Hauptprogramm`); änderbar mit `--Name`/`-n`.
  * Ort: standardmäßig das Verzeichnis, in dem der Kompiler aufgerufen wird; änderbar mit `--Ziel`/`-z`.

### 2.1 Dateiendungs-Prüfung & Modul-Reihenfolge
* REQ-FILE-01 (Endung .deu): Der Kompiler prüft, ob die Zieldatei die Dateiendung .deu besitzt. Die Groß-/Kleinschreibung der Endung ist irrelevant (`.deu`, `.DEU`, `.Deu` sind gültig).
* REQ-FILE-02 (Fallback für Fremdendungen): Besitzt eine Datei eine abweichende Endung oder keine Endung, wird geprüft, ob es sich um eine valide UTF-8-kodierte Textdatei handelt.
  * Ergebnis: Ausgabe der Warnung `[WARNUNG]: Die Datei besitzt nicht die Endung '.deu'.` (im Format von NFR-03) und Fortsetzung der Kompilierung.
* REQ-FILE-03 (Abhängigkeitsgraph): Über `Das Modul <Modulname> wird eingebunden.` bzw. `Das Modul <Modulname> wird aufgerufen.` (und die Synonyme aus `Synonyme.md`) definierte Abhängigkeiten werden über einen gerichteten Graphen (topologische Sortierung) in die korrekte Kompilierreihenfolge gebracht. Zyklen: REQ-MOD-10.

### 2.2 Integritäts- und Codierungsprüfung

* REQ-FILE-04 (Zeichenkodierung): Dateien, die nicht im UTF-8-Format vorliegen, brechen vor der Kompilierung ab – unabhängig von ihrer Endung. UTF-16, UTF-32 und andere Kodierungen gelten als falsche Codierung. Der Kompiler beendet sich ordnungsgemäß (alle geöffneten Dateien werden geschlossen) und gibt vorher eine Meldung mit dem Dateinamen aus.
  * Fehlerausgabe: Falsche Codierung (mit Dateinamen). Die Angabe der erkannten Codierung ist nicht vorgeschrieben. Text: `[FEHLER]: <Datei>: Die Datei ist nicht in UTF-8 codiert.` (Format für Meldungen ohne Stelle im Quelltext, NFR-03)
  * Das gilt für das Hauptprogramm und für jede übergebene Bibliothek, auch wenn sie von keiner anderen Datei eingebunden wird.
* REQ-FILE-05 (Mime-Type / Binärschutz): Die Binärprüfung erfolgt **vor** der UTF-8-Prüfung.
  * Geprüft werden die ersten 100 Bytes der Datei. Sie werden mit den gängigen Magic Bytes (Dateisignaturen) verglichen; jede Prüfung verwendet nur die dafür nötigen Bytes aus diesen 100 Bytes.
  * Passt eine Signatur, wird die Datei als falscher Dateityp abgewiesen und der Kompiler bricht sauber ab. Fehlerausgabe: `[FEHLER]: Falscher Dateityp.` (mit Dateinamen, NFR-03); die Angabe des erkannten Dateityps ist nicht vorgeschrieben.
  * Passt keine Signatur, wird die vollständige Datei auf gültiges UTF-8 geprüft (REQ-FILE-04) und danach als Ganzes geparst. Die ersten 100 Bytes dienen nur dem Vergleich mit den Magic Bytes; ein Anfangsstück der Datei wird nicht vorab geparst. `[FEHLER]: Falscher Dateityp.` gibt es nur, wenn die Magic Bytes passen.
  * Wird eine Klammer oder ein Anführungszeichen bis zum Dateiende nicht geschlossen, ist das ein Syntaxfehler an der Position der öffnenden Klammer bzw. des öffnenden Anführungszeichens (wie REQ-LEX-03). Enthält die Datei außerdem Zeichen, die es im Deutschen nicht gibt, werden beide Fehler gemeldet: der Fehler für jedes fremde Zeichen und der Syntaxfehler an der öffnenden Klammer.
  * Zeichen, die es im Deutschen nicht gibt (FF-118, FF-129): Außerhalb von Strings sind in der ganzen Datei nur die Buchstaben `A`–`Z`, `a`–`z`, `Ä`, `Ö`, `Ü`, `ä`, `ö`, `ü`, `ß`, `ẞ`, Ziffern, Satzzeichen, Leerraum und Währungssymbole erlaubt; innerhalb von Strings und in Anmerkungen (REQ-LEX-07) ist jedes Zeichen erlaubt (FF-133).
    * Erkennen die Magic Bytes einen anderen Dateityp, gilt `[FEHLER]: Falscher Dateityp.`; zeigt eine Byte Order Mark (BOM) für UTF-16 oder UTF-32 am Dateianfang schon vor der Prüfung, dass die Codierung falsch ist, gilt der Fehler aus REQ-FILE-04 (FF-129, FF-133; mit „Metadaten“ sind nur diese Byte Order Marks gemeint).
    * Bricht der Kompiler dadurch nicht ab, wird jedes andere Zeichen außerhalb von Strings und Anmerkungen als Fehler gemeldet, unabhängig von der übrigen Syntax der Datei; die Kompilierung wird verhindert. Text: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Zeichen '<Zeichen>' ist außerhalb eines Strings nicht erlaubt.` (NFR-03)
* REQ-FILE-06 (Byte Order Mark): Ein UTF-8-BOM wird akzeptiert und vor der weiteren Verarbeitung übersprungen.
* REQ-FILE-07 (Nicht vorhandene und unlesbare Dateien):
  * Eine übergebene Datei, die nicht existiert, ist ein Fehler – beim Hauptprogramm wie bei jeder Bibliothek, auch wenn die Bibliothek von keiner anderen Datei eingebunden wird. Dasselbe gilt, wenn statt einer Datei ein Verzeichnis übergeben wird. Der Fehler wird wie alle anderen Fehler gesammelt (NFR-03).
    * Fehlertext: `[FEHLER]: <Datei>: Die Datei fehlt.`
    * Wird die fehlende Datei von einer anderen Datei eingebunden (`Das Modul ... wird eingebunden.`), nennt der Text auch diese Datei: `[FEHLER]: <Datei>: Die Datei sollte in "<Dateiname der Datei, in der ihre Funktionen bzw. Strukturen verwendet werden>" verwendet werden, aber die Datei fehlt.`
    * `<Datei>` ist in beiden Texten der Dateiname der fehlenden Datei (Format für Meldungen ohne Stelle im Quelltext, NFR-03). „Verwendet“ bedeutet: Die Datei wird eingebunden.
  * Eine übergebene Datei, die wegen fehlender Leserechte nicht gelesen werden kann, ist ein Fehler – beim Hauptprogramm wie bei jeder Bibliothek, auch wenn die Bibliothek von keiner anderen Datei eingebunden wird: `[FEHLER]: <Datei>: Die Datei kann durch fehlende Leserechte nicht gelesen werden.`
  * Fehlende Schreibrechte auf Quelldateien (Hauptprogramm und Bibliotheken) werden ignoriert, da der Kompiler die Quelldateien nur liest (FF-098).
* REQ-FILE-08 (Leere Dateien):
  * Eine leere Bibliothek ist für sich kein Fehler. Ein Fehler entsteht erst, wenn auf eine Funktion oder Struktur verwiesen wird, die in dieser Datei existieren müsste. Allgemein gilt: Jeder Verweis auf eine nicht existierende Funktion oder Struktur ist ein Fehler.
  * Eine leere Bibliothek, die von keiner anderen Datei eingebunden wird, erzeugt eine Warnung; die Kompilierung wird fortgesetzt. Die Warnung nennt nur die Datei (Format für Meldungen ohne Stelle im Quelltext, NFR-03).
  * Ein leeres Hauptprogramm ist ein Fehler; es wird kein ausführbares Programm erzeugt. Der Fehler nennt nur die Datei (Format für Meldungen ohne Stelle im Quelltext, NFR-03).

### 2.3 Module und Bibliotheken

* REQ-MOD-01 (Modulname): Der Modulname entspricht dem Dateinamen ohne Endung (analog zu Python): `Multiplikation.deu` → `Das Modul Multiplikation wird eingebunden.`
* REQ-MOD-02 (Übergabepflicht): Eingebundene Bibliotheken müssen auf der Kommandozeile übergeben werden.
  * Wird eine eingebundene Bibliothek nicht übergeben, ist schon die Einbindung ein Fehler, auch wenn nichts aus diesem Modul verwendet wird; die Position der Meldung (NFR-03) ist die Zeile der Einbindung:
    ```text
    [FEHLER]: Die Bibliothek <Bibliothekname> aus der Zeile <Zeilennummer der Einbindung> wurde für die Kompilierung nicht übergeben, und kann dadurch nicht gefunden werden.
    ```
* REQ-MOD-03 (Nicht verwendete Bibliothek): Wird eine Bibliothek übergeben, aber nirgends eingebunden, gibt der Kompiler einen Hinweis aus und verfährt so, als wäre sie nicht übergeben worden.
* REQ-MOD-04 (Mehrfache Einbindung):
  * Wird dasselbe Modul in mehreren Dateien eingebunden, stellt der Kompiler (nach dem Prinzip von Include-Guards in C/C++) unsichtbar für den Benutzer sicher, dass seine Definitionen nur einmal im Programm vorhanden sind.
  * Wird dasselbe Modul in derselben Datei mehrfach eingebunden, ist nur die erste Einbindung gültig. Zu jeder weiteren Einbindung wird ein Hinweis ausgegeben; bezieht sie sich eindeutig auf dieselbe Datei, hat sie keine weitere Auswirkung auf die Kompilierung.
* REQ-MOD-05 (Export und qualifizierter Zugriff):
  * Aus einer Bibliothek werden Funktionen, Strukturen und Top-Level-Variablen exportiert. Top-Level-Variablen einer Bibliothek: REQ-SYN-08.
  * Exportierte Namen werden nicht in den globalen Namensraum importiert, sondern qualifiziert angesprochen: `<Modulname>.<Funktions-, Struktur- oder Variablenname>` (Punkt ohne Whitespace).
  * Funktionen anderer Module werden ausschließlich mit dem voll qualifizierten Namen angesprochen, auch am Ende von `… welches <Funktion> zurückgibt` (Beispiel 25: `Emma übergibt Multiplikation.Flurina …`).
  * Funktionen des eigenen Moduls werden unqualifiziert aufgerufen (in `Multiplikation.deu`: `Paul übergibt Flurina …`).
  * Jede Datei spricht nur Module an, die sie selbst einbindet, und immer über `<Modulname>.<Name>`. Bindet das Hauptprogramm `A` ein und `A` bindet `B` ein, erreicht das Hauptprogramm eine Funktion aus `B` nur, wenn es `B` selbst einbindet, und dann über `B.<Funktionsname>`. `A.B.<Funktionsname>` ist ein Fehler.
  * Lexikalische Unterscheidung zu Dateinamen: Eine Folge `<Modulname>.<Funktions-, Struktur- oder Variablenname>` ist ein qualifizierter Name (REQ-LEX-05). Eine Datei wie `Multiplikation.txt` bei eingebundenem Modul `Multiplikation` ist zulässig und führt zu keiner Meldung, da die Endung sie eindeutig vom qualifizierten Namen unterscheidet (FF-047). Das allgemeine Verbot aus der Antwort zu FF-004 entfällt damit (FF-074).
  * Namenskonflikt: Ergibt ein im Quelltext fest angegebener Dateiname `<Dateiname>.<Endung>` denselben Text wie `<Modul>.<Funktion>`, `<Modul>.<Struktur>` oder `<Modul>.<Variablenname>` eines eingebundenen Moduls (z. B. Datei `Multiplikation.Flurina`, wenn das Modul `Multiplikation` die Funktion oder Struktur `Flurina` besitzt), ist das ein Fehler zur Compilezeit (Namenskonflikt) (FF-074, FF-092). Voraussetzung ist, dass der Teil vor dem Punkt dem Modulnamen gleicht. Meldungstexte (FF-092):
    * Funktion: `[FEHLER]: Der Dateiname <Dateiname> ist gleich wie die Funktion <Funktionsname> des Moduls <Modulname>.`
    * Struktur: `[FEHLER]: Der Dateiname <Dateiname> ist gleich wie die Struktur <Strukturname> des Moduls <Modulname>.`
    * Der Fehler gilt auch, wenn der Dateiname als Pfad geschrieben ist. Ein `./` am Anfang eines Pfads bedeutet „im selben Ordner“ und wird vor dem Vergleich entfernt, aber nur am Anfang des Pfads: `./Multiplikation.Flurina` kollidiert genauso wie `Multiplikation.Flurina`.
    * In der Meldung steht der Dateiname bzw. Pfad so, wie er im Quelltext steht (FF-117).
  * Funktions- und Modulnamen werden bei der Kompilierung so umbenannt (Name Mangling), dass sie im erzeugten Programm nicht mehr im Klartext vorkommen (FF-074). Dateinamen, die erst zur Laufzeit übergeben werden (z. B. aus einer Variable oder Eingabe), gibt es in der Erstversion nicht (FF-092); Dateinamen stehen immer fest im Quelltext (EBNF `file_ref`).
* REQ-MOD-06 (Marker und Export): Funktionen, Strukturen und Top-Level-Variablen, die nach dem Marker `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` definiert werden, werden nicht an einbindende Programme weitergegeben. Wird die Datei als Bibliothek verwendet, wird der Code nach dem Marker nicht kompiliert (er erscheint nicht im erzeugten Programm).
* REQ-MOD-07 (Namenskollisionen und doppelte Übergabe):
  * Durch die Qualifizierung kollidieren Funktionen, Strukturen und Top-Level-Variablen einer Bibliothek nicht mit gleichnamigen Variablen oder Funktionen des einbindenden Programms (z. B. `A.Flurina` und eine Funktion `Flurina` im Hauptprogramm mit gleichen Parametern).
  * Jede übergebene Datei ist ein eigenes Modul. Haben zwei übergebene Dateien denselben Modulnamen, ist das immer ein Fehler, auch wenn das Modul nirgends eingebunden wird.
    * Das gilt auch, wenn dieselbe Datei mehrfach übergeben wird (auch einmal mit relativem und einmal mit absolutem Pfad): Fehler in der Art von `Das Modul <Modulname> wurde dem Kompiler doppelt übergeben.`
    * Wird das Modul eingebunden, ist das ein Fehler in der Art von `In der Datei <Dateiname> konnte das Modul <Modulname> an Position <Position> nicht aufgelöst werden, da das Modul mit zwei unterschiedlichen Pfaden dem Kompiler übergeben wurde.`
* REQ-MOD-08 (Ausführung): Ausgeführt wird ausschließlich der Top-Level-Code des Hauptprogramms (der ersten übergebenen Datei), vor und nach dem optionalen Marker `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.`. Top-Level-Code von Bibliotheken wird nie ausgeführt; Bibliotheken liefern Funktionen, Strukturen und Top-Level-Variablen (REQ-MOD-05). Beispiel 24: Bei `deutsch Hauptprogramm.deu Multiplikation.deu` wird nur `Emma übergibt …` ausgeführt, bei `deutsch Multiplikation.deu Hauptprogramm.deu` nur `Paul übergibt …`. Nach dem Marker dürfen auch Funktions- und Strukturdefinitionen stehen. Diese werden jedoch nicht dem Hauptprogramm übergeben.
* REQ-MOD-09 (Gesamtprogramm): Der Kompiler analysiert zuerst das Hauptprogramm (eingebundene Bibliotheken, verwendete Funktionen), danach jede Bibliothek, und erzeugt aus allen Teilen eine einzige ausführbare Binärdatei. Funktionsaufrufe werden zu Sprüngen bzw. Aufrufen innerhalb dieser Binärdatei. Einzelne Bibliotheken dürfen intern als Objektdateien vorgehalten werden (NFR-01).
* REQ-MOD-10 (Zyklische Einbindungen): Ein Zyklus (z. B. `A` bindet `B` ein und `B` bindet `A` ein) ist ein Fehler, da sich die Module dann nicht in eine Kompilierreihenfolge bringen lassen (REQ-FILE-03).

---

## 3. Lexikalische Analyse & Formale Grammatik

### 3.1 Lexer-Regeln
* REQ-LEX-01 (Identifikation von Variablen/Entitäten durch Großschreibung): Ein Token wird vom Lexer nur dann als Bezeichner (Identifier) erkannt, wenn es mit einem Großbuchstaben beginnt. Klein geschriebene Wörter (z. B. ist, heißt, sagt, und, wenn) werden strikt als Schlüsselwörter, Verben oder Operatoren klassifiziert.
  * Regulärer Ausdruck: `[A-ZÄÖÜẞ][a-zäöüß0-9_]*`. Großbuchstaben sind nur als erstes Zeichen erlaubt, der Unterstrich nicht als erstes Zeichen. Es gelten nur deutsche Buchstaben; andere Buchstaben (é, ñ …) sind nicht zulässig. Es erfolgt keine Unicode-Normalisierung. Der Unterstrich ist an jeder Stelle außer der ersten erlaubt (`Max_muster_2`). Die Regel gilt auch für automatisch erzeugte Parameternamen (REQ-SYN-07).
  * Reservierte Wörter: Die Wertnomen aus `Synonyme.md` und aus dieser Spezifikation dürfen nicht als Variablen-, Struktur- oder Funktionsnamen verwendet werden. Andere Wörter sind als Namen nicht verboten; das gilt auch für die Namen aus den Beispielen (z. B. `Emma`, `Auto`, `Obst`). Strukturfelder dürfen Wertnomen als Namen tragen (z. B. Feld `Alter`, Beispiel 30). Ausgeschriebene Währungsnamen (z. B. `Euro`) sind gewöhnliche Bezeichner (REQ-SYN-02).
* REQ-LEX-01a (Satzanfang): Am Satzanfang großgeschriebene Schlüsselwörter und Artikel (`Wenn`, `Falls`, `Solange`, `Das`, `Der`, `Eine`, `Ein`, `Im`, `Dieses` …) werden nicht als Bezeichner erkannt.
  * Verfahren: Es wird gezählt, wie viele großgeschriebene Wörter vor dem Zuweisungsverb stehen. Steht mehr als ein großgeschriebenes Wort davor, gilt das erste als Satzanfang, und der erste Buchstabe des Satzes wird für die Analyse in einen Kleinbuchstaben umgewandelt (`Das Auto ist 5.`: `Das` ist ein Artikel, `Auto` der Bezeichner). Steht nur ein großgeschriebenes Wort davor, ist es der Bezeichner.
  * Zuweisungsverben sind alle Phrasen aus `Synonyme.md`, Abschnitt 1. Sätze ohne Zuweisungsverb werden anhand der übrigen Phrasen aus `Synonyme.md` behandelt.
  * Passt ein Satz zu keiner Grammatikregel, ist das ein Syntaxfehler (Familie „Syntax und Grammatik“, NFR-04), unabhängig davon, ob er ein bekanntes Verb enthält, z. B. bei einem Tippfehler im Verb selbst oder daneben (`Flurina berechnet den Qutienten …`). Jeder Satz außerhalb von Anmerkungen und Strings muss eine Anweisung sein.
  * Bekannte Verben sind alle Phrasen der EBNF (Abschnitt 3.2) und alle Phrasen aus `Synonyme.md` einschließlich ihrer Pluralformen (REQ-LEX-09), z. B. auch `besteht aus`, `hineingeschrieben`, `sind`, `ist das Negative von` (FF-079). EBNF und `Synonyme.md` sind gegenseitig abgeglichen; Phrasen der EBNF ohne eigene Zeile in den Abschnitten 1–7 stehen in `Synonyme.md`, Abschnitt 11.
  * Ist der erste Buchstabe eines Satzes kleingeschrieben, wird eine Warnung ausgegeben (für den Kompiler irrelevant, im Deutschen aber ein Fehler). Das gilt für jeden Satz, auch innerhalb von Blöcken. Steht das Verb an zweiter Stelle und wird am Satzanfang eine Variable erwartet, ist ein kleingeschriebener Satzanfang dagegen ein Fehler (`anna ist 5.`).
  * Jeder Block beginnt mit einem Satzanfang, auch wenn er auf `, ` (Komma und Leerzeichen) folgt: Sein erstes Wort wird wie jeder andere Satzanfang behandelt, und die Inversionsstellung ist dort nicht erlaubt (`Solange Anna größer als 2 ist, "Anna verliert den Wert 2.".`).
* REQ-LEX-02 (Pronomen & Irrelevante Füllwörter / Whitespace):
  * Pronomen (z. B. ihr, ihren, seinen, sein, er, sie, es, sich) werden vom Lexer als eigene Token geliefert. Der Parser verwendet sie dort, wo die Grammatik sie vorschreibt, und überspringt sie überall sonst wie Whitespace. Feste Phrasen, die ein Pronomen enthalten (z. B. `merkt sich`, `rechnet es aus`, `wenn es aufgerufen wird`), haben Vorrang.
  * In der ersten vollwertigen Version wird ein „falsches“ Genus beim Pronomen (z. B. Emma sagt seinen Wert statt ihren Wert) ignoriert.
  * Ein Pronomen bezieht sich auf das Subjekt des Satzes. Steht ein Pronomen als Subjekt in der Aktion einer Wenn-Anweisung (z. B. `gibt er ihren Wert aus`, Beispiel 6), bezieht es sich auf das Subjekt der Bedingung.
  * Ausnahme Struktur-/Attributzugriff: Taucht ein Pronomen in Kombination mit einem Wort auf (z. B. `ihr Tank`), verweist es auf das gleichnamige Feld, falls die Variable eine Struktur mit diesem Feld ist; andernfalls auf die gesamte Variable (kein Zeiger im klassischen Sinne). Gibt es weder ein Feld mit diesem Namen noch passt das Wort zur Variable selbst (z. B. bei einem Tippfehler im Feldnamen), ist das ein Fehler mit dem Hinweis, dass kein Feld und keine Variable mit diesem Namen existiert. Die Typbeschränkung der Wertnomen gilt auch nach Pronomen (REQ-SYN-10).
* REQ-LEX-02a (Whitespace):
  * Zeilenumbrüche innerhalb eines Satzes: In einen Satz dürfen keine Zeilenumbrüche eingefügt werden; ein Satz steht in einer Zeile. Das gilt auch für jeden Satz innerhalb der Anführungszeichen eines Blocks oder Funktionskörpers. Die Sätze innerhalb der Anführungszeichen eines Blocks oder Funktionskörpers dürfen untereinander durch Zeilenumbrüche getrennt sein, da die Anführungszeichen sie zusammenhalten. Das öffnende Anführungszeichen eines Blocks oder Funktionskörpers steht in derselben Zeile wie der Satzteil davor, z. B. `Flurina merkt sich folgende Schritte: '` (Beispiele 21–25) oder `Wenn Anna größer als 2 ist, "`; ein Zeilenumbruch direkt vor dem öffnenden Anführungszeichen unterbricht den Satz.
    * Ein Zeilenumbruch in einem Satz ist ein Fehler; die Kompilierung wird verhindert. Meldung: `[FEHLER]: Ein Satz wird mit einem Zeilenumbruch unterbrochen. Ein Satz muss in einer Zeile stehen.` Die Position der Meldung (NFR-03) ist der Beginn des Satzes (FF-120).
  * Mehr als ein Leerzeichen hintereinander ist ein Fehler, auch zwischen zwei Sätzen (z. B. zwei Leerzeichen nach dem Punkt). Meldung in der Art von `[FEHLER]: Hier stehen zu viele Leerzeichen.` (Zeile und Position stehen nach NFR-03 vor dem Text, FF-120)
  * Ein Tabulator wird nach denselben Regeln behandelt. Meldung in der Art von `[FEHLER]: Hier steht ein Tabulator.` (FF-120)
  * Ausnahme Einrückung: Leerzeichen am Zeilenanfang innerhalb von Anführungszeichen (z. B. in Blöcken und Funktionskörpern) werden ignoriert, unabhängig von ihrer Anzahl. Mit der Einrückung lässt sich zeigen, welche Anweisung zu welchem Block gehört.
  * Tabulatoren am Zeilenanfang werden nach derselben Regel behandelt: Sie werden ignoriert, unabhängig von ihrer Anzahl, auch gemischt mit Leerzeichen.
  * Mehrere Leerzeichen und Einrückungen im Inhalt eines String-Literals sind erlaubt und bleiben erhalten.
  * Leerzeichen und Tabulatoren am Zeilenende werden ignoriert.
* REQ-LEX-03 (Literale):
  * Zeichenketten (Strings) werden in Anführungszeichen eingeschlossen. Zulässig sind `"..."`, `'...'`, `´...´`, `` `...` ``, `„...“` und `»...«`. Ein in `'...'` eingeschlossener Text ist immer ein String, unabhängig von der Anzahl der Zeichen (auch `'Apfel'` und `'a'`).
  * Buchstaben: Es gibt keinen eigenen Typ für Buchstaben. Ein Buchstabe ist ein String und wird als String gespeichert, auch in einem Array aus Buchstaben (`'a'`, Beispiel 28); dabei gibt es keine Warnung.
  * Strings dürfen mehrzeilig sein. Ein Anführungszeichen innerhalb eines Strings wird am besten durch Wahl einer anderen Anführungszeichenart geschrieben; zusätzlich ist Escaping mit `\` möglich. Zulässige Escape-Sequenzen: `\"`, `\'`, `\\`, `\n`, `\ ` (Leerzeichen), `\„`, `\“`, `\»`, `\«`, `` \` ``, `\´`, `\<`, `\>`, `\[` und `\]`. Eine unbekannte Escape-Sequenz (z. B. `\x`) ist ein Fehler; die Meldung sagt, dass es sich um kein gültiges Escape-Zeichen handelt.
  * Wörtliche spitze bzw. eckige Klammern in String-Literalen, in denen Platzhalter gelten (Ausgaben, Eingabeaufforderungen, Schreiben in Dateien, Argumente von Funktionsaufrufen; REQ-SEM-01, FF-112, FF-113), werden wie andere Sonderzeichen mit `\` geschrieben: `\[`, `\]`, `\<`, `\>`.
  * Der leere String (`""`, `''`) enthält kein Zeichen und hat die Länge 0. Beim Verketten addieren sich die Längen (`""` + `"5"` → `"5"`, Länge 1; `""` + `""` → `""`, Länge 0).
  * Ein nicht geschlossenes Anführungszeichen ist ein Fehler, der an der Position des öffnenden Anführungszeichens gemeldet wird.
  * Zahlen (Ganzzahlen und Gleitkommazahlen) werden als numerische Literale erkannt. Dezimaltrenner ist ausschließlich das Komma; es ist nur dann Dezimaltrenner, wenn unmittelbar davor und danach eine Ziffer steht. Ein Komma gefolgt von Whitespace trennt Listenelemente. Der Punkt ist kein Dezimaltrenner.
  * Weitere Kommas: Eine Zahl enthält höchstens ein Dezimalkomma. Folgt in einer Zahl nach dem Dezimalkomma ein weiteres Komma ohne Leerzeichen (`1,2,4`), ist das ein Fehler.
  * Zahlwörter: `eins` bis `zwölf` werden als Zahlen erkannt, aber nur außerhalb von Anführungszeichen; in Anführungszeichen sind sie Teil eines Strings.
  * Sonderfall Blöcke: `'...'` dient als Block-Delimiter für Funktionskörper (siehe function_def). Die Kontextregel aus Abschnitt 3.3 (Anweisungsanfang → Block, nach Kommunikations- und Zuweisungsverben → String) gilt für alle Anführungszeichenarten, auch auf oberster Ebene.
* REQ-LEX-04 (Statement-Terminator): Ein Punkt `.` gilt nur dann als Statement-Terminator, wenn ihm unmittelbar ein Whitespace-Zeichen (Leerzeichen, Tab, Zeilenumbruch) oder das Dateiende folgt. Andernfalls ist der Punkt Teil eines Tokens (z. B. Dateiname `Emma.txt`, qualifizierter Name `Multiplikation.Flurina`).
* REQ-LEX-05 (Dateinamen-Token): Sequenzen der Form `<Name>.<Endung>` werden als einzelnes `FILE_TOKEN` erkannt, um Kollisionen mit dem Statement-Terminator auszuschließen.
  * Eine durch einen Punkt abgetrennte Dateiendung ist Pflicht; welche Endung, ist egal.
  * Der Dateiname darf beliebig beginnen (auch klein oder mit einer Ziffer); er muss nur dem tatsächlichen Dateinamen entsprechen.
  * Ist der Teil vor dem Punkt der Name eines eingebundenen Moduls und der Teil danach eine Funktion, Struktur oder Top-Level-Variable dieses Moduls, handelt es sich um einen qualifizierten Namen (REQ-MOD-05). `Multiplikation.txt` bleibt ein Dateiname (FF-047). Gleicht ein fest angegebener Dateiname `<Modul>.<Funktion>`, `<Modul>.<Struktur>` oder `<Modul>.<Variablenname>` eines eingebundenen Moduls, ist das ein Fehler (REQ-MOD-05, FF-074, FF-092).
  * Pfade: Der Pfadtrenner richtet sich nach dem Betriebssystem (unter Linux `/`). Absolute und relative Pfade sind erlaubt. Pfade werden wie reine Dateinamen ohne Anführungszeichen geschrieben und samt Dateiname als ein `FILE_TOKEN` erkannt (`Emma.txt`, Beispiel 26; `/home/anna/Emma.txt notiert sich: "Eier".`).
  * Ein Anführungszeichenpaar am Satzanfang ist immer ein Block (Abschnitt 3.3), auch wenn es Schrägstriche enthält und ein Dateiverb folgt.
  * Relative Pfade im Quelltext werden zur Laufzeit vom Ordner aus aufgelöst, in dem das erzeugte Programm liegt (REQ-SYN-06).
* REQ-LEX-06 (Block-Terminatoren): Innerhalb von Block-Kontexten endet jede Anweisung mit einem Punkt, auch die letzte Anweisung vor dem schließenden Delimiter. Fehlt dieser Punkt, ist das ein Syntaxfehler.
* REQ-LEX-06a (Terminator-Sonderfälle):
  * Fehlt der Punkt nach der letzten Anweisung einer Datei, ist das ein Syntaxfehler wie bei jeder anderen Anweisung.
  * `!` und `?` sind keine Statement-Terminatoren.
  * Mehrere Anweisungen in einer Zeile sind erlaubt.
  * Leere Blöcke sind erlaubt und führen zu einer Warnung. Ein leerer Block tut nichts, vergleichbar mit `pass` in Python.
* REQ-LEX-07 (Kommentare / Anmerkungen):
  * Eine Anmerkung liegt nur vor, wenn `Anmerkung:` davor steht.
  * Einzeilig: Die Anmerkung ist der Text in derselben Zeile wie `Anmerkung:`. Steht dort kein Text, ist die Anmerkung leer; die nächste Zeile gehört nicht zur Anmerkung.
  * Mehrzeilig: `Anmerkung: "` … `"`. Alle sechs Anführungszeichenarten sind zulässig. Nach dem schließenden Anführungszeichen steht ein Punkt; er zeigt, wo die mehrzeilige Anmerkung aufhört.
* REQ-LEX-08 (Synonyme und Alternativen): Ein Schrägstrich in den Beispielen (z. B. `gegeben/übergeben`, `eingebunden/aufgerufen`) bezeichnet gleichwertige Alternativen, nicht den Schrägstrich als Zeichen. Die Liste der zulässigen Alternativen ist abschließend in `Synonyme.md` festgelegt; „etc“ in den Beispielen verweist auf diese Liste. Je Operation gibt es bis zu fünf zusätzliche Alternativen zu den Grundformen; Zeilen mit vier Alternativen sind in dieser Phase vollständig. Die in den Antworten und Beispielen verwendeten Phrasen (`merkt sich:`, `nimmt …`, `übernimmt …`, `nimmt … entgegen`, die Parameterarten, `wird um … erhöht`, `tuscheln`, `leise sprechen`, `fragt nach einem Gewicht`, `fragt nach einer Eingabe`, `wird dieser Schleifendurchgang abgebrochen`, `wird diese Schleife übersprungen`) sind in `Synonyme.md` aufgenommen (FF-055). Hat ein Verb mehrere Bedeutungen (z. B. `übergibt`, `nimmt`, `gibt`, `trägt`, `führt`, `zieht`, `meldet`, `ergänzt`, `besteht aus`), bestimmen die Wörter um das Verb herum, welche Operation gemeint ist (`gibt … aus` → Ausgabe, `gibt … zurück` → Rückgabe, `gibt … ab` → Vermindern). Passt ein Ausdruck zu keiner Phrase aus `Synonyme.md`, ist er ungültig.
* REQ-LEX-09 (Flexion):
  * Ordinalzahlen werden in allen Flexionsformen akzeptiert (`erste`, `ersten`, `erster`, `erstes` … `zwölfte`, `zwölften` …). Ab 13 werden Ordinalzahlen als Ziffern mit Endung geschrieben (`13te`, `13ten`, `13ter`, `13tes` …), bis zur Grenze des Ganzzahlbereichs.
  * Bezeichner werden nicht auf eine Grundform zurückgeführt (Feld `Namen` bleibt `Namen`). Genus und Kasus von Artikeln werden nicht geprüft.
  * Genitiv: Der Genitiv eines Bezeichners wird durch Anhängen eines `s` gebildet (`Pauls Alter`); `Paul` und `Pauls` beziehen sich auf dieselbe Variable. An Bezeichner, die auf `s`, `ß`, `x` oder `z` enden, wird für den Genitiv stattdessen ein Apostroph angehängt (`Max' Alter`); auch diese Form bezieht sich auf dieselbe Variable.
  * Plural-Subjekte gehören zum Umfang vor `1.0.0`. Zulässige Formen: `die zwei`, `beide`, `<Bezeichner 1> und <Bezeichner 2>`. Zunächst gelten sie nur für zwei Variablen; die Implementierung muss für mehr Variablen erweiterbar sein. `die zwei` und `beide` beziehen sich auf die Variablen der Bedingung desselben Satzes (Beispiel 36). Enthält der Satz keine zwei unterschiedlichen Variablen, wird Satz für Satz zurückgegangen, bis zwei unterschiedliche Variablen gefunden sind; diese sind gemeint.
  * Eine Anweisung mit Plural-Subjekt wird immer einmal ausgeführt, nicht je Subjekt (Beispiel 36: `Wir sind gleich groß.` erscheint einmal) (FF-085).
  * Verbformen: Es gelten die Pluralformen (3. Person Plural) aller Verben aus `Synonyme.md`, z. B. `sagen`, `geben … aus`, `rufen`, `flüstern` (FF-085; `Synonyme.md`, Abschnitt 0).
  * Wertausgabe: Eine Wertausgabe mit Plural-Subjekt gibt die Werte aller Subjekte in einer Zeile aus, getrennt wie bei Listen (REQ-SYN-13): `Anna und Paula sagen ihren Wert.` gibt bei den Werten 55 und 26 `55 und 26` aus; bei mehr Subjekten (spätere Erweiterung) z. B. `1, 2 und 3` (FF-099).
  * Geltungsbereich: Plural-Subjekte sind bei allen Anweisungen zulässig, nicht nur bei Ausgaben (FF-099). Die Anweisung wird einmal ausgeführt; erhält das Subjekt ein Ergebnis (REQ-SYN-09, z. B. eine Zuweisung), erhalten es alle Subjekte (`Anna und Paula sind 5.` → beide erhalten 5).
  * Zuweisung oder Listenbildung: Bei `<Bezeichner 1> und <Bezeichner 2> sind …` entscheidet, was nach `sind` steht. Steht dort eine Zahl oder ein String, ist es eine Zuweisung mit Plural-Subjekt: Die Variablen vor `sind` erhalten diesen Wert (`Anna und Paula sind 5.`). Sonst wird die Variable nach `sind` zu einer Liste (REQ-SYN-13, wie bei `"Äpfel", … und "Trauben" sind Obst.`): `Anna und Paula sind Obst.` macht `Obst` zu einer Liste aus den Werten von `Anna` und `Paula`, auch wenn `Anna` und `Paula` bekannte Variablen sind.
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
                    | struct_def
                    | struct_instantiation
                    | type_declaration
                    | struct_field_reassign
                    | array_def
                    | array_write
                    | array_read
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
                    | loop_control ;

(* Funktionskörper und Blöcke dürfen alle Anweisungen enthalten außer
   function_def, module_import und entry_point. function_param_decl,
   function_arith und return_stmt sind nur in Funktionskörpern zulässig. *)

comment           ::= "Anmerkung:" ( REST_OF_LINE
                                   | block_quoted_text "." ) ;
                      (* REQ-LEX-07; REST_OF_LINE darf leer sein;
                         mehrzeilig: alle sechs Anführungszeichenarten,
                         danach steht ein Punkt *)

(* --- 1. Basiselemente --- *)
identifier        ::= CAPITAL_LETTER { LOWER_LETTER | DIGIT | "_" } ;
                      (* REQ-LEX-01; "_" an jeder Stelle außer der ersten *)
qualified_name    ::= identifier { "." identifier } ;
                      (* ohne Whitespace um den Punkt; <Modulname>.<Name>:
                         Modul, das die Datei selbst einbindet, und dessen
                         Funktion, Struktur oder Top-Level-Variable; ein
                         Modulname steht nie hinter einem anderen Modulnamen
                         (REQ-MOD-05). Wo der Name einer Variable als
                         identifier steht, darf auch <Modulname>.<Variablenname>
                         stehen (REQ-SYN-08). *)
number_literal    ::= [ "-" ] DIGIT { DIGIT } [ "," DIGIT { DIGIT } ] ;
                      (* ohne Whitespace; ein weiteres Komma ohne folgendes
                         Leerzeichen ist ein Fehler, REQ-LEX-03; 256 Bit,
                         REQ-SYN-01 *)
number_word       ::= "eins" | "zwei" | "drei" | "vier" | "fünf" | "sechs"
                    | "sieben" | "acht" | "neun" | "zehn" | "elf" | "zwölf" ;
                      (* nur außerhalb von Anführungszeichen, REQ-LEX-03 *)
negation          ::= "das Negative von" value ;
                      (* "Anna ist das Negative von Paula." (FF-059) *)
string_literal    ::= QUOTE_OPEN { CHARACTER | ESCAPE } QUOTE_CLOSE ;
                      (* QUOTE: " " | ' ' | ´ ´ | ` ` | „ “ | » « ; '...' ist
                         immer ein String; REQ-LEX-03 *)
literal           ::= string_literal | number_literal | number_word ;
field_access      ::= identifier ( "s" | "'" ) identifier
                        (* Genitiv: Bezeichner + "s", ohne Leerzeichen;
                           nach s, ß, x, z: Bezeichner + "'" *)
                    | identifier "von" identifier ;
                      (* REQ-SYN-11, REQ-LEX-09 *)
value             ::= literal | qualified_name | placeholder
                    | field_access | negation ;
argument          ::= literal | qualified_name | placeholder ;

placeholder       ::= "<" ( qualified_name | placeholder_calc ) ">"
                    | "[" ( qualified_name | placeholder_calc ) "]" ;
                      (* Platzhalter ohne Anführungszeichen (FF-131):
                         überall zulässig, wo ein Variablenname als Wert
                         stehen darf, gleichbedeutend mit dem Namen; darin
                         ist auch eine Rechnung erlaubt. In Zuweisungen
                         an eine andere Variable (assignment) gilt
                         calc_placeholder. Innerhalb von Anführungszeichen
                         bleibt das Ergebnis ein String (FF-125). *)
calc_placeholder  ::= "<" placeholder_calc ">"
                    | "[" placeholder_calc "]" ;
                      (* In Zuweisungen an eine andere Variable ist ein
                         Platzhalter ohne Anführungszeichen nur mit einer
                         Rechnung zulässig
                         ("Paul hat den Wert von <Emma + 2>."); statt
                         "<Emma>" steht dort der Name (REQ-SYN-01). *)
placeholder_calc  ::= ( qualified_name | number_literal )
                        ( "+" | "-" | "*" | "/" | "plus" | "minus" | "mal"
                        | "durch" ) ( qualified_name | number_literal ) ;

pronoun           ::= "ihr" | "ihren" | "ihrem" | "ihres"
                    | "sein" | "seinen" | "seinem" | "seines"
                    | "er" | "sie" | "es" | "sich" ;
article           ::= "der" | "die" | "das" | "den" | "dem" | "des"
                    | "ein" | "eine" | "einen" | "einem" | "einer" ;
unit              ::= "km" | "Jahre" | "kilo" | CURRENCY ;
                      (* CURRENCY: Währungssymbole bzw. -kürzel, REQ-SYN-02 *)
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
                         Variablen gefunden sind; Anweisung wird einmal
                         ausgeführt, Verben im Plural (FF-085); Wertausgabe
                         in einer Zeile wie bei Listen ("55 und 26") (FF-099).
                         In allen Anweisungen darf an der Stelle des
                         Subjekts (identifier vor dem Verb bzw. nach dem Verb
                         in Inversionsstellung) ein plural_subject stehen
                         (FF-099). *)

(* --- 2. Zuweisungen, Strukturen & Arrays --- *)
(* Zuweisungsverben und ihre Synonyme: Synonyme.md, Abschnitt 1.
   "heißt" und seine Synonyme weisen immer einen Text zu (FF-125).
   Passt der Wert nicht zum Zuweisungsverb, wird er umgewandelt; bei "ist"
   und seinen Synonymen wird ein String (Literal oder Variable) mit Warnung
   in eine Zahl umgewandelt (REQ-SYN-01, FF-054, FF-080). Das gilt auch bei
   Feldern von Strukturen und Arrays.
   "… und … sind …": Steht nach "sind" eine Zahl oder ein String, ist es
   eine Zuweisung mit Plural-Subjekt (plural_subject "sind" literal);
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
                           "Paul heißt Emma + 2." → "222" (FF-135);
                           mit Klammern wird zuerst gerechnet:
                           "Paul heißt <Emma + 2>." → "24". "und" hängt
                           nicht an, sondern verbindet zwei Anweisungen
                           (statement) *)
                    | [ article ] identifier "ist" placeholder_calc
                        (* Rechnung ohne Klammern: erst zuweisen, dann
                           rechnen ("Paul ist Emma + 2." → Paul = Emma,
                           dann Paul += 2), REQ-SYN-01 *)
                    | [ article ] identifier ( "hat" | "besitzt" )
                        "den Wert" [ "von" ]
                        ( literal | identifier | calc_placeholder
                        | placeholder_calc )
                        (* "von" ist optional, auch bei den Synonymen
                           ("besitzt den Wert von"), FF-131. Rechnung mit
                           Klammern: erst rechnen, dann zuweisen
                           ("Paul hat den Wert von <Emma + 2>." →
                           Paul = Emma + 2); ohne Klammern: erst zuweisen,
                           dann rechnen ("Paul hat den Wert von Emma + 2."
                           → Paul = Emma, dann Paul += 2), REQ-SYN-01 *)
                    | [ article ] identifier "hat"
                        number_literal [ unit ] value_noun
                    | identifier "wird nun der Wert"
                        ( literal | identifier ) "übergeben"
                    | [ article ] identifier "ist" negation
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
                      (* nur bei der Verkettung mit "heißt", FF-142 *)

type_declaration  ::= identifier "ist" ( "ein" | "eine" )
                        ( "Text" | "Zahl" | "Gleitkommazahl" ) ;
                      (* Deklaration ohne Wert: "Anna ist ein Text." → "";
                         Zahl → 0, Gleitkommazahl → 0,0 (FF-140). Hat die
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
                            "in" ( literal | identifier ) "geändert" ;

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
                     | "Zeichenketten" | "Strings" | "Text" ;
                      (* "Zahlen" → double, "Ganzzahlen" → int,
                         REQ-SYN-12 *)

field_ref         ::= ordinal "Feld in der" ordinal "Zeile"
                    | "Feld" number_literal "von der" ordinal "Zeile"
                    | "Feld" number_literal "von der Zeile" number_literal
                    | ordinal "Feld von der" ordinal "Zeile" ;
                      (* Zählung ab 1, REQ-SYN-12 *)

array_write       ::= "Im" ordinal "Feld in der" ordinal "Zeile"
                        "vom" identifier "wird"
                        ( identifier | literal ) "hineingeschrieben"
                    | "Das" field_ref "vom" identifier "ist"
                        ( identifier | literal ) ;
                      (* Arrayname ist Pflicht, FF-067 *)

array_read        ::= identifier "ist der Wert, der im" ordinal
                        "Feld in der" ordinal "Zeile" "vom" identifier
                        "steht" ;
                      (* Arrayname ist Pflicht, FF-067 *)

(* --- 3. Berechnungen & Zufall --- *)
(* Rechenphrasen und Synonyme: Synonyme.md, Abschnitt 3 (FF-081):
   - "zusammen" ist bei "addiert", "subtrahiert", "multipliziert" und "dividiert"
     verboten; "zählt … und … zusammen" und "rechnet … und … zusammen"
     sind Additionen.
   - "berechnet <Nomen>" verlangt "von" ("berechnet das Produkt von A und
     B"); "berechnet das Produkt A und B" ist ungültig.
   - "berechnet <Nomen> von A und B aus" ist gültig (Beispiel 41);
     "berechnet <Nomen> zwischen A und B aus" ist ungültig.
   Synonyme der Verben ("ermittelt", "bildet", "summiert" …): Synonyme.md.
   - Das Verbot von "zusammen" gilt auch in Funktionskörpern (FF-097).
   - "dividiert A und B" ist ungültig; gültig ist "dividiert A durch B"
     (FF-097). *)
calculation_stmt  ::= identifier calc_phrase
                        [ "und merkt sich das Ergebnis" ]
                        (* z. B. 'Max rechnet Anna mal "Ich" und merkt
                           sich das Ergebnis.' (REQ-SYN-14) *)
                        [ "," "und sagt das Ergebnis" ]
                        [ "," "und" "dividiert" argument "durch" result_ref ]
                    | identifier "berechnet" calc_noun "von"
                        argument "und" argument "aus"
                        [ "und merkt sich das Ergebnis" ]
                    | identifier "zählt" argument "dazu"
                        (* eigener Wert + argument *)
                    | identifier "zieht" argument "ab"
                        (* eigener Wert - argument *)
                    | identifier "sagt eine zufällige Zahl zwischen"
                        number_literal "und" number_literal
                    ;

calc_phrase       ::= "berechnet" calc_noun "von" argument "und" argument
                    | ( "addiert" | "subtrahiert" | "multipliziert" )
                        argument "und" argument
                        (* ohne "zusammen", FF-081 *)
                    | ( "addiert" | "multipliziert" ) parameter_ref
                        (* nur in Funktionskörpern; nicht bei
                           "subtrahiert" und "dividiert", da dort die
                           Reihenfolge eine Rolle spielt (FF-127) *)
                    | ( "zählt" | "rechnet" ) argument "und" argument
                        "zusammen"
                        (* Summe, FF-081 *)
                    | "rechnet" argument ( "minus" | "mal"
                                         | "geteilt durch" ) argument
                    | ( "dividiert" | "teilt" ) argument "durch" argument
                        (* "dividiert A und B" ist ungültig, FF-097 *)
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

(* --- 6. Funktionen & Module --- *)
function_def      ::= identifier ( "merkt sich folgende Schritte:"
                                   | "merkt sich:" )
                        "'" { statement } "'" ;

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
                             \"Anna\" heißt." (FF-102); "welche"/"welches"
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
                         eine Zahl, wobei diese \"Anna\" heißt." (FF-066);
                         "heißen" am Ende gilt für alle zuvor genannten
                         Namen, z. B. "Zug übernimmt vier Texte, wobei der
                         erste \"Paul\" und der dritte \"Anna\" heißen."
                         (FF-091) *)
param_attr        ::= [ "heißt" ] string_literal [ "heißt" ]
                    | ( "eine" | "ein" ) param_type "ist" ;
param_type        ::= "Zahl" | "Gleitkommazahl" | "Text" | "Referenz"
                    | qualified_name ;

parameter_ref     ::= "diese" number_word "Zahlen" | "diese Zahlen" ;
                      (* number_word ohne "eins". Das Zahlwort muss der Anzahl
                         aller Parameter und Variablen der Funktion
                         entsprechen, sonst Fehler; "diese Zahlen" steht
                         für alle Parameter und Variablen; Text-Parameter werden mit
                         Warnung umgewandelt (FF-132) *)

function_arith    ::= identifier "zählt" ( argument | parameter_ref )
                        { [ "," | "und" ] ( argument | parameter_ref ) }
                        "zusammen" ;
                      (* "addiert"/"subtrahiert"/"multipliziert"/
                         "dividiert … und … zusammen" entfällt: "zusammen"
                         ist bei diesen Verben auch in Funktionskörpern
                         verboten, dort gilt calculation_stmt (FF-097).
                         "zählt … und … zusammen" ist zulässig, auch mit
                         mehr als zwei Werten ("zählt A, B und C
                         zusammen") (FF-116, FF-127). "zählt diese zwei
                         Zahlen zusammen" ist zulässig (Beispiele 21, 22);
                         "diese zwei Zahlen" steht für die Parameter
                         und Variablen der Funktion. *)

return_stmt       ::= identifier "gibt" return_value "zurück" ;
return_value      ::= "das Ergebnis" | "das Produkt" | "die Summe"
                    | "die Differenz" | "den Quotienten"
                    | identifier | literal ;
                      (* "das Ergebnis", "das Produkt" …: zuletzt
                         berechneter Wert (dieser Operation); ohne
                         vorherige Rechnung ein Fehler, REQ-SYN-14 *)

function_call     ::= qualified_name ( "werden" | "wird" ) [ argument_kind ]
                        argument_list ( "gegeben" | "übergeben" )
                    | identifier "übergibt" qualified_name "die Zahlen"
                        argument_list "und merkt sich"
                        article value_noun "," "welches" qualified_name
                        "zurückgibt"
                    | identifier "übergibt" qualified_name argument
                        (* "Emma übergibt Flurina \"<Emma>\"." (FF-102):
                           Aufruf mit einem Argument; Emma ist nur die
                           Übergebende, das Ergebnis wird verworfen. Der
                           Platzhalter wird ausgewertet (Wert von Emma).
                           Ist das Ziel eine Variable statt einer Funktion,
                           wird der Wert passend zu ihrem Typ zugewiesen
                           (FF-113). Ein Literal in Anführungszeichen ist
                           immer ein String, auch "<Emma>". Existiert das
                           Ziel nicht, ist das ein Fehler (FF-125). *)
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
                         gegeben." (FF-066) *)
argument_list     ::= argument_item
                        [ { "," argument_item } "und" argument_item ] ;
argument_item     ::= argument [ "für" qualified_name ] ;
                      (* benanntes Argument "für <Funktion>.<Parameter>",
                         nur wenn die Reihenfolge von der Deklaration
                         abweicht, REQ-SYN-07 (FF-066); benannte und
                         unbenannte Argumente dürfen gemischt werden
                         (FF-104) *)

module_import     ::= "Das Modul" identifier "wird"
                        ( "eingebunden" | "aufgerufen" ) ;

entry_point       ::= "Dieses Programm wird nur dann ausgeführt, "
                        "wenn es aufgerufen wird" ;

(* --- 7. Listenoperationen --- *)
list_operation    ::= identifier ( "übergibt" | "kopiert" | "schenkt" )
                        identifier
                        ( "eine Liste, auf dieser stehen die Zahlen"
                          list_literal
                        | "eine Liste, auf der die Zahlen" list_literal
                          "stehen" )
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
                    | identifier "liest aus" identifier list_noun
                        literal
                        (* Element lesen: erstes Vorkommen dieses Werts;
                           das Subjekt erhält den Wert, der zweite
                           identifier ist die Liste *)
                    | identifier "liest aus" identifier "die Stelle"
                        list_position
                        (* Element an dieser Stelle lesen; das Subjekt
                           erhält den Wert *)
                    | [ article ] identifier "wählt" article identifier
                        "aus"
                    | [ article ] identifier "ist eine Liste"
                        (* leere Liste, REQ-SYN-13 (FF-064, FF-091) *)
                    ;
                      (* Synonyme der vier Zugriffe: Synonyme.md,
                         Abschnitt 5; REQ-SYN-13 *)

list_noun         ::= article value_noun ;
                      (* "die Zahl", "den Namen", "den Wert" …: jedes
                         Wertnomen aus Synonyme.md, Abschnitt 8, auch bei
                         Listen mit Texten (SF-127) *)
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
                         sonst Laufzeitfehler (SF-123) *)

(* --- 8. Bewegung / Modifikation (Beispiele 9, 45) --- *)
movement_stmt     ::= [ article ] identifier "befördert" identifier
                        "um" number_literal unit
                        [ "und verliert dabei" [ "immer" ] number_literal
                          unit [ value_noun ] ]
                        (* mit "immer": in jedem Schleifendurchlauf;
                           ohne "immer": nur einmal (REQ-SYN-16) *)
                    | [ article ] identifier "verliert" number_literal
                        unit [ value_noun ]
                    | [ article ] identifier "verliert den Wert"
                        ( number_literal | identifier )
                    | [ article ] identifier "wird um" argument [ unit ]
                        "erhöht"
                        (* aus Synonyme.md, Abschnitt 3 ("Erhöhen"),
                           z. B. "Anna wird um 5 erhöht." (REQ-SYN-07);
                           FF-079 *)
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
                         Anführungszeichen, REQ-LEX-05 *)
```

### 3.3 Anführungszeichen-Konventionen und Blockbildung
Anführungszeichenarten: `"..."`, `'...'`, `´...´`, `` `...` ``, `„...“`, `»...«`.

Strings oder Blöcke (kontextabhängig)
1. Strings: Nach Kommunikationsverben (sagt, antwortet, fragt, brüllt, flüstert etc.) und nach Zuweisungsverben ist ein Anführungszeichenpaar ein String-Literal. Bei Ausgaben steht vor dem öffnenden Anführungszeichen ein Doppelpunkt gefolgt von einem Leerzeichen (`sagt: "…"`).
2. Multi-Statement-Blöcke (Verzweigungen & Schleifen): Am Anfang einer Anweisung (bzw. als Aktion einer Verzweigung oder als Körper einer Schleife) ist ein Anführungszeichenpaar ein Block. Diese Regel gilt für alle Anführungszeichenarten, auch auf oberster Ebene. Blöcke werden zur Kompilierzeit einem Sub-Parser übergeben, der die enthaltenen Anweisungen in AST-Knoten übersetzt. Bei mehreren Anweisungen pro Verzweigung/Schleife müssen die Anweisungen in einen Block gesetzt werden, sonst werden die Anweisungen, die nicht in der Verzweigung/Schleife stehen, als unabhängig davon angesehen.
3. Verschachtelung: Verschachtelte Schleifen und Verzweigungen verwenden unterschiedliche Anführungszeichenarten; damit sind bis zu sechs Ebenen möglich. Die Reihenfolge der Arten ist frei wählbar. Ein String oder Block innerhalb eines Blocks darf nicht mit dem Anführungszeichen eines umschließenden Blocks begrenzt werden (sonst endet der umschließende Block).
4. Parameter-Namen in Funktionsdefinitionen: Innerhalb eines Funktionskörpers kennzeichnen Anführungszeichen in den Parameter-Phrasen (`wobei die erste Zahl "X" … heißen`, `wobei die erste "X" heißt …`) den Namen des jeweiligen Parameters. Dies ist kontextsensitiv zu unterscheiden von String-Literalen (vgl. C++-Overloading).

Einfache Anführungszeichen (`'...'`) als Funktionskörper
1. Funktionsdefinitionen: Umschließen den internen Ablauf einer Funktionsdefinition in Kombination mit `merkt sich folgende Schritte:'...'.` Innerhalb dieses Blocks werden Strings, Verzweigungen und Schleifen mit `"..."`, `´...´`, `` `...` ``, `„...“` oder `»...«` geschrieben.

---

## 4. Funktionale Anforderungen & Semantik

### 4.1 Datentypen, Typinferenz & Konvertierung
* REQ-SYN-01 (Statische Typinferenz):
  * Bei Erstzuweisung erhält ein Bezeichner einen festen Typ (`int`, `double`, `str`, `list<T>`, `array`, `struct`).
  * Ganzzahlen belegen 256 Bit mit Vorzeichen. Liegt das Ergebnis einer Rechnung außerhalb des Wertebereichs, ist das ein Fehler: `[FEHLER]:  <Datei>:<Zeile>:<Spalte>: Ergebnis der Ganzzahlrechnung liegt außerhalb des Wertebereichs.`
  * Gleitkommazahlen verwenden das Format IEEE 754 binary256 (Software-Implementierung). Überschreitet der Betrag eines Ergebnisses (nach dem Runden) den größten darstellbaren Wert von binary256 (≈ `1,61 * 10^{78913}`), würde nach IEEE 754 ±Unendlich entstehen; das ist ein Fehler: `[FEHLER]:  <Datei>:<Zeile>:<Spalte>: Ergebnis der Kommazahlrechnung liegt außerhalb des Wertebereichs und würde ±Unendlich werden.`
  * Ein Zahl-Literal außerhalb des darstellbaren Bereichs ist ein Fehler.
  * Gemischte Listen: Direkt nach dem Anlegen werden die Werte bei Bedarf in Richtung `int` → `double` → `str` konvertiert:
    * `int` und `double` gemischt → alle Werte werden `double` (Beispiel 27: `list<double>`).
    * `int` und `str` gemischt → alle Werte werden `str`.
    * `double` und `str` gemischt → alle Werte werden `str`.
    * `int`, `double` und `str` gemischt → alle Werte werden `str`; `int`-Werte werden direkt in `str` umgewandelt (ohne Zwischenschritt über `double`).
    * Beim Anlegen einer gemischten Liste wird sofort konvertiert und eine Warnung ausgegeben.
    * Beim späteren Hinzufügen wird der neue Wert mit Warnung in den beim Anlegen festgelegten Typ der Liste konvertiert, auch bei `int` → `double` (Beispiel 27: `8` → `8,0`) (FF-064).
  * Ein Name darf innerhalb eines Moduls nicht gleichzeitig Funktion und Variable sein (Fehler). Funktionen, Strukturen und Top-Level-Variablen anderer Module werden qualifiziert angesprochen (REQ-MOD-05) und kollidieren daher nicht.
  * Funktionsüberladung ist nur über die Arität erlaubt: Mehrere Funktionen dürfen denselben Namen tragen, sofern sie sich in der Anzahl der Parameter unterscheiden. Funktionen mit gleichem Namen und gleicher Parameteranzahl, die sich nur in den Parametertypen unterscheiden, sind nicht erlaubt.
  * Der Typ ergibt sich aus dem zugewiesenen Wert (String → `str`, Gleitkommazahl → `double`, Ganzzahl → `int`). Die Gruppe „Zuweisung (Typ aus dem Wert)“ in `Synonyme.md` (`hat den Wert`, `besitzt den Wert` …) ist nur eine Gruppierung.
  * Ausnahme `heißt` und seine Synonyme („Zuweisung eines Texts“, `Synonyme.md`, Abschnitt 1): Sie weisen immer einen Text zu; eine Zahl wird nach REQ-SYN-02 in einen String umgewandelt, und dabei wird die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl <Wert> wird bei „heißt“ in einen Text umgewandelt.` ausgegeben (FF-125, FF-131, FF-134). Steht der Wert in Anführungszeichen (`Paul heißt "22".`, `Paul heißt "<Emma>".`), ist er bereits ein String; dann gibt es keine Warnung (FF-134). Steht der Wert beim Kompilieren noch nicht fest (z. B. nach einer Eingabe), steht für `<Wert>` der Standardwert des Typs: `0` bei einer Ganzzahl, `0,0` bei einer Gleitkommazahl und `""` bei einem noch nicht zugewiesenen String. Das gilt immer, sobald der Wert von einer Eingabe abhängt, da der Kompiler die Eingabe nicht kennt. Der Standardwert gilt nur für angelegte Variablen; der Zugriff auf eine nicht angelegte Variable ist ein Fehler (REQ-SYN-09). Beispiele mit `Emma ist 22.`:
    * `Paul heißt "<Emma>".` → `Paul` ist der String `"22"` (wegen `heißt` und weil der Platzhalter in Anführungszeichen steht).
    * `Paul hat den Wert von "<Emma>".` → `Paul` ist der String `"22"` (wegen der Anführungszeichen).
    * `Paul hat den Wert von Emma.` → `Paul` ist die Zahl `22`.
    * `Paul heißt Emma.` → `Paul` ist der String `"22"`, da `Emma` nicht in Anführungszeichen steht und deshalb die Variable gemeint ist (FF-131), mit Warnung (FF-134).
    * `Paul heißt <Emma + 2>.` → Zuerst wird `Emma + 2` gerechnet (`24`), dann wird das Ergebnis in einen Text umgewandelt: `Paul` ist der String `"24"` (FF-135).
    * `Paul heißt Emma + 2.` → Ohne Klammern wird nicht gerechnet: `Emma` wird in einen Text umgewandelt und `2` als Text angehängt; `Paul` ist der String `"222"`. Ist `Emma` ein String (`Emma heißt "Anna".`), wird ebenso angehängt: `"Anna2"` (FF-135). Ist `Emma` eine Zahl, gibt es für den ganzen Satz eine einzige Warnung, da das Ergebnis eine Umwandlung ist (FF-136); für `<Wert>` steht das Ergebnis: `Die Zahl 222 wird bei „heißt“ in einen Text umgewandelt.` (FF-138). Statt `+` ist auch `plus` zulässig (`Paul heißt Emma plus 2.`). Mit `und` wird nicht angehängt: `und` verbindet auch nach `heißt` nur zwei Anweisungen (`Paul heißt Emma und Anna sagt ihren Namen.` sind die Anweisungen `Paul heißt Emma.` und `Anna sagt ihren Namen.`).
  * Rechnen mit Texten: siehe REQ-SYN-14 (FF-135, FF-137).
  * Ein Platzhalter ohne Anführungszeichen (`<Emma>`, `[Emma]`) ist überall zulässig, wo ein Variablenname als Wert stehen darf, und bedeutet dasselbe wie der Name. Ausnahme Zuweisungen an eine andere Variable: Dort steht statt `<Emma>` der Name selbst (`Paul hat den Wert von Emma.`); ein Platzhalter ohne Anführungszeichen ist dort nur mit einer Rechnung zulässig (`Paul hat den Wert von <Emma + 2>.`, `Paul heißt <Emma + 2>.`) (EBNF `placeholder`, `calc_placeholder`, `assignment`).
  * Rechnung in einer Zuweisung: Bei Zahlen wird immer gerechnet, mit und ohne Klammern; verschieden ist nur die Reihenfolge. `Paul hat den Wert von <Emma + 2>.` rechnet zuerst und weist das Ergebnis zu (wie `Paul = Emma + 2`). `Paul hat den Wert von Emma + 2.` weist zuerst den Wert von `Emma` zu und rechnet dann mit `Paul` weiter (wie `Paul = Emma`, dann `Paul += 2`). Das gilt ebenso für `ist` und für die Synonyme beider Verben; für die Rechnung gilt REQ-SYN-14. Bei `heißt` und seinen Synonymen wird ohne Klammern nicht gerechnet, sondern als Text angehängt (siehe oben).
  * `hat den Wert von` ist gleichbedeutend mit `hat den Wert`, auch bei den Synonymen (`besitzt den Wert von` …) (FF-131).
  * Ausnahme `ist` und seine Synonyme („Zuweisung einer Zahl“, `Synonyme.md`, Abschnitt 1): Ein String-Wert wird mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt (`X ist "Apfel".`, FF-054). Das gilt auch für den Wert einer String-Variable (`Paul heißt "Paul". X ist Paul.` → `X` erhält die UTF-8-Byte-Summe von `"Paul"`) (FF-080).
  * Allgemein gilt: Passt der Wert (Ganzzahl, Gleitkommazahl, String) nicht zum Zuweisungsverb, wird er umgewandelt; das gilt für alle Formen mit `ist`, z. B. auch `X ist das Negative von Y` mit einem String `Y` (FF-080).
  * Felder von Strukturen und Arrays: Auch hier weist `ist` eine Zahl zu:
    * `Paul ist eine Person, …, sein Wohnort ist "Salzburg"`: `"Salzburg"` wird mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt. Hat das Feld noch keinen Typ, wird es bei dieser ersten Zuweisung ein Zahlfeld.
    * `Das erste Feld von der ersten Zeile vom Spielbrett ist Anna.`: Der Wert von `Anna` wird bei Bedarf in den Elementtyp des Arrays umgewandelt (REQ-SYN-02).
    * `Anna ist der Wert, der im ersten Feld in der ersten Zeile vom Spielbrett steht.`: Erhält `Anna` dabei ihren Typ, wird sie eine Zahl (`int` oder `double` wie das Feld); der Wert aus einem Array aus Strings wird mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt. Hat `Anna` bereits einen anderen Typ, behält sie ihn, und der Wert wird mit Warnung nach REQ-SYN-02 umgewandelt (FF-126).
  * Eine Variable wechselt ihren Typ nie: Bei jeder späteren Zuweisung mit `ist` (und allen anderen Zuweisungsformen) wird der Wert nach REQ-SYN-02 in den bereits festgelegten Typ umgewandelt (FF-126). Wird eine bestehende Variable mit einem anderen Typ deklariert (`Anna ist 25. Anna ist ein Text.`, EBNF `type_declaration`), ist das ein Fehler: `[FEHLER]: : <Datei>:<Zeile>:<Spalte>: Es wird versucht eine bestehende Variable mit dem Typ <Typ der Variable> in einen anderen Typ umzuwandeln <Typ, in den die Variable konvertiert werden sollte>.`
  * Typen von Strukturfeldern werden bei der ersten Zuweisung an das Feld festgelegt (per Backtracking über die Quelltextreihenfolge), und zwar innerhalb der Bibliothek, in der die Struktur definiert ist. Ist dort keine Typzuweisung möglich, ist der Feldtyp `str`; spätere Zuweisungen anderer Typen (z. B. aus dem Hauptprogramm) werden nach REQ-SYN-02 konvertiert.
  * Standardwerte: String `""` (leerer String, Länge 0), Int `0`, Double `0,0`. Eine Variable kann ohne Wert deklariert werden (`Anna ist ein Text.`, `Emma ist eine Zahl.`, `Lena ist eine Gleitkommazahl.`, EBNF `type_declaration`). Bis zu ihrer ersten Eingabe oder Zuweisung hat sie den Standardwert ihres Typs (`""`, `0`, `0,0`) (FF-138, FF-140). Wird sie vorher gelesen, gibt es die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable <Name> hat hier noch keinen Wert.` (FF-140). Beispiel: `Anna ist ein Text. Max heißt Anna + "3". Anna hat den Wert "52".` → `Max` ist `"3"`, mit dieser Warnung in der zweiten Zeile (FF-140). (Statt `+` ist auch `plus` zulässig: `Max heißt Anna plus "3".`, FF-142)
* REQ-SYN-02 (Deterministische Typkonvertierung):
  * Zahl $\rightarrow$ String: Konvertierung in Dezimaldarstellung (`2` $\rightarrow$ `"2"`); Gleitkommazahlen mit Komma (`1,25`).
  * String $\rightarrow$ Zahl: Besteht der String nur aus Ziffern, wird er in die dazupassende Zahl umgewandelt (`"22"` → `22`). Jeder andere String, also ein Text (`"Anna"` → `382`) oder ein String mit gemischtem Inhalt (z. B. `"Anna22"`), wird durch Aufsummierung seiner vorzeichenlosen UTF-8-Bytes (nicht Codepoints) umgewandelt. In allen drei Fällen wird bei jeder impliziten Konvertierung eine Warnung inkl. Zeilennummer ausgegeben: bei der Byte-Summe `[WARNUNG]: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe).`, bei einem String aus Ziffern `[WARNUNG]: String wird implizit in eine Zahl konvertiert.` (Datei, Zeile und Spalte nach NFR-03, FF-120)
  * String $\rightarrow$ Double: Der String wird zuerst nach obiger Regel in einen `int` und dieser dann in einen `double` umgewandelt.
  * Int $\rightarrow$ Double: implizit, ohne Warnung. Ausnahme: beim Anlegen einer gemischten Liste und beim Hinzufügen zu einer Liste mit Warnung (REQ-SYN-01).
  * Double $\rightarrow$ Int: Es wird mathematisch zur geraden Zahl gerundet (Banker's Rounding: `2,5` → `2`, `3,5` → `4`, `-2,5` → `-2`). Bei jeder solchen Umwandlung wird eine Warnung ausgegeben.
  * Ganzzahl im Vergleich mit Gleitkommazahl: Die Ganzzahl wird in eine Gleitkommazahl umgewandelt.
  * Währungen: Ein Wert mit Währungsangabe wird automatisch als `double` gespeichert (Multiplikation mit `1,0`), auch ohne Komma (`5000€` → `5000,0`). Als Währungsangabe gelten die international anerkannten Währungssymbole (z. B. `€`); gibt es für eine Währung kein solches Symbol, gilt ihre erkennbare Abkürzung (z. B. `CHF` für den Schweizer Franken). Ausgeschriebene Währungen (z. B. `Euro`) werden als Variablennamen erkannt. Die Liste der Symbole und Abkürzungen steht in `Synonyme.md`, Abschnitt 10 (alle Unicode-Währungssymbole der Kategorie `Sc`, für Währungen ohne Symbol die Codes nach ISO 4217).
* REQ-SYN-03 (Referenzen, Deep Copy & Speicherverwaltung):
  * Deep Copy: Die Verben übergibt, kopiert, schenkt sowie Standardzuweisungen und die Übergabe von Strukturen erzeugen eine tiefe Kopie von Listen/Strukturen.
  * Bei `schenkt`, `vermacht` und `vererbt` wird nach dem Erzeugen der tiefen Kopie der ursprüngliche Inhalt gelöscht, sofern er in einer Variable steht. Eine Liste, die direkt in der Anweisung steht und zuvor in keine andere Variable geschrieben wurde (`Lisa schenkt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2 und 3.`), wird nicht gelöscht; beide Variablen behalten ihre Liste (REQ-SYN-13).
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
  * Fehler bei Dateioperationen sind Laufzeitfehler (REQ-SEM-06). Die Meldung erscheint auf stderr und enthält keine Zeilennummer (REQ-SEM-06, FF-071). Abweichend von den übrigen Laufzeitfehlern endet das Programm bei einem Dateifehler mit dem Exit-Code `3` (Dateifehler, NFR-04) (FF-087).
  * Existiert eine Datei beim Schreiben zur Laufzeit nicht, wird sie angelegt, samt fehlender Verzeichnisse ihres Pfads; danach wird geprüft, ob sie wirklich angelegt wurde (FF-109, FF-121). Gelingt das nicht: `[LAUFZEITFEHLER]: Die Datei <Dateiname> konnte nicht angelegt werden.`
  * Existiert eine Datei beim Lesen nicht, wird sie nicht angelegt; das ist ein Laufzeitfehler (Exit-Code `3`): `[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht vorhanden.` (FF-121)
  * Relative Pfade werden bei der Ausführung vom Ordner aus aufgelöst, in dem das erzeugte Programm liegt, nicht vom Arbeitsverzeichnis (FF-117, FF-128). Das Arbeitsverzeichnis gilt nur für Pfade, die dem Kompiler auf der Kommandozeile übergeben werden (REQ-CLI-01). Liegt das Programm in `/` und steht im Quelltext `../../test.txt`, wird `/test.txt` verwendet; liegt es in `/home/testuser/Documents/Programm`, wird `/home/testuser/test.txt` verwendet.
  * Meldungstexte (FF-109):
    * `[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht vorhanden.` (beim Lesen, FF-121)
    * `[LAUFZEITFEHLER]: In die Datei <Dateiname> kann durch fehlende Schreibrechte nicht geschrieben werden.`
    * `[LAUFZEITFEHLER]: Die Datei <Dateiname> kann durch fehlende Leserechte nicht gelesen werden.`
    * `[LAUFZEITFEHLER]: Die Datei <Dateiname> ist nicht in UTF-8 codiert.`
  * Platzhalter in den geschriebenen String-Literalen werden wie bei Ausgaben ersetzt (REQ-SEM-01, FF-101).
  * Dateinamen stehen in der Erstversion immer fest im Quelltext; Dateinamen aus Variablen oder Eingaben gibt es nicht (FF-092).
* REQ-SYN-07 (Funktionsparameter und Rückgabe):
  * Parameter werden im Funktionskörper mit einer Parameter-Phrase deklariert (EBNF `function_param_decl`), z. B. `Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.`, `Auto übernimmt 2 Texte.`, `Rad nimmt eine Variable.`, `Seilbahn nimmt zwei Texte entgegen.`, `Rad übernimmt eine Zahl, wobei diese "Anna" heißt.`, `Flurina übernimmt einen Text, welcher "Anna" heißt.` (`welcher`/`welche`/`welches` je nach Parameterart, z. B. `Rad übernimmt eine Zahl, welche "Anna" heißt.`; FF-102)
  * Eine Funktion ohne Parameter-Phrase hat 0 Parameter.
  * Parametertypen werden entweder in der Phrase deklariert (`Zahl`/`Zahlen` → `int`, `Gleitkommazahl` → `double`, `Text`/`Texte` → `str`, Struktur) oder per Backtracking aus der ersten Zuweisung im Funktionskörper ermittelt. Findet keine Zuweisung statt, ist der Typ `str`. Beispiel:
    ```text
    Emma merkt sich:
    'Emma nimmt vier Parameter, wobei die erste "Anna" heißt und eine Zahl ist, die zweite Variable "Auto" heißt, die dritte Variable eine Gleitkommazahl ist und "Haus" heißt, und die vierte "Baum" heißt.
    Anna wird um 5 erhöht.
    Auto bekommt den Wert 0,5.
    '
    ```
    Ergebnis: Rückgabetyp `void`; `Anna` `int`, `Auto` `double`, `Haus` `double`, `Baum` `str`.
  * Unbenannte Parameter werden automatisch nach dem Alphabet benannt: `A` bis `Z`, dann `Ä`, `Ö`, `Ü`, `ẞ` (30 Namen). Diese Reihenfolge (Umlaute und `ẞ` nach `Z`) gilt für alle Längen (FF-119; die Reihenfolge aus der Antwort zu FF-108 entfällt).
  * Die Namen werden nur an unbenannte Parameter vergeben, der Reihe nach: Bei `Lisa übernimmt drei Zahlen, wobei die erste "Geschwindigkeit" heißt …, und die zweite heißt "Auto".` heißt der dritte Parameter `A` (FF-066).
  * Auch automatisch erzeugte Namen müssen REQ-LEX-01 entsprechen; die bisherige Fortsetzung `AA`, `AB` … ab dem 31. unbenannten Parameter ist daher nicht zulässig (FF-051).
  * Ab dem 31. unbenannten Parameter: `Aa`, `Ab`, … `Az`, `Aä`, `Aö`, `Aü`, `Aß`, dann `Ba`, `Bb`, … nach demselben Schema. Übersprungen werden die bekanntesten Namen, die mit der `SS` oder ähnlichen Organisationen (z. B. dem Ku-Klux-Klan) verbunden werden, z. B. `Ss` und `Kkk`.
  * Übersprungen werden außerdem alle Namen, die einem reservierten Nomen gleichen (Wertnomen, REQ-LEX-01), z. B. `Wert`, `Zahl`, `Name`. Namen wie `Ab`, `Er`, `Im` oder `Zu` werden vergeben: Ein Variablenname beginnt immer mit einem Großbuchstaben und kollidiert daher nicht mit einem klein geschriebenen Wort wie `ab`.
  * Die Anzahl unbenannter Parameter ist (zumindest in der Theorie) unbegrenzt. Sind alle Namen einer Länge vergeben, wird ein Buchstabe mehr verwendet (FF-095, FF-108). Auch längere Namen enthalten die Umlaute und `ß`, jeweils nach `z` (`a` … `z`, `ä`, `ö`, `ü`, `ß`; am Anfang `A` … `Z`, `Ä`, `Ö`, `Ü`, `ẞ`): `Aaa`, `Aab`, … `Aaz`, `Aaä`, `Aaö`, `Aaü`, `Aaß`, `Aba`, … bis `ẞßß`, danach `Aaaa`, … (FF-108, FF-119).
  * Die Namen werden auch bei gemischt benannten und unbenannten Parametern der Reihe nach an die unbenannten vergeben: Bei `Zug übernimmt vier Texte, wobei der erste "Paul" und der dritte "Anna" heißen.` heißen der zweite und vierte Parameter `A` und `B`; bei `… wobei der erste "Paul" und der zweite "Anna" heißen.` der dritte und vierte; bei `… wobei der dritte "Paul" und der vierte "Anna" heißen.` der erste und zweite (FF-091).
  * Argumente werden den Parametern nach Typen zugeordnet: Das n-te Argument eines Typs wird dem n-ten Parameter desselben Typs übergeben (Beispiel: Parametertypen `int, int, double, string, int, string`, Argumenttypen `int, int, int, double, string, string` → die drei `int`-Argumente gehen der Reihe nach an die drei `int`-Parameter, der `double` an den `double`, die beiden Strings der Reihe nach an die beiden String-Parameter).
  * Reihenfolge der Zuordnung (FF-104, FF-114): zuerst die benannten Argumente an die gleichnamigen Parameter, dann die übrigen Argumente nach Typen (wie oben), dann die danach noch übrigen Argumente der Reihe nach an die noch freien Parameter, mit Umwandlung und Warnung.
  * Passt der Typ eines Arguments nicht zum Typ des Parameters, dem es zugeordnet wird, wird es immer nach REQ-SYN-02 umgewandelt (FF-104). Bei dieser Umwandlung wird eine Warnung ausgegeben.
  * Werden einer Funktion mehr Argumente übergeben, als sie Parameter annimmt, ist das ein Fehler: `[FEHLER]: Der Funktion <Funktionsname> sollten mehr Parameter übergeben als diese Funktion annimmt.`
  * Als Parameter ist jeder Typ zulässig, sofern er vor der Funktion deklariert und definiert wurde (eine Struktur, die erst nach der Funktion definiert wird, ist in der Funktion unbekannt → Fehler).
  * Eine Funktion hat genau einen Rückgabewert; mehrere Werte werden über eine Struktur zurückgegeben. Der Rückgabetyp ist der Typ des zurückgegebenen Werts; ohne Rückgabe ist er `void`.
  * Ein Aufruf ohne Verwendung des Rückgabewerts ist erlaubt. Wird das Ergebnis einer Funktion ohne Rückgabewert einer Variable zugewiesen, ist das ein Fehler.
  * Aufrufe ohne Argumente: `<Funktion> wird ausgeführt.` (Ergebnis wird verworfen); mit Ergebnis: `<Funktion> wird von <Variable> ausgeführt und merkt sich das Ergebnis.` bzw. `<Variable> führt <Funktion> aus und speichert das Ergebnis ab.` (Synonyme: `Synonyme.md`, Abschnitt 4).
  * Aufruf mit einem Argument: `Rad wird die Zahl 2 gegeben.` oder mit einer übergebenden Variable `Emma übergibt Flurina "Emma".` (FF-102): `Emma` ist nur die Übergebende, der Parameter von `Flurina` erhält den String `"Emma"`, das Ergebnis wird verworfen. Platzhalter in Argumenten werden ausgewertet: Bei `Emma übergibt Flurina "<Emma>".` erhält der Parameter den Wert von `Emma` (FF-102, FF-113). Ist `Flurina` keine Funktion, sondern eine Variable, wird der Wert in `Flurina` geschrieben, mit der Zuweisung, die zum Typ von `Flurina` passt (`Emma übergibt Paul "Hallo".` → `Paul` erhält `Hallo`, bei einer Zahlvariable nach REQ-SYN-02 umgewandelt) (FF-113). Ein Argument in Anführungszeichen ist immer ein String, auch wenn es nur aus einem Platzhalter besteht (`"<Emma>"` → `"22"`) (FF-125). Existiert `Paul` weder als Funktion noch als Variable, ist das ein Fehler wie beim Aufruf einer nicht existierenden Funktion (REQ-FILE-08) (FF-125). Aufruf mit Text-Argumenten: `Seilbahn werden die Texte "a" und "b" gegeben.`; die Angabe `die Texte` ist optional (FF-066).
  * Benannte Argumente (`für <Funktion>.<Parameter>`) werden nur verwendet, wenn die Argumente nicht in der deklarierten Reihenfolge übergeben werden. Bei `Zug übernimmt zwei Zahlen, wobei der erste "Hallo" heißt, und die zweite "Bus".` setzt `Zug werden "eins" für Zug.Bus und "zwei" für Zug.Hallo übergeben.` den Parameter `Bus` auf `"eins"` und `Hallo` auf `"zwei"`; `Zug werden "eins" und "zwei" übergeben.` setzt `Hallo` auf `"eins"` und `Bus` auf `"zwei"` (FF-066).
  * Da die Parameter von `Zug` als Zahlen deklariert sind, werden die übergebenen Texte in Zahlen umgewandelt (REQ-SYN-02) (FF-091, FF-104).
  * Benannte und unbenannte Argumente dürfen in einem Aufruf gemischt werden: Zuerst werden die benannten Argumente ihren Parametern zugeordnet, danach die unbenannten der Reihe nach den übrigen Parametern (FF-104). Beispiel: Bei `Zug werden "eins" und "zwei" für Zug.Hallo übergeben.` erhält `Hallo` den Wert `"zwei"` und `Bus` den Wert `"eins"`, jeweils in eine Zahl umgewandelt.
  * Ein benanntes Argument `für Zug.Hallo` hat dieselbe Form wie der qualifizierte Name der Funktion `Hallo` eines Moduls `Zug` (REQ-MOD-05). Besitzt ein eingebundenes Modul `Zug` die Funktion `Hallo` und besitzt die Bibliothek bzw. das Hauptprogramm, das dieses Modul einbindet, eine Funktion `Zug` mit dem Parameter `Hallo`, ist das ein Fehler: `[FEHLER]: Die Funktion <Funktionsname> in der Bibliothek <Bibliothekenname> in der Zeile <Zeile der Funktion> kann nicht vom Parameter <Parametername> von der Funktion <Funktionsname> in der Zeile <Zeile des Parameters> unterschieden werden.`
  * Eine Funktion darf nicht vor ihrer Definition aufgerufen werden; der Parser sammelt dafür einen Fehler, der die Kompilierung verhindert. Wechselseitige Rekursion ist dadurch ausgeschlossen.
  * Direkte Rekursion ist nur erlaubt, wenn zwischen dem Beginn der Funktion und dem eigenen Aufruf eine Variable, die verändert und als Parameter übergeben wird, in der Bedingung einer Wenn-Verzweigung steht. Geprüft wird per Backtracking vom eigenen Aufruf zurück bis zum Funktionsanfang: Alle veränderten Variablen werden gemerkt, dann wird geprüft, ob eine davon, die als Parameter übergeben wird, in einer solchen Bedingung vorkommt. Andernfalls ist die Rekursion ein Fehler.
* REQ-SYN-08 (Gültigkeitsbereiche):
  * Variablen sind nur innerhalb der Funktion, Schleife oder Verzweigung gültig, in der sie definiert wurden.
  * Funktionen dürfen Top-Level-Variablen lesen und ändern.
  * Es gibt keine Verdeckung: Eine Zuweisung in einem inneren Block an einen Namen, der außen bereits existiert, ändert die äußere Variable.
  * Die Bedingung einer do-while-Schleife darf Variablen verwenden, die erst in ihrem Schleifenkörper definiert werden; die Bedingung einer while-Schleife nicht.
  * Funktionen und Strukturen folgen REQ-MOD-05 bis REQ-MOD-07.
  * Eine Funktion sieht nur Top-Level-Variablen, die vor ihr definiert wurden (FF-065).
  * Ein Parameter mit dem Namen einer Top-Level-Variable ist ein Fehler (FF-065). Dasselbe gilt für eine Variable, die in einem Block (Funktion, Schleife oder Verzweigung) definiert wird und den Namen einer Top-Level-Variable trägt. Eine Zuweisung an eine dort sichtbare Top-Level-Variable definiert keine Variable, sondern ändert die Top-Level-Variable (keine Verdeckung).
  * Bibliotheken geben neben Funktionen und Strukturen auch ihre Top-Level-Variablen weiter (REQ-MOD-05, REQ-MOD-06).
  * Eine Top-Level-Variable eines eingebundenen Moduls wird wie dessen Funktionen und Strukturen mit `<Modulname>.<Variablenname>` angesprochen, im eigenen Modul unqualifiziert. Zuweisung und Verwendung sind dieselben wie bei jeder anderen Variable.
  * Eine Funktion, die Top-Level-Variablen ihres Moduls liest oder ändert, verhält sich überall gleich, egal ob sie im eigenen Modul, im Hauptprogramm oder in einer anderen Bibliothek aufgerufen wird. Auch die Top-Level-Variable verhält sich überall gleich: Die Funktionen des Moduls und alle Dateien, die das Modul einbinden, arbeiten mit derselben Variable.
  * Überschreiben von Parametern (FF-100, FF-111): Schreibt eine Funktion einen Parameter, bevor sie seinen übergebenen Wert gelesen hat – egal ob sie ihn danach liest oder nie liest –, erscheint die Warnung `[WARNUNG]: Die Variable <Parametername>, die der Funktion <Funktionsname> übergeben wird, wird geschrieben, bevor der übergebene Wert verwendet wird.` (FF-120, FF-122) Die Position der Meldung (NFR-03) ist die Stelle, an der der Parameter geschrieben wird.
    * Die Warnung gilt in jeder Funktion, auch im Hauptprogramm und in Bibliotheken ohne Top-Level-Variablen (FF-122).
    * `<Parametername>` ist der Name des Parameters (z. B. `A` oder `Anna`), nicht der Name der übergebenen Variable (FF-122).
    * Die Funktion wird so genannt, wie sie an dieser Stelle aufgerufen würde: in der eigenen Datei nur mit `<Funktionsname>` (FF-122, REQ-MOD-05). Dort, wo der Name einer anderen Bibliothek nötig ist, qualifiziert (`Mathe_einfach.Multiplizieren` aus `Mathe_schwer.deu`).
* REQ-SYN-09 (Implizite Deklaration): Anweisungen, in denen das Subjekt ein Ergebnis erhält (Zuweisung, Rechnung, Eingabe, Lesen einer Datei, Lesen aus einer Liste, Auswahl, Funktionsaufruf mit „merkt sich“, Zufallszahl), deklarieren das Subjekt bei der ersten Verwendung. Bei `Lisa übergibt Flurina eine Liste …` werden sowohl `Lisa` als auch `Flurina` erzeugt (Beispiel 27). Lesender Zugriff auf eine nicht deklarierte Variable (z. B. `X sagt seinen Wert.` mit unbekanntem `X`) ist ein Fehler. Eine Deklaration ohne Wert (`Anna ist ein Text.`, REQ-SYN-01) deklariert die Variable ebenfalls; lesender Zugriff danach ist kein Fehler (FF-140).
* REQ-SYN-10 (Wertnomen): Wertnomen wählen aus, was angesprochen wird. Ihre Kategorien legt `Synonyme.md`, Abschnitt 8 fest:
  * Nur Zahlen (z. B. `Alter`, `Größe`, `Gewicht`, `Reichweite`, `Zahl`): beziehen sich auf den Wert einer Zahlvariable (`int` oder `double`).
  * Nur Text (z. B. `Name`, `Namen`, `Eingabe`): beziehen sich auf den Wert einer Textvariable.
  * Jeder Typ (z. B. `Wert`, `Ergebnis`): beziehen sich sowohl auf Text- als auch auf Zahlvariablen.
  * Hat eine Strukturvariable ein Feld mit dem Namen des Wertnomens (z. B. `Alter`), bezieht sich das Wort auf dieses Feld.
  * Passt ein Wertnomen nicht zum Typ der Variable, wird der Wert für diese Verwendung konvertiert; Wert und Typ der Variable ändern sich nicht (z. B. gibt `Flurina ist 55. Flurina sagt ihren Namen.` die Zahl `55` als Text aus; FF-053, FF-080; Beispiel 2 zeigt diesen Fall nach FF-131 nicht mehr, da `Paul` dort ein String ist). Bei dieser Umwandlung wird eine Warnung ausgegeben (FF-096).
* REQ-SYN-11 (Strukturen):
  * Unbekannte Felder und doppelt initialisierte Felder bei der Instanziierung sind Fehler.
  * Nicht initialisierte Felder erhalten den Standardwert ihres Typs (REQ-SYN-01) mit Warnung.
  * Ein Feld `Name` oder `Namen` erhält, falls die Struktur es besitzt und es nicht initialisiert wird, standardmäßig den Namen der Variable (Beispiel 30). Für andere Felder gilt das nicht.
  * Feldzugriff: `<Variablenname im Genitiv> <Feldname>` (z. B. `Pauls Alter`, Genitiv nach REQ-LEX-09) oder `<Feldname> von <Variablenname>`.
  * Die Zuweisung eines Einzelwerts an eine Strukturvariable ist ein Fehler, bei jeder Zuweisungsform, auch bei `<Variable> heißt "…"` und `… hat sie in … umbenannt`. Einzelwerte werden nur einzelnen Feldern zugewiesen.
  * `… hat sie in … umbenannt` ist bei Variablen, die keine Struktur sind, gleichbedeutend mit `heißt` (REQ-SYN-01).
  * Bei der Übergabe wird eine tiefe Kopie erstellt.
  * Verschachtelte Strukturen sind in Version 1 nicht vorgesehen.
* REQ-SYN-12 (Arrays):
  * `<X> * <Y> Feldern` bedeutet X Zeilen mit je Y Feldern (Beispiel 29: `5 * 9` → `[5][9]`). Zeilen und Felder werden ab 1 gezählt: `Im <m.> Feld in der <n.> Zeile` adressiert `[n-1][m-1]`. Indizes können als Ordinalzahl (`im ersten Feld`) oder als Zahl (`das Feld 1 von der Zeile 1`) angegeben werden (EBNF `field_ref`). `<N> Feldern` ohne `*` legt ein eindimensionales Array mit N Feldern an.
  * Der Name des Arrays ist bei jedem Zugriff Pflicht (`… vom Spielbrett …`), auch beim Lesen in eine Variable und beim Schreiben aus einer Variable (FF-067).
  * Elementtyp: `Buchstaben` → `str` (Beispiel 28), `Zahlen` → `double` (Beispiel 29), `Ganzzahlen` → `int`, `Zeichenketten`/`Strings`/`Text` → `str` (Beispiel 40). Fehlt der Zusatz `, wo … hineingeschrieben werden können`, ermittelt der Parser den Elementtyp aus der ersten Zuweisung an das Array. In ein Array aus `Zahlen` dürfen Ganzzahlen und Gleitkommazahlen geschrieben werden; eine Ganzzahl wird nach REQ-SYN-02 ohne Warnung in einen `double` umgewandelt. In einem Array aus `Ganzzahlen` wird eine Gleitkommazahl nach REQ-SYN-02 zur geraden Zahl gerundet, mit Warnung.
  * Initialwerte: `""` (leerer String, REQ-SYN-01) bei Strings und Buchstaben, `0` bei Int, `0,0` bei Double.
  * Ausgabe eines Feldes, gleichbedeutende Formen: `Das Spielbrett gibt das erste Feld in der ersten Zeile aus.`, `Das Spielbrett gibt das Feld 1 von der ersten Zeile aus.`, `Das Spielbrett gibt das Feld 1 von der Zeile 1 aus.`
  * Lesen in eine Variable: `Anna ist der Wert, der im ersten Feld in der ersten Zeile vom Spielbrett steht.` Schreiben aus einer Variable: `Das erste Feld von der ersten Zeile vom Spielbrett ist Anna.`
  * Bereichsprüfung: Ein Zugriff außerhalb der Grenzen mit im Quelltext festen Indizes ist ein Fehler des Parsers; ergibt er sich erst zur Laufzeit (z. B. aus einer Eingabe), ist er ein Laufzeitfehler.
* REQ-SYN-13 (Listen):
  * Bei `Lisa übergibt Flurina eine Liste …` werden beide Variablen erzeugt; `Flurina` erhält eine tiefe Kopie.
  * Eine leere Liste ist erlaubt (wie in Python) und wird mit `Lisa ist eine Liste.` angelegt. Ihr Typ ergibt sich per Backtracking aus dem ersten zugeordneten Wert (FF-064). Nur wenn sich der Typ nicht deterministisch ermitteln lässt, ist er `list<str>` (F-057, FF-091).
  * Ausgabe: Die Elemente werden durch `, ` getrennt, die letzten beiden durch ` und ` (Liste mit 1, 2 und 3 → `1, 2 und 3`). Bei einer leeren Liste wird nichts ausgegeben.
  * Zugriff auf einzelne Elemente (Phrasen und Synonyme: `Synonyme.md`, Abschnitt 5; EBNF `list_operation`):
    * Element herausnehmen: `Flurina nimmt aus sich die Zahl 55 heraus.` entfernt das erste Vorkommen dieses Werts.
    * Element an einer Position herausnehmen: `Flurina nimmt aus sich an Position 2 heraus.` entfernt das Element an der angegebenen Position.
    * Element lesen: `Anna liest aus Flurina die Zahl 55.` liest das erste Vorkommen dieses Werts; `Anna` erhält den Wert, die Liste bleibt unverändert.
    * Element an einer Stelle lesen: `Anna liest aus Flurina die Stelle 2.` liest das Element an der angegebenen Stelle; `Anna` erhält den Wert, die Liste bleibt unverändert.
    * Positionen und Stellen werden wie bei Arrays ab 1 gezählt (REQ-SYN-12) und als Zahl oder Bezeichner angegeben.
    * Beim Lesen wird das Subjekt bei der ersten Verwendung deklariert (REQ-SYN-09) und erhält den Elementtyp der Liste. Hat es bereits einen anderen Typ, behält es ihn, und der Wert wird mit Warnung nach REQ-SYN-02 umgewandelt (wie beim Lesen aus einem Array, REQ-SYN-01).
    * Wertnomen (SF-127): Statt `die Zahl` darf bei `nimmt … heraus` und `liest aus …` jedes Wertnomen aus `Synonyme.md`, Abschnitt 8 mit Artikel stehen, also auch die Wertnomen für Texte und für jeden Typ (`Flurina nimmt aus sich den Namen "Anna" heraus.`, `Anna liest aus Flurina den Wert 55.`). Das gilt auch für die Synonyme dieser Phrasen. Passt das Wertnomen nicht zum Elementtyp der Liste, gilt REQ-SYN-10.
    * Bereichsprüfung (SF-123, wie bei Arrays in REQ-SYN-12): Steht beim Kompilieren deterministisch fest, dass ein Zugriff nicht möglich ist – die Position bzw. Stelle liegt außerhalb der Liste oder der Wert ist nicht in der Liste –, ist das ein Fehler des Kompilers. Ergibt es sich erst zur Laufzeit (z. B. aus einer Eingabe), gilt:
      * Position bzw. Stelle außerhalb der Liste (auch bei einer leeren Liste) und Lesen eines Werts, der nicht in der Liste ist: Laufzeitfehler (REQ-SEM-06).
      * Herausnehmen eines Werts, der nicht in der Liste ist: Laufzeitfehler (REQ-SEM-06). Ist die Liste nicht leer, lautet die Meldung `[LAUFZEITFEHLER]: Es wird versucht einen, in der Liste nicht existenten Wert '<Wert>'. aus der Liste <Listenname> herauszunehmen.`; ist die Liste leer, lautet sie `[LAUFZEITFEHLER]: Es wird versucht einen, in der Liste nicht existenten Wert '<Wert>'. aus der leeren Liste <Listenname> herauszunehmen.`
  * Letztes Element löschen: `Emma löscht den letzten Wert der Liste.` entfernt das letzte Element. Statt `Wert` darf jedes Wertnomen aus `Synonyme.md`, Abschnitt 8 stehen: `die letzte Zahl` meint eine Liste aus Zahlen, `den letzten Text` eine Liste aus Texten, `den letzten Wert` passt bei jedem Typ. Passt das Wertnomen nicht zum Elementtyp der Liste, gilt REQ-SYN-10. Auf einer leeren Liste führt das Löschen zu einem Laufzeitfehler (REQ-SEM-06): `[LAUFZEITFEHLER]: Es wird versucht aus der leeren Liste <Listenname> einen Wert herauszunehmen.`
* REQ-SYN-14 (Rechnungen):
  * Operanden sind Zahlen oder Bezeichner (`argument`). Die Reihenfolge ist wie geschrieben: `X subtrahiert A und B` → `A - B`, Quotient analog `A / B`.
  * Kommen in einer Rechnung mehrere Operationen vor, haben Multiplikation und Division Vorrang vor Addition und Subtraktion (Punkt vor Strich); gleichrangige Operationen werden in der geschriebenen Reihenfolge ausgeführt.
  * `zusammen` ist bei `addiert`, `subtrahiert`, `multipliziert` und `dividiert` verboten. `X rechnet A und B zusammen` (wie `X zählt A und B zusammen`) addiert A und B. `berechnet <Nomen>` verlangt `von` (`X berechnet das Produkt von A und B`); `X berechnet das Produkt A und B` ist ungültig. `X berechnet den Quotienten von A und B aus` ist gültig (Beispiel 41); `X berechnet den Quotienten zwischen A und B aus` ist ungültig.
  * Das Subjekt erhält das Ergebnis. `, und sagt das Ergebnis` gibt anschließend den Wert des Subjekts aus. `… aus und merkt sich das Ergebnis` (Beispiel 41) speichert das Ergebnis ebenfalls im Subjekt.
  * `X zählt A dazu` erhöht den eigenen Wert von X um A; `X zieht A ab` vermindert ihn um A (`Synonyme.md`, Abschnitt 3; FF-059).
  * Negation: `X ist das Negative von Y` weist X den negierten Wert von Y zu (FF-059).
  * `, und dividiert <A> durch diese Summe` (Beispiel 42) dividiert A durch das Ergebnis der vorangehenden Rechnung; das Subjekt erhält das Ergebnis.
  * Rechnen mit Texten: Das Ergebnis einer Rechnung ist eine Zahl. Nur bei der Addition von lauter Texten und bei der Multiplikation mit mindestens einem Text ist es ein Text. Erhält das Subjekt dabei seinen Typ, ist es der Typ des Ergebnisses: Nach `X addiert "Anna" und 3.` ist `X` eine Zahl, nach `Y addiert "Anna" und "3".` ist `Y` ein Text. Hat das Subjekt schon einen Typ, behält es ihn (REQ-SYN-01).
    * Addition: Sind alle Operanden Texte, werden sie ohne Leerzeichen aneinandergehängt; das Ergebnis ist ein Text (`X addiert "Anna" und "Paul".` → `"AnnaPaul"`). Ist ein Operand eine Zahl, wird jeder Text mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt, und das Ergebnis ist eine Zahl (`X addiert "Anna" und 2.` → `382 + 2` → `384`; `X addiert 3 und "3".` → `3 + 3` → `6`).
    * Subtraktion und Division mit mindestens einem Text: Jeder Text wird ohne Warnung nach REQ-SYN-02 in seine UTF-8-Byte-Summe umgewandelt, die Zahlen werden in der geschriebenen Reihenfolge verrechnet, und das Ergebnis ist eine Zahl (`"Paul"` − `"Anna"` → `402 − 382` → `20`; `X subtrahiert "Anna" und 3.` → `379`).
    * Multiplikation: Der Text wird so oft hintereinander geschrieben, wie der andere Operand angibt, auch wenn die Zahl zuerst steht (`X multipliziert "Anna" und 3.` und `X multipliziert 3 und "Anna".` → `"AnnaAnnaAnna"`) (FF-139). Sind beide Operanden Texte, wird der erste nach REQ-SYN-02 in eine Zahl umgewandelt und der zweite so oft hintereinander geschrieben (`"Anna"` mal `"Paul"` → `"Paul"` 382-mal).
      * Mit `0` oder `""` (Byte-Summe `0`) entsteht `""`; eine Gleitkommazahl wird nach REQ-SYN-02 zur geraden Zahl gerundet (`2,5` → `2`) (FF-139).
      * Mit einer negativen Zahl ist das ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht einen Text weniger als null mal auszugeben.` (FF-139). Steht die Zahl erst zur Laufzeit fest (z. B. nach einer Eingabe) und ist sie bei der Multiplikation negativ, endet das Programm mit einem Laufzeitfehler (Exit-Code `8`, REQ-SEM-06): `[LAUFZEITFEHLER]: Es wird versucht einen Text weniger als null mal auszugeben.` (FF-141). Maßgeblich ist der Wert der Zahl zum Zeitpunkt der Multiplikation; was danach mit der Variable geschieht, spielt keine Rolle (FF-143). Beispiele:
        * `Anna ist -5. Max rechnet Anna mal "Ich" und merkt sich das Ergebnis. Anna ist 6.` → Fehler (der Wert steht beim Kompilieren fest).
        * `Anna ist 5. Max rechnet Anna mal "Ich" und merkt sich das Ergebnis. Anna ist -6.` → `Max` ist `"IchIchIchIchIch"`.
    * Bei Subtraktion, Multiplikation und Division mit Texten wird eine Warnung ausgegeben: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird mit Texten subtrahiert.` bzw. `… multipliziert.` / `… dividiert.` (FF-139)
    * Die Regeln gelten auch für Text-Parameter bei `diese … Zahlen` (FF-132, FF-137).
  * Ganzzahl / Ganzzahl ergibt einen `double`, auch wenn die Division aufgeht (`4 / 2` → `2,0`). Wird das Ergebnis direkt ausgegeben, wird die Gleitkommazahl ausgegeben. Erhält eine Variable mit dem Ergebnis ihre erste Zuweisung, ist sie ein `double`. Gerundet wird nur, wenn das Ergebnis in einem `int` gespeichert wird, nach REQ-SYN-02 mit Warnung (Beispiel 41: `1,25` → `1`).
  * Division durch 0: Steht zur Compile-Zeit deterministisch fest, dass durch 0 dividiert wird, ist das ein Compile-Fehler (`[FEHLER]`). Sonst – z. B. wenn der Divisor aus einer Eingabe stammt – wird vor jeder Division geprüft, ob der Divisor 0 ist; in diesem Fall endet das Programm mit einem Laufzeitfehler (FF-098). Meldung zur Laufzeit: `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` (REQ-SEM-06, FF-082, FF-109; Beispiele 14, 41, 42). Meldung des Compile-Fehlers: `[FEHLER]: Hier wird durch 0 geteilt.`; Datei, Zeile und Spalte stehen nach NFR-03 vor dem Text, die Datei immer (FF-109, FF-120).
  * In Funktionen: `zählt … zusammen` summiert alle Werte zwischen `zählt` und `zusammen`. Das Verbot von `zusammen` bei `addiert`, `subtrahiert` und `multipliziert` gilt auch in Funktionskörpern; dort gelten für diese Verben dieselben Formen wie außerhalb (EBNF `calculation_stmt`) (FF-097).
  * `dividiert A und B` ist ungültig; gültig ist `dividiert A durch B` (FF-097).
  * `das Ergebnis` ist der zuletzt berechnete Wert der Funktion. `das Produkt`, `die Summe`, `die Differenz`, `den Quotienten` sind der zuletzt berechnete Wert dieser Operation (Beispiele 23, 24). Wurde davor nichts bzw. keine Rechnung dieser Art ausgeführt, bricht der Kompiler mit einem Fehler ab: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht auf das Ergebnis einer Rechnung zuzugreifen, wo noch keine Rechnung ausgeführt wurde.`
  * In Funktionskörpern darf bei `addiert` und `multipliziert` `diese zwei Zahlen` (EBNF `parameter_ref`) für die Parameter und Variablen der Funktion stehen (`Flurina addiert diese zwei Zahlen.`); bei `subtrahiert` und `dividiert` nicht, da dort die Reihenfolge eine Rolle spielt (FF-127).
    * Statt `zwei` ist jedes Zahlwort bis `zwölf` zulässig (`diese drei Zahlen` …). Das Zahlwort muss der Anzahl aller Parameter und aller bis zu dieser Anweisung in der Funktion definierten Variablen entsprechen; sonst ist das ein Fehler (`Flurina addiert diese zwei Zahlen.` bei drei Parametern oder bei zwei Parametern und einer Variable).
    * `diese Zahlen` ohne Zahlwort steht ebenfalls für alle Parameter und alle bis zu dieser Anweisung in der Funktion definierten Variablen.
    * Text-Parameter gehören ebenfalls dazu; für sie gelten die Regeln zum Rechnen mit Texten (`addiert diese Zahlen` hängt Texte aneinander) (FF-132, FF-137).
  * Bei `… und merkt sich die Zahl …, welches <Funktion> zurückgibt` ist das Subjekt die Zielvariable.
  * `das Ergebnis` ist außerhalb der Funktion nur verwendbar, wenn es zurückgegeben und einer Variable zugewiesen wurde.
* REQ-SYN-15 (Vergleiche):
  * `größer` (>), `kleiner` (<), `größer gleich` (≥), `kleiner gleich` (≤), `gleich` (=), `ungleich` (≠) und ihre Synonyme aus `Synonyme.md`, Abschnitt 6.
  * `größer` und `kleiner` (auch als `größer gleich` und `kleiner gleich`) sind für Zahlen und Strings zulässig; bei Strings wird die UTF-8-Byte-Summe der Strings verglichen (Summe der vorzeichenlosen UTF-8-Bytes).
  * Alle übrigen Vergleichswörter für Größer und Kleiner außer `länger` und `kürzer` (z. B. `älter`, `schwerer`, `höher`, `jünger`, `leichter`, `niedriger`) sind nur für Zahlen (Ganzzahlen und Gleitkommazahlen) zulässig.
  * `länger` und `kürzer` sind für Zahlen und Strings zulässig; bei Strings wird die Länge der Strings verglichen, nicht ihr Inhalt. Der leere String (`""`) hat dabei die Länge 0 (REQ-LEX-03).
  * Strings können mit `gleich` und `ungleich` verglichen werden sowie mit `größer`/`kleiner` (UTF-8-Byte-Summe) und mit `länger`/`kürzer` (Länge).
  * Vorrang in Bedingungen: 1. Klammern, 2. `und` vor `oder`, 3. von links nach rechts.
  * Fehlt in einer Bedingung der Vergleichspartner (`falls Anna kleiner ist`, Beispiel 36), gilt der Vergleichspartner der vorhergehenden Bedingung derselben Wenn-Anweisung.
  * `<Operand> <Operand> ist` (z. B. `Wenn Anna 52 ist`, Beispiel 43) prüft auf Gleichheit.
* REQ-SYN-16 (Bewegung):
  * `X befördert Y um N <Einheit>` erhöht den Wert von Y um N. Ist Y ein String, wird er mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt, um N erhöht, und das Ergebnis wird wieder in einen String umgewandelt (`"Anna"` um 2 → `382 + 2` → `"384"`). Zwischen `int` und `double` wird der Betrag in den Typ von Y umgewandelt (Double→Int nach REQ-SYN-02).
  * `X verliert N <Einheit> [Wertnomen]` bzw. `X verliert den Wert N` vermindert den Wert von X um N (Beispiele 9, 45).
  * `X wird um N [Einheit] erhöht` erhöht den Wert von X um N (`Synonyme.md`, Abschnitt 3, „Erhöhen“; FF-079).
  * Ist X ein String, wird er bei `verliert` mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt, um N vermindert, und das Ergebnis wird wieder in einen String umgewandelt (`"Anna"` verliert 2 → `382 − 2` → `"380"`). Das gilt auch für jedes Element einer Liste mit Strings und für ein angesprochenes String-Feld einer Struktur. `verliert` ist ein Compile-Fehler, wenn X eine Struktur ist, deren Felder alle Strings sind, und kein bestimmtes Feld angesprochen wird. Ist X eine Zahl und N ein String, wird N nach REQ-SYN-02 in eine Zahl umgewandelt. Ist X eine Liste, werden alle Elemente vermindert; ist X eine Struktur, werden alle Zahlfelder vermindert, sofern kein bestimmtes Feld (Wertnomen) angesprochen wird (FF-068).
  * `immer` in `und verliert dabei immer N <Einheit>` bedeutet, dass der Wert in jedem Schleifendurchlauf um N vermindert wird. Ohne `immer` (`und verliert dabei N <Einheit>`) wird er nur einmal um N vermindert.
  * Bei Strukturen bezeichnet das Wertnomen das gleichnamige Feld.
* REQ-SYN-17 (Einheiten): Einheiten werden geparst und im AST gespeichert, aber nicht geprüft und haben – außer Währungen (REQ-SYN-02) – keinen Einfluss auf Typ oder Ausgabe. Der Lexer trennt ein Währungssymbol von einer direkt vorangehenden Zahl (`5000€`).
* REQ-SYN-18 (Ein- und Ausgabe):
  * `gibt … aus` und `sagt` sind gleichwertig. `X sagt: "<Text>"` gibt den Text aus. `X sagt.` ohne Wertnomen oder Text ist ungültig. Bei der Ausgabe eines Textes muss vor dem öffnenden Anführungszeichen ein Doppelpunkt gefolgt von einem Leerzeichen stehen; sonst ist die Ausgabe ein Syntaxfehler. Das gilt auch in Inversionsstellung (`sagt Anna: "gleich"`) und mit Plural-Subjekt (`sagen die zwei: "…"`).
  * Jede Ausgabeanweisung endet mit einem Zeilenumbruch `\n`, auch eine Eingabeaufforderung (`fragt nach …: "…"`).
  * Gleitkommazahlen werden mit Dezimalkomma in der kürzesten exakten Darstellung ausgegeben (z. B. `1,25`, `5,0`).
  * Programmausgaben erfolgen auf stdout in UTF-8.
  * Eingabe: Es wird genau eine Zeile gelesen; der Zeilenumbruch bestätigt die Eingabe. Wird ein mehrzeiliger Text eingefügt, wird nur die erste Zeile übernommen und der Rest des Eingabepuffers verworfen.
  * Leere Eingabe (nur Enter): `0` bei `int`, `0,0` bei `double`, bei Strings `""` (leerer String, Länge 0).
  * Dateiende (EOF): Wie in C++ erhält die Variable den Wert einer leeren Eingabe (`0`, `0,0` bzw. `""`), und das Programm läuft weiter (FF-082). Zusätzlich gibt das Programm einen Hinweis aus, dass die Datei leer ist; er erscheint wie der Hinweis bei einer Zahlenabfrage auf stdout mit dem Präfix `[HINWEIS]:`.
  * Typ bei der Erstzuweisung durch eine Eingabe: Maßgeblich ist die erste Zuweisung an die Variable nach der Eingabe. Legt sie den Typ nicht eindeutig fest, wird die nächste Zuweisung geprüft, danach die übernächste, bis zur letzten Zuweisung. Legt auch die letzte den Typ nicht eindeutig fest, ergibt eine Zahl-Eingabe („Eingabe einer Zahl“, `Synonyme.md`, Abschnitt 1) `double` und eine Wert-Eingabe („Eingabe eines Werts“) `str`. Lässt sich nicht zwischen Zahl und Wert unterscheiden, ist der Typ `str`.
  * Ist der Typ bereits festgelegt und wird bei einer Zahlenabfrage ein Buchstabe oder Text eingegeben, wird er nach REQ-SYN-02 umgewandelt. Dabei gibt das Programm einen Hinweis aus. Er erscheint auf stdout, beginnt mit dem Präfix `[HINWEIS]:` und enthält nur den Text, ohne Datei, Zeile und Spalte (NFR-03). Text: `[HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die Zahl <Wert> umgewandelt.` (FF-098)
  * Eine Eingabe wird nie als Platzhalter ausgewertet: Spitze oder eckige Klammern in einer Eingabe bleiben unverändert (sie werden automatisch escaped), da der Benutzer des Programms dessen Variablen nicht kennt (FF-101). Gibt der Benutzer bei `Anna fragt nach einem Namen: "Wie heißt du?"` den Text `<Paul>` ein, ist der Wert von `Anna` `<Paul>` (FF-112, FF-123): Die Länge ist 6, umgewandelt wird die Byte-Summe von `<Paul>`, `Anna` ist gleich dem Literal `"\<Paul\>"` (das eine wörtliche Klammer schreibt), in eine Datei wird `<Paul>` geschrieben, und die Ausgabe ist `<Paul>`. Bei einer Zahlenabfrage wird jedes Zeichen der Eingabe (auch die Klammern) nach REQ-SYN-02 umgewandelt (FF-112).
  * Platzhalter werden nur einmal ausgewertet, und zwar im String-Literal des Quelltexts; Werte aus Variablen und Eingaben werden nie erneut ausgewertet (FF-089, FF-123).

### Semantik von Dialogen, Schleifen & Zufall
* REQ-SEM-01 (Dialog-Interpolation & Berechnung):
  * Bei `A fragt B: "..."` und B `antwortet: "..."` werden beide Strings im Terminal ausgegeben. B darf auch antworten, ohne gefragt worden zu sein.
  * Platzhalter: Steht im String-Literal einer Ausgabe ein Variablenname oder eine Rechnung in spitzen oder eckigen Klammern (`<Flurina>`, `[Flurina]`, `<Gelgia durch Flurina>`, `<Gelgia + Flurina>`; Beispiele 13, 14, 41), wird zur Laufzeit der aktuelle Wert eingesetzt; eine Rechnung wird dabei dynamisch ausgeführt (FF-069, FF-089).
    * Beide Klammerarten sind erlaubt (FF-089).
    * Rechnungen dürfen mit Rechenzeichen (`+`, `-`, `*`, `/`) oder mit Wörtern (`plus`, `minus`, `mal`, `durch`) geschrieben werden (FF-089).
    * Platzhalter gelten bei jeder Ausgabe (String-Literale von `sagt:`, `gibt … aus`, `ruft`, `flüstert`, `fragt`, `antwortet:` und ihren Synonymen), im String-Literal einer Eingabeaufforderung (`fragt nach einer Zahl: "…"`, FF-112), beim Schreiben in Dateien (`notiert sich:`, `schreibt sich auf:`, `wird mit: … überschrieben` und ihre Synonyme) (FF-089, FF-101) und in allen Argumenten von Funktionsaufrufen (FF-113), allgemein in allen String-Literalen, auch in Zuweisungen (`Paul heißt "<Emma>".`) (FF-125). Ohne Anführungszeichen ist ein Platzhalter gleichbedeutend mit dem Variablennamen bzw. der Rechnung (REQ-SYN-01, FF-131). Die Schreibweise mit `\` für wörtliche Klammern gilt damit in allen String-Literalen. Ein eingesetzter Wert wird nicht erneut ausgewertet (FF-089, FF-123). Beispiel mit `Flurina merkt sich: 'Flurina übernimmt einen Text, welcher "Anna" heißt. Anna sagt …'` und `Emma ist 22. Emma übergibt Flurina "<Emma>".` (FF-102, FF-113; ersetzt das Beispiel aus FF-089):
      * `Anna sagt ihren Wert.` gibt `22` aus.
      * `Anna sagt: "Ich heiße <Anna>.".` gibt `Ich heiße 22.` aus.
      * `Anna sagt: "Ich heiße Anna.".` gibt `Ich heiße Anna.` aus.
      * `Anna` erhält dabei den String `"22"`, da das Argument in Anführungszeichen steht (FF-125).
    * Wörtliche Klammern werden mit `\` geschrieben (REQ-LEX-03): `Anna sagt: "\[HINWEIS\] 3 \< 5".` gibt `[HINWEIS] 3 < 5` aus. Das gilt für beide Klammerarten und für öffnende und schließende Klammern (`\[`, `\]`, `\<`, `\>`).
    * Unbekannter Name in Klammern: Steht in den Klammern ein Name, der keine bekannte Variable ist (auch innerhalb einer Rechnung), ist das ein Fehler zur Compile-Zeit (FF-101). Meldung: `[FEHLER]: Es wird eine nicht existierende Variable aufgerufen.` Datei (Hauptprogramm oder Bibliothek), Zeile und Spalte stehen nach NFR-03 vor dem Text; die bisherigen drei Fassungen mit „In der Zeile …“ (FF-101, FF-116) entfallen damit (FF-120).
    * Platzhalter im String-Literal einer Eingabeaufforderung werden ausgewertet: Bei `Anna fragt nach einer Zahl: "Wie alt ist <Paul>?"` wird der Wert von `Paul` ausgegeben; ist `Paul` nicht definiert, ist das ein Fehler (FF-112).
    * Eingaben des Benutzers werden nie als Platzhalter ausgewertet; Klammern darin werden automatisch escaped (REQ-SYN-18, FF-101, FF-112).
  * Text außerhalb dieser Klammern wird unverändert ausgegeben, auch eine Zahl, die einer erfragten Rechnung entspricht: Rechnungen werden nur ausgeführt, wenn sie in spitzen oder eckigen Klammern stehen (FF-101). Bei `Gelgia fragt nach einer Zahl. Flurina ist 20. Gelgia fragt Flurina: "Wie alt sind wir zusammen?". Flurina antwortet: "Wir sind zusammen 45.".` gibt das Programm bei der Eingabe 30 `Wir sind zusammen 45.` aus (FF-069, FF-101).
  * Welche Rechenoperation erfragt wurde, erkennt der Parser anhand der Fragewörter (`Synonyme.md`, Abschnitt 9); wurden mehrere Rechenoperationen durchgeführt, wird die gemeinte per Backtracking ermittelt. Jedes Fragewort zählt gleich; Vergleichswörter (z. B. `älter`, `schwerer`, `größer`) sind Fragewörter der Differenz wie `mehr` und `weniger`. Enthält eine Frage Fragewörter mehrerer Operationen:
    * Eine Rechnung in einem Platzhalter (`<Gelgia durch Flurina>`, Beispiel 14) gibt die Operation selbst an.
    * Sonst (z. B. bei `rechnet es aus`) haben Multiplikation und Division Vorrang vor Addition und Subtraktion. Kommen zwei gleichrangige Operationen vor, gilt die zuerst genannte.
    * `Um welchen Faktor bin ich älter als du?` enthält `Faktor` (Quotient) und `älter` (Differenz) und ergibt den Quotienten. `Wie viel älter bin ich als du?` ergibt die Differenz (Beispiele 12, 13).
    * Dieselbe Rangfolge gilt für Rechnungen außerhalb von Fragen (REQ-SYN-14).
  * Die Werte von A und B müssen zur Compile-Zeit nicht bekannt sein (sie dürfen aus Schleifen, Berechnungen, Eingaben usw. stammen); die Variablen selbst müssen zur Compile-Zeit bekannt sein.
  * Enthält der Antwort-Satz vorab `B rechnet es aus und merkt sich das Ergebnis, und antwortet:`, wird das Ergebnis der erfragten Operation in B gespeichert: `B = A + B` bzw. `B = A * B` bzw. `B = A - B` bzw. `B = A / B` (je nach erfragter Operation; es gilt immer „Frager op Gefragter“); ein Platzhalter `<B>` gibt danach diesen Wert aus (Beispiel 13). Ohne `und merkt sich das Ergebnis` (`B rechnet es aus, und antwortet:`) ändert die Antwort keine Variable.
* REQ-SEM-02 (Schleifen-Semantik):
  * Schleifenform: Steht `solange` vor dem Schleifenkörper (`Solange Anna größer als 2 ist, "…"`, `Solange, bis Flurina 6 ist, "…"`), ist es eine while-Schleife. Steht `solange` nach dem Schleifenkörper bzw. der Aktion (`"…", solange Anna größer als 2 ist.`, Beispiele 8, 10, 43–45), ist es eine do-while-Schleife. Das Komma direkt nach `solange` ist optional.
  * Zählschleife (`solange, bis X N ist`): Bedingung `X <= N`; am Ende jedes Schleifendurchlaufs wird automatisch `X += 1` eingefügt (bei `double`: `X += 1,0`). N darf ein Literal oder ein Bezeichner sein. Ist `X` schon vor der Schleife größer als `N`, wird eine while-Schleife gar nicht begonnen; eine do-while-Schleife läuft mindestens einmal durch.
  * Automatische Schrittweite: Es gibt sie nur bei `bis` (siehe oben) und bei einem Vergleich mit `als` (`solange <Variable/Feld> größer als … ist` → die Variable wird am Ende jedes Durchlaufs um 1 verringert; `solange <Variable/Feld> kleiner als … ist` → um 1 erhöht). Ausschlaggebend ist das Wort `bis` bzw. `als`.
  * Bei `continue` wird die Schrittweite ausgeführt (Beispiel 43). Bei `break` wird sie nicht ausgeführt, weil die Schleife nicht weiterläuft (Beispiel 44) (FF-062, FF-086; die Angabe zu `break` in der Antwort zu FF-023 ist damit ersetzt).
  * Ohne `bis` bzw. `als` (z. B. `solange, Flurina kleiner 6 ist`, Beispiel 10) gibt es keine automatische Schrittweite; die Schleife ist dann eine gewollte Endlosschleife, in die selbst eine Abbruchbedingung eingebaut werden muss.
  * `kleiner` bedeutet auch in Schleifen `<`, `kleiner gleich` `<=`; entsprechend `größer` und `größer gleich`.
  * Die Schreibweise `solange dass` entfällt.
  * Wird die Schleifenvariable im Schleifenkörper nie verändert, wird eine Warnung ausgegeben. Bei einer erkennbaren Endlosschleife wird eine Warnung ausgegeben.
  * `wird dieser Schleifendurchgang übersprungen` (und Synonyme, darunter `abgebrochen`) beendet den aktuellen Durchlauf (`continue`, Beispiel 43); `wird diese Schleife abgebrochen` (und Synonyme, darunter `übersprungen`) beendet die Schleife (`break`, Beispiel 44). Unterschieden wird an `Schleifendurchgang` bzw. `Schleife`. Nur innerhalb von Schleifen zulässig.
* REQ-SEM-03 (Zufallszahlen-Grenzen & Generator):
  * Bei der Phrase `zwischen A und B` gelten strikte (exklusive) Grenzen `(A, B)`:
    * Für Ganzzahlen (`int`): Zufallszahl im effektiven Bereich `[A+1, B-1]` (ganzzahlig).
    * Für Gleitkommazahlen (`double`): Zufallszahl im effektiven Bereich `[A+10^{-70}, B-10^{-70}]`.
    * Sind die Grenzen gemischt (eine Ganzzahl, eine Gleitkommazahl), gilt die Gleitkomma-Regel.
  * Compile-Fehler bei leerem effektiven Intervall:
    * Ganzzahlen: `B - A < 2` (d. h. `A+1 > B-1`).
    * Gleitkommazahlen: `B - A <= 2 * 10^{-70}`.
  * Konstante Faltung (nur Ganzzahlen): Ist `B - A == 2`, so ist der einzige gültige Wert `A+1 = B-1`; der Compiler ersetzt den Ausdruck durch dieses konstante Literal (z. B. `zwischen 5 und 7` $\rightarrow$ `6`).
  * Bereichsabbildung für Ganzzahlen: `min_eff + (r_int mod (max_eff - min_eff + 1))`.
  * Gleitkommazahlen: Zuerst wird aus der Ganzzahl-Tabelle eine Ganzzahl im ganzzahligen Teil des Bereichs gewählt (bei `zwischen 5 und 10,1`, effektiv `[5 + 10^{-70}, 10,1 - 10^{-70}]`, eine Zahl von 5 bis 10) und zu `double` umgewandelt. Dann wird ein Bruchteil aus der Gleitkomma-Tabelle (Werte im Intervall `(0, 1)`) gewählt und addiert.
    * Ist die Summe aus Ganzzahl und Bruchteil kleiner als die Untergrenze (z. B. bei `zwischen 5,1 und 10,1` die Ganzzahl 5 und ein Bruchteil bis 0,1), wird der Bruchteil angepasst: `(<Bruchteil> / 10) + <Bruchteil der Untergrenze>`; das Ergebnis wird zur Ganzzahl addiert. Untergrenze ist die effektive Untergrenze. Beispiel: `zwischen 5,1 und 10,1` (effektive Untergrenze `5,1 + 10^{-70}`), Ganzzahl 5, Bruchteil 0,08 → `(0,08 / 10) + (0,1 + 10^{-70}) = 0,108 + 10^{-70}` → Zufallszahl `5,108 + 10^{-70}` (FF-070, FF-090).
    * Liegt die Ganzzahl innerhalb des Bereichs (z. B. 8), bleibt der Bruchteil unverändert.
    * Obere Grenze: Liegt die Summe über der Obergrenze, gilt dieselbe Formel `(<Bruchteil> / 10) + <Bruchteil der Untergrenze>` (FF-090, FF-103). Ablauf:
      1. Die Formel wird auf den gewählten Bruchteil angewendet.
      2. Liegt die Summe noch immer über der Obergrenze, wird die Formel ein zweites Mal angewendet, und zwar auf das Ergebnis der ersten Anwendung (kein neuer Bruchteil aus der Tabelle).
      3. Liegt die Summe auch dann über der Obergrenze oder ist die Obergrenze eine ganze Zahl (z. B. `10,0`), wird eine neue Ganzzahl gewählt; der zuletzt berechnete Bruchteil wird beibehalten und zur neuen Ganzzahl addiert. Für diese Summe gelten wieder die Regeln dieses Abschnitts.
    * Beispiel aus der Antwort zu FF-103: `zwischen 5,8 und 10,2`, effektiv `[5,8 + 10^{-70}, 10,2 - 10^{-70}]`; Ganzzahl 10, Bruchteil 0,75. Der Bruchteil der Untergrenze ist `0,8 + 10^{-70}`.
      1. `(0,75 / 10) + (0,8 + 10^{-70}) = 0,875 + 10^{-70}` → `10,875 + 10^{-70}` liegt über der Obergrenze.
      2. `((0,875 + 10^{-70}) / 10) + (0,8 + 10^{-70}) = 0,8875 + 1,1 * 10^{-70}` → `10,8875 + 1,1 * 10^{-70}` liegt über der Obergrenze.
      3. Neue Ganzzahl, z. B. 5: `5 + 0,8875 + 1,1 * 10^{-70}` liegt im Bereich (größer als `5,8 + 10^{-70}`) → Zufallszahl `5,8875 + 1,1 * 10^{-70}`.
  * `X sagt eine zufällige Zahl zwischen A und B` weist X die Zufallszahl zu und gibt sie aus.
  * Bei `wählt ein <Liste> aus` wird ein zufälliges Element im Indexbereich `[0, Länge - 1]` gewählt.
  * Master-Tabellen: `(Index, Sprung-Index, Wert)` in `Mastertabelle_Ganzzahl.txt` und `Mastertabelle_Gleitkommazahl.txt` (je 250 001 Einträge). Die Sprung-Indizes jeder Tabelle bilden einen einzigen Zyklus über alle Einträge. Sie werden bei der Installation als Textdateien mitgeliefert; jeder Benutzer kann eine eigene Master-Tabelle verwenden.
  * Erzeugung des Werte-Arrays bei der Kompilierung:
    1. Der Kompiler wählt einen zeitabhängigen Startindex (vergleichbar mit `srand(time(NULL)); Startindex = rand() % 250001;` in C).
    2. Der Wert an diesem Index wird in eine 256-Bit-Zahl umgewandelt und an den Anfang des Werte-Arrays geschrieben.
    3. Der Kompiler springt zum angegebenen Sprung-Index und schreibt dessen Wert als nächsten Wert in das Array; dies wird wiederholt, bis der Sprung-Index des aktuellen Index der Startindex ist.
    4. Ein Hilfsarray mit 250 001 Einträgen, mit `-1` initialisiert, merkt sich die besuchten Indizes, damit kein Index doppelt besucht wird. Am Ende müssen alle Indizes besucht worden sein; ein fehlender Index ist damit erkennbar.
    5. Das Hilfsarray wird nach der Kompilierung verworfen. Im erzeugten Programm wird nur das Werte-Array gespeichert, nicht die ganze Tabelle.
  * Laufzeit: Jeder Programmstart desselben Kompilats verwendet dasselbe Werte-Array. Bei der ersten Zufallszahl leitet das erzeugte Programm den Index in das Array aus der Systemzeit ab, analog zu `srand(time(NULL))` in C (vergleichbar mit Schritt 1). Für jede weitere Zufallszahl im selben Programmlauf wird ein Zähler um 1 erhöht; der Eintrag mit dem Index 250 000 wird noch verwendet, danach springt der Zähler auf 0 (FF-070, FF-090). Index und Sprung-Index der Master-Tabellen werden im erzeugten Programm nicht gespeichert (FF-070).
  * Der erste Index hängt nur von der Systemzeit ab, nicht von einem gesetzten Seed (FF-090). Die Umgebungsvariable `DEUTSCH_ZUFALL_SEED` (F-063) entfällt ganz, auch für Tests und für den Startindex bei der Kompilierung (FF-103).
* REQ-SEM-04 (Nachgestellte Bedingung): `, wenn dies …` ist bei allen Ausgabeanweisungen zulässig; `dies` bezeichnet das, was die Anweisung ausgibt (in `Flurina sagt sein Alter, wenn dies kleiner als 0 ist.` das Alter), nicht die Variable, die als Subjekt des Satzes steht. In `X sagt …, wenn dies … ist solange, bis …` ist `solange, bis …` eine Schleife um die bedingte Ausgabe (mit Erhöhung am Ende jedes Durchlaufs), `wenn dies …` eine Bedingung vor der Ausgabe.
* REQ-SEM-05 (Verzweigungen):
  * Als einzeilige Aktion sind alle `single_loop_action`s erlaubt (insbesondere alle `io_statement`s) sowie `loop_control`.
  * `sonst` ohne nachgestellte Bedingung (`…, sonst <Aktion>`) fängt alle übrigen Fälle ab und steht als letzte Alternative der Wenn-Anweisung. Mit nachgestellter Bedingung (`…, sonst <Aktion>, falls <Bedingung>`) gilt die Aktion nur, wenn keine der vorhergehenden Bedingungen und diese Bedingung zutrifft.
  * `Falls` ist gleichwertig zu `Wenn` (weitere Synonyme: `Synonyme.md`, Abschnitt 6); `dann` nach der Bedingung ist optional.
* REQ-SEM-06 (Laufzeitfehler):
  * Bei einem Laufzeitfehler gibt das Programm nur einen Text aus, der die Art des Fehlers beschreibt, und endet mit dem Exit-Code `8` (Laufzeitfehler, NFR-04). Beispiel: `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` (Division durch 0, FF-082, FF-109).
  * Laufzeitfehler sind nur Fehler, die erst während der Ausführung entstehen (z. B. eine Division durch eine Variable, in die 0 eingegeben wurde). Steht ein Fehler bereits zur Compile-Zeit fest (z. B. eine Division durch das Literal 0), ist er ein Fehler des Kompilers (FF-098).
  * Ausnahme Dateifehler (Datei kann nicht angelegt werden, keine Rechte, ungültiges UTF-8 beim Lesen): Das Programm endet mit dem Exit-Code `3` (Dateifehler, NFR-04); die internen Fehlercodes liegen im Bereich 200–299 (FF-087, REQ-SYN-06). Texte: REQ-SYN-06 (FF-109).
  * Die internen Fehlercodes der übrigen Laufzeitfehler liegen im Bereich 700–799 (NFR-04).
  * Texte der Laufzeitfehler beim Löschen und Herausnehmen aus Listen: REQ-SYN-13.
  * Alle Laufzeitfehler beginnen mit dem Präfix `[LAUFZEITFEHLER]:`, auch die Division durch 0 (FF-041, FF-071, FF-109).
  * Bei normalem Programmende ist der Exit-Code `0`.
  * Die Meldung erscheint auf stderr und enthält keine Zeilennummer im `.deu`-Quelltext (FF-071).
  * Erzeugte Programme erhalten keine Kommandozeilenargumente (FF-071).

---

## 5. Nicht-funktionale Anforderungen & Zielarchitektur
* NFR-01 (Zielarchitektur): Erzeugung nativer Binärdateien für x86-64 unter Linux über `AST $\rightarrow$ LLVM IR $\rightarrow$ LLVM-Backend/Linker`. Windows oder MacOS werden vorerst nicht unterstützt.
  * Der Kompiler ist ein eigenständiges Produkt: Nach seiner Installation muss auf dem Gerät nichts weiter installiert werden. Unter Linux ist der Linker `ld` das einzige externe Werkzeug.
  * Der Kompiler übersetzt die Sprache ohne Zwischenschritt über eine andere Programmiersprache in ein ausführbares Programm.
  * Die LLVM-Bibliotheken werden statisch in den Kompiler eingebunden, damit Benutzer nichts nachinstallieren müssen.
  * Unterstützte LLVM-Versionen: Mindestversion ist die LLVM-Version, die die zweitneueste LTS-Version von Ubuntu standardmäßig installiert bzw. über den Standardweg installieren lässt; höchste unterstützte Version ist die LLVM-Version der neuesten Fedora-Version. Maßgeblich sind die Versionen der Werkzeuge, nicht die Distribution.
  * Zum Bauen des Kompilers wird ein C++-Compiler mit C++20-Unterstützung benötigt.
  * Der Kompiler und die von ihm erzeugten Programme sind unabhängig von Systembibliotheken. Erzeugte Programme greifen nicht auf die libc zu. Kompiler und erzeugte Programme laufen unabhängig davon, ob die Distribution glibc oder musl verwendet und auf welcher Distribution der Kompiler gebaut wurde.
  * Bibliotheken dürfen intern als einzelne Objektdateien vorgehalten werden.
  * Ein Installationsskript passt die Umgebungsvariablen so an, dass der Kompiler mit `deutsch …` aufgerufen werden kann. Es installiert auch die Master-Tabellen (REQ-SEM-03).
* NFR-02 (Fehlerdiagnose): Lexikalische, syntaktische und semantische Fehler liefern exakte Zeilen- und Spaltennummern. Zeilen und Spalten werden ab 1 gezählt, Spalten in Unicode-Codepoints; CRLF und LF gelten als ein Zeilenumbruch. Ein Tabulator zählt als eine Spalte (FF-050).
* NFR-03 (Meldungen):
  * Format: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: <Text>` für Fehler, `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: <Text>` für Warnungen und `[HINWEIS]: <Datei>:<Zeile>:<Spalte>: <Text>` für Hinweise (FF-049, FF-110, FF-120). Hinweise haben dieselbe Schwere wie Warnungen.
    * Das Format gilt für alle Meldungen des Kompilers. Nach dem Präfix steht immer ein Doppelpunkt (FF-120).
    * Der Dateiname steht immer in der Meldung, auch wenn nur eine Datei übergeben wird (FF-120).
    * Angaben wie „In der Zeile <Zeilennummer>“ oder „an der Position <Position>“ entfallen in den Texten dieser Spezifikation, da Zeile und Spalte vor dem Text stehen (FF-120). Verweist ein Text auf eine andere Stelle als die der Meldung (z. B. die Zeile der Einbindung in REQ-MOD-02 oder Aufrufe in anderen Bibliotheken in REQ-SYN-08), bleibt diese Angabe im Text.
    * Meldungen ohne Stelle im Quelltext (z. B. falsche Codierung, fehlende oder leere Datei, REQ-FILE-04 bis REQ-FILE-08) enthalten nur den Dateinamen statt Datei, Zeile und Spalte: `[FEHLER]: <Datei>: <Text>`, entsprechend `[WARNUNG]: <Datei>: <Text>`.
    * Laufzeitfehler des erzeugten Programms (`[LAUFZEITFEHLER]:`, REQ-SEM-06) und die Hinweise bei Eingaben (REQ-SYN-18) sind keine Meldungen des Kompilers; für sie gilt dieses Format nicht.
  * Fehler und Warnungen werden auf stderr ausgegeben, Hinweise auf stdout.
  * Der Parser läuft vollständig durch und sammelt alle Fehler, Warnungen und Hinweise; erst danach werden sie ausgegeben. Liegen nur Warnungen und Hinweise vor, werden diese ausgegeben und die Kompilierung wird fortgesetzt. Das gilt auch für ein nicht existierendes Hauptprogramm (REQ-FILE-07).
  * Im Fehlerfall erscheint vor dem Programmende ein Text, der den Fehler genauer beschreibt; er richtet sich nach dem internen Fehlercode (NFR-04).
  * Die in dieser Spezifikation vorgegebenen Texte sind die Grundlage der Meldungen.
  * Sprache: Deutsch. Fachbegriffe, die in deutschsprachigen Fachkreisen im Alltag international verwendet werden, werden nicht eingedeutscht, alle anderen schon.
  * Alle Fehler, Warnungen und Hinweise werden mit ihrer Bedeutung in `Fehlermeldungen.md` dokumentiert.
* NFR-04 (Fehlercodes und Exit-Codes):
  * Interne Fehlercodes (Fehlerfamilien):

    | Code | Bedeutung |
    |---|---|
    | `0` | Funktion erfolgreich beendet |
    | `1` | Allgemeiner Kompilierfehler |
    | `100–199` | CLI- und Aufruffehler |
    | `200–299` | Dateifehler |
    | `300–399` | Module und Bibliotheken |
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
    | `4` | Module und Bibliotheken |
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

  * Die Fehlercodes werden als `#define FEHLERCODENAME <Fehlercode>` in einer eigenen Header-Datei des Kompilers im Repository geführt (die negativen Codes für die Tests in einer Header-Datei im Ordner `tests`). Die Fehlercodes, die das erzeugte Programm benötigt, fügt der Kompiler fest in das erzeugte Programm ein.
  * Stammen die gesammelten Fehler aus mehreren Familien, endet der Kompiler mit dem Exit-Code `1` (Allgemeiner Kompilierfehler) (FF-049).
  * Stammen sie aus derselben Familie, endet der Kompiler mit dem Exit-Code dieser Familie aus der Tabelle, z. B. `2` bei mehreren CLI- und Aufruffehlern (FF-049, FF-076).
  * Alle internen Codes einer Familie werden auf den Exit-Code ihrer Familie abgebildet (z. B. `100–199` → `2`, `200–299` → `3`, … `700–799` → `8`). Die internen Codes bestimmen den Meldungstext (NFR-03); die Meldungen sind verpflichtend (FF-076).

---

## 6. Beispielphrasen mit deren Äquivalent in klassischen Programmiersprachen:

### Beispiel 1
```text
Flurina heißt "Flurina".
Flurina gibt ihren Namen aus.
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
> `heißt` weist immer einen Text zu (REQ-SYN-01, FF-125). Da `Flurina` nicht in Anführungszeichen steht, ist die Variable gemeint: `Paul` erhält ihren Wert als String `"55"` (FF-131). Bei der Umwandlung der Zahl in einen Text gibt der Kompiler die Warnung `[WARNUNG]: <Datei>:2:<Spalte>: Die Zahl 55 wird bei „heißt“ in einen Text umgewandelt.` aus (FF-131, FF-134). Das Wertnomen `Namen` passt zum Typ `str`, die Ausgabe braucht daher keine weitere Umwandlung (REQ-SYN-10).

```text
Flurina ist 55.
Paul heißt Flurina.
Paul sagt seinen Namen.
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
> `tuscheln` und `leise sprechen` sind in `Synonyme.md` aufgenommen (FF-055).

```text
Paul heißt "Paul".
Paul flüstert/tuscheln/leise sprechen/etc seinen Namen.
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
> while-Schleife, da `Solange` vor dem Block steht (REQ-SEM-02).

```text
Flurina ist -8.
Emma hat den Wert 0.
Das Auto hat 100 km Reichweite.
Solange, bis Flurina 6 ist, "Flurina sagt ihren Wert/ihr Alter. Das Auto befördert Emma um 2 km und verliert dabei immer 2 km Reichweite.".
```

```python
Flurina: int = -8
Emma: int = 0
Auto: int = 100
while Flurina <= 6:
    print(Flurina)
    Emma += 2
    Auto -= 2
    Flurina += 1
```

```cpp
#include <iostream>

int main() {
    int Flurina = -8;
    int Emma = 0;
    int Auto = 100;
    while (Flurina <= 6) {
        std::cout << Flurina << std::endl;
        Emma += 2;
        Auto -= 2;
        Flurina += 1;
    }
    return 0;
}
```

### Beispiel 10
> do-while-Schleife ohne automatische Schrittweite (kein `bis`/`als`): gewollte Endlosschleife; laut REQ-SEM-02 wird eine Warnung ausgegeben. Die Äquivalente sind als do-while-Schleife geschrieben.

```text
Flurina ist -8.
Flurina sagt ihren Wert/ihr Alter/etc solange, Flurina kleiner 6 ist.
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
> Wie Beispiel 11 (FF-069, FF-089).

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Wie viel äter/schwerer/etc bin ich als du?".
Flurina antwortet: "Du bist um 5 Jahre/kilo/etc als du.".
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie viel äter/schwerer/etc bin ich als du?")
print(f"Du bist um 5 Jahre/kilo/etc als du.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie viel äter/schwerer/etc bin ich als du?" << std::endl;
    std::cout << "Du bist um 5 Jahre/kilo/etc als du." << std::endl;
    return 0;
}
```

### Beispiel 13
> `rechnet es aus und merkt sich das Ergebnis` speichert `Gelgia - Flurina` (Fragewort `älter`, `Synonyme.md`, Abschnitt 9) in `Flurina`; der Platzhalter `<Flurina>` gibt diesen Wert aus (REQ-SEM-01). Ohne `und merkt sich das Ergebnis` bliebe `Flurina` unverändert `20`.

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Wie viel äter/schwerer/etc bin ich als du?".
Flurina rechnet es aus/berechnet es/etc und merkt sich das Ergebnis, und antwortet: "Du bist um <Flurina> Jahre/kilo/etc als du.".
```

```python
Flurina: int = 20
Gelgia: int = 25
print(f"Wie viel äter/schwerer/etc bin ich als du?")
Flurina = Gelgia - Flurina
print(f"Du bist um {Flurina} Jahre/kilo/etc als du.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie viel äter/schwerer/etc bin ich als du?" << std::endl;
    Flurina = Gelgia - Flurina;
    std::cout << "Du bist um " << Flurina << " Jahre/kilo/etc als du." << std::endl;
    return 0;
}
```

### Beispiel 14
> `<Gelgia durch Flurina>` wird zur Laufzeit berechnet (REQ-SEM-01); `1,25` wird mit Dezimalkomma ausgegeben (REQ-SYN-18). Bei Division durch 0 endet das Programm mit dem Exit-Code `8` und der Meldung `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` auf stderr (REQ-SEM-06, FF-082, FF-109). Die Frage enthält die Fragewörter `Faktor` (Quotient) und `älter` (Differenz); ausgeführt wird die Rechnung im Platzhalter. Ohne Rechnung im Platzhalter (z. B. mit `rechnet es aus`) gälte ebenfalls der Quotient, da Division Vorrang vor Subtraktion hat (REQ-SEM-01).

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Um welchen Faktor bin ich äter/schwerer/etc als du?".

Flurina antwortet: "Du bist um den Faktor <Gelgia durch Flurina> älter/schwerer/etc als ich.".
```

```python
import sys

Flurina: int = 20
Gelgia: int = 25
print(f"Um welchen Faktor bin ich äter/schwerer/etc als du?")

if Flurina != 0:
    print(f"Du bist um den Faktor {str(Gelgia / Flurina).replace('.', ',')} älter/schwerer/etc als ich.")
else:
    print("[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen", file=sys.stderr)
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
    std::cout << "Um welchen Faktor bin ich äter/schwerer/etc als du?" << std::endl;

    if(Flurina != 0) {
        std::cout << "Du bist um den Faktor " << Kommazahl(Gelgia / (Flurina * 1.0)) << " älter/schwerer/etc als ich." << std::endl;
    }
    else {
        std::cerr << "[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen" << std::endl;
        return 8;
    }
    return 0;
}
```

### Beispiel 15
> Ohne `zusammen` angepasst (FF-056); `multipliziert Flurina und Gelgia` ist gültig (FF-081). `berechnet das Produkt` verlangt `von` (REQ-SYN-14).

```text
Flurina ist 20.
Gelgia ist 25.
Emma berechnet das Produkt von/multipliziert Flurina und Gelgia, und sagt das Ergebnis.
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
> Wie Beispiel 15 (FF-081).

```text
Flurina ist 20.
Gelgia ist 25.
Emma berechnet das Produkt von/multipliziert Flurina und Gelgia. Emma sagt ihren Wert/Größe/Alter/etc.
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
> Die Eingabe ist die erste Zuweisung, und `Flurina` wird danach kein Typ zugewiesen: Typ `double` (REQ-SYN-18, FF-057). Es wird genau eine Zeile gelesen; leere Eingabe und Dateiende (EOF) ergeben `0,0` (FF-082), bei Dateiende mit dem Hinweis, dass die Datei leer ist (REQ-SYN-18; in den Äquivalenten als Kommentar vermerkt), ein Text wird mit einem Hinweis (`[HINWEIS]:`, FF-082) in die UTF-8-Byte-Summe umgewandelt (REQ-SYN-02). Text des Hinweises: `[HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die Zahl <Wert> umgewandelt.` (FF-098); `<Wert>` ist eine Gleitkommazahl und wird mit Dezimalkomma ausgegeben (REQ-SYN-18).

```text
Flurina fragt nach einer Zahl/einem Alter/einem Gewicht/etc.
```

```python
try:
    Eingabe: str = input()
except EOFError:
    Eingabe = "" # Dateiende wie leere Eingabe (FF-082)
    # hier gibt das Programm den Hinweis aus, dass die Datei leer ist (REQ-SYN-18)
if Eingabe == "":
    Flurina: float = 0.0
else:
    try:
        Flurina = float(Eingabe.replace(",", "."))
    except ValueError:
        Flurina = float(sum(Eingabe.encode("utf-8")))
        print(f'[HINWEIS]: Die Eingabe "{Eingabe}" ist keine Zahl und wird in die Zahl {str(Flurina).replace(".", ",")} umgewandelt.')
```

```cpp
#include <iostream>
#include <string>
#include <algorithm>
#include <stdexcept>

int main() {
    std::string Eingabe;
    if (!std::getline(std::cin, Eingabe)) { // bei Dateiende bleibt Eingabe leer (FF-082)
        // hier gibt das Programm den Hinweis aus, dass die Datei leer ist (REQ-SYN-18)
    }
    double Flurina = 0.0;

    if (!Eingabe.empty()) {
        std::string Zahl = Eingabe;
        std::replace(Zahl.begin(), Zahl.end(), ',', '.');
        try {
            std::size_t Gelesen = 0;
            Flurina = std::stod(Zahl, &Gelesen);
            if (Gelesen != Zahl.size()) {
                throw std::invalid_argument("keine Zahl");
            }
        } catch (const std::exception&) {
            unsigned long long Summe = 0;
            for (unsigned char c : Eingabe) {
                Summe += c;
            }
            Flurina = static_cast<double>(Summe);
            // Summe ist ganzzahlig: kürzeste Darstellung mit Dezimalkomma ist "<Summe>,0"
            std::cout << "[HINWEIS]: Die Eingabe \"" << Eingabe << "\" ist keine Zahl und wird in die Zahl " << Summe << ",0 umgewandelt." << std::endl;
        }
    }
    return 0;
}
```

### Beispiel 18
> Wert-Eingabe ohne spätere Typzuweisung: Typ `str` (REQ-SYN-18, FF-057). Es wird genau eine Zeile gelesen; leere Eingabe und Dateiende (EOF) ergeben den leeren String `""` (Länge 0). Bei Dateiende gibt das Programm zusätzlich den Hinweis aus, dass die Datei leer ist (REQ-SYN-18; in den Äquivalenten als Kommentar vermerkt).

```text
Flurina fragt nach einer Eingabe/einem Namen/etc.
```

```python
try:
    Flurina: str = input()
except EOFError:
    Flurina = "" # Dateiende wie leere Eingabe (FF-082)
    # hier gibt das Programm den Hinweis aus, dass die Datei leer ist (REQ-SYN-18)
```

```cpp
#include <iostream>
#include <string>

int main() {
    std::string Flurina;
    if (!std::getline(std::cin, Flurina)) {
        // Dateiende: hier gibt das Programm den Hinweis aus, dass die Datei leer ist (REQ-SYN-18)
    }
    return 0;
}
```

### Beispiel 19
> Wie Beispiel 18; auch die Eingabeaufforderung endet mit einem Zeilenumbruch (REQ-SYN-18). Bei Dateiende bleibt `Flurina` in C++ leer und wird wie eine leere Eingabe behandelt (FF-082).

```text
Flurina fragt nach einer Eingabe/einem Namen/etc: "Kannst du mir bitte etwas sagen?".
```

```python
try:
    print("Kannst du mir bitte etwas sagen?")
    Flurina: str = input()
except EOFError:
    Flurina = "" # Dateiende wie leere Eingabe (FF-082)
    # hier gibt das Programm den Hinweis aus, dass die Datei leer ist (REQ-SYN-18)
```

```cpp
#include <iostream>
#include <string>

int main() {
    std::string Flurina;
    std::cout << "Kannst du mir bitte etwas sagen?" << std::endl;
    if (!std::getline(std::cin, Flurina)) {
        // Dateiende: hier gibt das Programm den Hinweis aus, dass die Datei leer ist (REQ-SYN-18)
    }

    return 0;
}
```

### Beispiel 20
```text
Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.
Flurina ist 22.
```

```python
if __name__ == "__main__":
    Flurina: int = 22
```

### Beispiel 21
> Unbenannte Parameter heißen `A`, `B`, … (REQ-SYN-07). Das öffnende `'` steht in derselben Zeile wie `merkt sich folgende Schritte:`, und die Sätze des Funktionskörpers stehen je in einer eigenen Zeile (REQ-LEX-02a); das gilt auch für die Beispiele 22–25.

```text
Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen.
Flurina zählt diese zwei Zahlen zusammen.
Flurina gibt das Ergebnis zurück.'.

Flurina werden die Zahlen 2 und 3 gegeben/übergeben.
```

```python
def Flurina(A: int, B: int) -> int:
    Ergebnis: int = A + B
    return Ergebnis

Flurina(2, 3)
```

```cpp
#include <iostream>

int Flurina(int A, int B) {
    int Ergebnis = A + B;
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
```

```python
def Flurina(Emma: int, Gelgia: int) -> int:
    Ergebnis: int = Emma + Gelgia
    return Ergebnis

Flurina(2, 3)
```

```cpp
#include <iostream>

int Flurina(int Emma, int Gelgia) {
    int Ergebnis = Emma + Gelgia;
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
```

```python
def Flurina(Emma: int, Gelgia: int) -> int:
    return Emma * Gelgia

Flurina(2, 3)
```

```cpp
#include <iostream>

int Flurina(int Emma, int Gelgia) {
    return Emma * Gelgia;
}

int main() {
    Flurina(2, 3);
    return 0;
}
```

### Beispiel 24
> Nur der Top-Level-Code des Hauptprogramms wird ausgeführt (REQ-MOD-08): bei `deutsch Hauptprogramm.deu Multiplikation.deu` nur `Emma übergibt …`, bei `deutsch Multiplikation.deu Hauptprogramm.deu` nur `Paul übergibt …`. Funktionen des eigenen Moduls werden unqualifiziert aufgerufen (REQ-MOD-05, FF-045); im Python-Äquivalent von `Multiplikation.py` daher `Flurina(2, 3)`.

Modul `Multiplikation`:

`Multiplikation.deu`:
```text
Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina multipliziert diese zwei Zahlen.
Flurina gibt das Produkt zurück.'.
Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Flurina zurückgibt.
```

`Multiplikation.py`:
```python
def Flurina(Emma: int, Gelgia: int) -> int:
    return Emma * Gelgia

if __name__ == "__main__":
    Paul: int = Flurina(2, 3)
```

`Hauptprogramm.deu`:
```text
Das Modul Multiplikation wird eingebunden/aufgerufen.
Emma übergibt Multiplikation.Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Multiplikation.Flurina zurückgibt.
```

`main.py`:
```python
import Multiplikation

if __name__ == "__main__":
    Emma: int = Multiplikation.Flurina(2, 3)
```


### Beispiel 25
> Im Hauptprogramm voll qualifiziert `Multiplikation.Flurina`, im Modul unqualifiziert `Flurina` (REQ-MOD-05, FF-045).

Modul `Multiplikation`:

`Multiplikation.deu`:
```text
Flurina merkt sich folgende Schritte: 'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina multipliziert diese zwei Zahlen.
Flurina gibt das Produkt zurück.'.

Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.
Paul übergibt Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Flurina zurückgibt.
```

`Multiplikation.py`:
```python
def Flurina(Emma: int, Gelgia: int) -> int:
    return Emma * Gelgia

if __name__ == "__main__":
    Paul: int = Flurina(2, 3)
```

`Hauptprogramm.deu`:
```text
Das Modul Multiplikation wird eingebunden/aufgerufen.
Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.
Emma übergibt Multiplikation.Flurina die Zahlen 2 und 3 und merkt sich die Zahl/das Ergebnis/etc, welches Multiplikation.Flurina zurückgibt.
```

`main.py`:
```python
import Multiplikation

if __name__ == "__main__":
    Emma: int = Multiplikation.Flurina(2, 3)
```

### Beispiel 26
> Dateinamen stehen mit oder ohne Pfad ohne Anführungszeichen (REQ-LEX-05). `Emma.txt` liegt im Ordner des erzeugten Programms (REQ-SYN-06); die Äquivalente zeigen den Fall, dass das Programm aus diesem Ordner gestartet wird. Existiert `Emma.txt` nicht, wird die Datei angelegt (FF-109). Bei Dateifehlern zur Laufzeit endet das Programm mit dem Exit-Code `3` (REQ-SEM-06, FF-087); die Meldung beginnt mit `[LAUFZEITFEHLER]:` und erscheint auf stderr (FF-071, FF-109), im Python-Äquivalent daher `file=sys.stderr`. Texte: REQ-SYN-06. Fehlt die Datei beim Lesen, wird sie nicht angelegt; das Programm endet mit `[LAUFZEITFEHLER]: Die Datei Emma.txt ist nicht vorhanden.` (FF-121).

```text
Emma.txt notiert sich: "Ich muss morgen Eier einkaufen gehen.".
Emma.txt wird mit: "Ich muss morgen Milch einkaufen gehen." überschrieben.
Emma.txt schreibt sich auf: "Morgen muss ich Fleisch kaufen.".
Flurina liest Emma.txt und merkt sich was drinnen steht.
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
> Typ der Liste: `list<double>` (REQ-SYN-01). `8` wird beim Hinzufügen mit Warnung (beim Kompilieren) zu `8,0` konvertiert (FF-064). Ist die Liste beim Löschen leer oder `55` beim Herausnehmen nicht in der Liste, endet das Programm mit einem Laufzeitfehler (Exit-Code `8`, Meldung auf stderr; REQ-SYN-13, REQ-SEM-06).

```text
Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2, 3, 55, 55,8 und 4.
Flurina zeigt Emma diese Liste.
Emma löscht die letzte Zahl der Liste.
Flurina fügt der Liste 8 hinzu.
Flurina nimmt aus sich die Zahl 55 heraus.
```

```python
import sys

Lisa: list = [1.0, 2.0, 3.0, 55.0, 55.8, 4.0]
Flurina: list = Lisa.copy()
Emma: list = Flurina
if len(Emma) == 0:
    print("[LAUFZEITFEHLER]: Es wird versucht aus der leeren Liste Emma einen Wert herauszunehmen.", file=sys.stderr)
    sys.exit(8)
Emma.pop()
Flurina.append(8.0)
if 55 in Flurina:
    Flurina.remove(55)
elif len(Flurina) == 0:
    print("[LAUFZEITFEHLER]: Es wird versucht einen, in der Liste nicht existenten Wert '55'. aus der leeren Liste Flurina herauszunehmen.", file=sys.stderr)
    sys.exit(8)
else:
    print("[LAUFZEITFEHLER]: Es wird versucht einen, in der Liste nicht existenten Wert '55'. aus der Liste Flurina herauszunehmen.", file=sys.stderr)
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
        std::cerr << "[LAUFZEITFEHLER]: Es wird versucht aus der leeren Liste Emma einen Wert herauszunehmen." << std::endl;
        return 8;
    }
    Emma.pop_back();
    Flurina.push_back(8.0);
    
    auto it = std::find(Flurina.begin(), Flurina.end(), 55);
    if (it != Flurina.end()) {
        Flurina.erase(it);
    }
    else if (Flurina.empty()) {
        std::cerr << "[LAUFZEITFEHLER]: Es wird versucht einen, in der Liste nicht existenten Wert '55'. aus der leeren Liste Flurina herauszunehmen." << std::endl;
        return 8;
    }
    else {
        std::cerr << "[LAUFZEITFEHLER]: Es wird versucht einen, in der Liste nicht existenten Wert '55'. aus der Liste Flurina herauszunehmen." << std::endl;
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
```text
Anna sagt eine zufällige Zahl zwischen 5 und 100.
```

```python
import random
Anna: int = random.randint(6, 99)
print(Anna)
```

```cpp
#include <iostream>
#include <random>

int main() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(6, 99);
    int Anna = dis(gen);
    std::cout << Anna << std::endl;
    return 0;
}
```

### Beispiel 32
> Effektiver Bereich `[5,0 + 10^{-70}, 100,0 - 10^{-70}]` (REQ-SEM-03); Typ `double`, Ausgabe mit Dezimalkomma (REQ-SYN-18). Die Äquivalente nähern den Abstand zur Grenze mit dem jeweils nächsten darstellbaren `double`-Wert an.

```text
Anna sagt eine zufällige Zahl zwischen 5,0 und 100,0.
```

```python
import math
import random

Anna: float = random.uniform(math.nextafter(5.0, 100.0), math.nextafter(100.0, 5.0))
print(str(Anna).replace(".", ","))
```

```cpp
#include <iostream>
#include <random>
#include <cmath>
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
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dis(std::nextafter(5.0, 100.0), std::nextafter(100.0, 5.0));
    double Anna = dis(gen);
    std::cout << Kommazahl(Anna) << std::endl;
    return 0;
}
```

### Beispiel 33
```text
"Äpfel", "Bananen", "Erdbeeren", "Orangen" und "Trauben" sind Obst.
Der Verkäufer wählt ein Obst aus.
```

```python
import random
Obst: list[str] = ["Äpfel", "Bananen", "Erdbeeren", "Orangen", "Trauben"]
Verkaeufer: str = random.choice(Obst)
```

```cpp
#include <iostream>
#include <vector>
#include <string>
#include <random>

int main() {
    std::vector<std::string> Obst = {"Äpfel", "Bananen", "Erdbeeren", "Orangen", "Trauben"};
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, Obst.size() - 1);
    std::string Verkaeufer = Obst[dis(gen)];
    return 0;
}
```

### Beispiel 34
```text
Flurina ist 20.

Flurina wird nun der Wert "Apfel" übergeben.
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
> `die zwei` bezieht sich auf `Anna` und `Paula` aus der Bedingung desselben Satzes (REQ-LEX-09). Der Text wird einmal ausgegeben (FF-085), wie in den Äquivalenten; `sagen` ist die Pluralform von `sagt`. Text-Ausgaben stehen mit Doppelpunkt vor dem Anführungszeichen (FF-102).

```text
Anna hat den Wert 55 und Paula hat den Wert 26.
Wenn Anna größer als Paula ist, dann sagt Anna ihren Wert, sonst sagt Paula ihren Wert, falls Anna kleiner ist.
Falls Anna und Paula gleich groß sind, sagen die zwei: "Wir sind gleich groß.".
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
Ein Spielbrett besteht aus 3 * 3 Feldern, wo Zeichenketten/Strings/Text hineingeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird "Apfel" hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird "Birne" hineingeschrieben.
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
> Speichern von `1,25` in `Flurina` (`int`): Rundung zur geraden Zahl ergibt `1`, mit Warnung beim Kompilieren (REQ-SYN-02); `<Flurina>` gibt `1` aus. Die Frage in den Äquivalenten ist an den Text angepasst. `berechnet den Quotienten von Gelgia und Flurina aus` ist gültig (REQ-SYN-14). Bei Division durch 0: Exit-Code `8`, Meldung `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` auf stderr (REQ-SEM-06, FF-082, FF-109).

```text
Flurina ist 20.
Gelgia ist 25.
Gelgia fragt Flurina: "Um welchen Faktor bin ich äter/schwerer/etc als du?".

Flurina berechnet den Quotienten von Gelgia und Flurina aus und merkt sich das Ergebnis.

Flurina antwortet: "Du bist um den Faktor <Flurina> älter/schwerer/etc als ich.".
```

```python
import sys

Flurina: int = 20
Gelgia: int = 25
print(f"Um welchen Faktor bin ich äter/schwerer/etc als du?")

if Flurina != 0:
    Flurina = round(Gelgia / Flurina) # round() rundet zur geraden Zahl
else:
    print("[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen", file=sys.stderr)
    sys.exit(8)

print(f"Du bist um den Faktor {Flurina} älter/schwerer/etc als ich.")
```

```cpp
#include <iostream>
#include <cmath>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Um welchen Faktor bin ich äter/schwerer/etc als du?" << std::endl;

    if(Flurina != 0) {
        Flurina = static_cast<int>(std::nearbyint(Gelgia / (Flurina * 1.0))); // rundet zur geraden Zahl
    }
    else {
        std::cerr << "[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen" << std::endl;
        return 8;
    }

    std::cout << "Du bist um den Faktor " << Flurina << " älter/schwerer/etc als ich." << std::endl;
    return 0;
}
```

### Beispiel 42
> `zusamemn` ist korrigiert (FF-056). `25 / 25 = 1,0` wird in `Flurina` (`int`) gespeichert (REQ-SYN-02). Bei Division durch 0: Exit-Code `8`, Meldung `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` auf stderr (REQ-SEM-06, FF-082, FF-109). `addiert` steht ohne `zusammen` (REQ-SYN-14).

```text
Flurina ist 20.
Gelgia ist 25.
Emma besitzt den Wert 5.

Flurina addiert Emma und Flurina, und dividiert Gelgia durch diese Summe.
```

```python
import sys

Flurina: int = 20
Gelgia: int = 25
Emma: int = 5

if (Emma + Flurina) != 0:
    Flurina = round(Gelgia / (Emma + Flurina)) # round() rundet zur geraden Zahl
else:
    print("[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen", file=sys.stderr)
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
        std::cerr << "[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen" << std::endl;
        return 8;
    }
    return 0;
}
```

### Beispiel 43
> Bei `continue` wird `Anna` vor dem nächsten Durchlauf verringert (REQ-SEM-02, FF-062); die Äquivalente sind angepasst. do-while-Schleife; für diesen Startwert ist die while-Schleife der Äquivalente gleichwertig.

```text
Anna ist 55.
Paula ist 90.
"Anna sagt ihren Wert. Wenn Anna 52 ist, wird dieser Schleifendurchgang übersprungen/abgebrochen. Paula sagt ihren Wert." solange Anna größer als 50 ist.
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
> Bei `break` wird `Anna` nicht verringert (REQ-SEM-02, FF-062, FF-086); nach der Schleife hat `Anna` den Wert 52.

```text
Anna ist 55.
Paula ist 90.
"Anna sagt ihren Wert. Wenn Anna 52 ist, wird diese Schleife übersprungen/abgebrochen. Paula sagt ihren Wert." solange Anna größer als 50 ist.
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
Python wurde hier nicht als Äquivalent angegeben, da einde do-while Schleife in Python etwas unübersichtlich ist.

### Beispiel 46
> Ein leerer Block, z. B. eine leerere Funktionsdefinition wie hier, sollten zu einer Warnung führen, da es vorkommen kann, dass man diesen Block erst später ausarbeitet.

```text
Anna merkt sich: ''.
```

```cpp
void Anna() {}
```

```python
def Anna():
    pass
```
