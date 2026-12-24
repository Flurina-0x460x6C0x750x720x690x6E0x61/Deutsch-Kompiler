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
  * Fehlerausgabe: Falsche Codierung (mit Dateinamen). Die Angabe der erkannten Codierung ist nicht vorgeschrieben. Text: `[FEHLER]: Die Datei <Dateiname> ist nicht in UTF-8 codiert.` (FF-098)
  * Ausnahme: Eine übergebene Datei, die nicht verwendet, d. h. von keiner anderen Datei eingebunden wird, erzeugt nur eine Warnung, und die Kompilierung wird fortgesetzt: `[WARNUNG]: Die Datei <Dateiname> ist nicht in UTF-8 codiert.` (FF-098, FF-110). Für das Hauptprogramm gilt immer der Fehler. Das Präfix `[WARNUNG]:` gilt für alle Warnungen (NFR-03, FF-120).
* REQ-FILE-05 (Mime-Type / Binärschutz): Die Binärprüfung erfolgt **vor** der UTF-8-Prüfung.
  * Geprüft werden die ersten 100 Bytes der Datei. Sie werden mit den gängigen Magic Bytes (Dateisignaturen) verglichen; jede Prüfung verwendet nur die dafür nötigen Bytes aus diesen 100 Bytes.
  * Passt eine Signatur, wird die Datei als falscher Dateityp abgewiesen und der Kompiler bricht sauber ab. Fehlerausgabe: `[FEHLER]: Falscher Dateityp.` (mit Dateinamen, NFR-03); die Angabe des erkannten Dateityps ist nicht vorgeschrieben.
  * Passt keine Signatur, wird ein Anfangsstück der Datei dem Parser übergeben (Probe). Liefert er höchstens Warnungen und keinen Fehler, gilt die Datei als gültig. `[FEHLER]: Falscher Dateityp.` gibt es nur noch, wenn die Magic Bytes passen (FF-133).
  * Umfang der Probe (FF-093; ersetzt die Regel aus FF-075, nach der die Probe am letzten Punkt innerhalb der 100 Bytes endete und nur ohne Punkt verlängert wurde):
    1. Ausgangspunkt sind die ersten 100 Bytes.
    2. Die Probe wird bis zum ersten Punkt nach diesen 100 Bytes verlängert, der nach REQ-LEX-04 ein Satzende ist (ein Punkt in `Emma.txt` zählt nicht). Ein angeschnittener Satz oder ein angeschnittenes UTF-8-Zeichen am Ende der 100 Bytes wird dadurch vervollständigt.
    3. Ist an diesem Punkt noch eine Klammer oder ein Anführungszeichen offen (z. B. ein Funktionskörper `'…'`, ein Block oder ein String, in dem der Punkt steht, oder eine runde Klammer in einer Bedingung), wird die Probe bis zum schließenden Zeichen verlängert. Bei Verschachtelung ist das schließende Zeichen der äußersten Klammer maßgeblich (FF-107).
    4. Danach wird die Probe bis zum nächsten Satzende nach diesem schließenden Zeichen verlängert, damit sie nur vollständige Sätze enthält (FF-129; die Regel aus FF-107, nach der die Probe direkt am schließenden Zeichen endete, entfällt). Ist an diesem Satzende wieder eine Klammer offen, gelten die Schritte 3 und 4 erneut.
    5. Wird die Klammer bzw. das Anführungszeichen bis zum Dateiende nicht geschlossen, ist das ein Fehler (FF-107): ein Syntaxfehler an der Position der öffnenden Klammer bzw. des öffnenden Anführungszeichens (wie REQ-LEX-03) (FF-118). Enthält die Datei außerdem Zeichen, die es im Deutschen nicht gibt, werden beide Fehler gemeldet: der Fehler für jedes fremde Zeichen und der Syntaxfehler an der öffnenden Klammer (FF-133; die Regel aus FF-118, nach der dann „Falscher Dateityp“ galt, entfällt).
    * Es zählen alle Klammerarten – `( )`, `[ ]`, `< >` – sowie `"` und `'` (FF-118). Innerhalb von Strings zählen einfache Klammern ebenfalls (ein `<` in `"3 < 5"` öffnet eine Klammer), verdoppelte Klammern (`<<`, `>>`, `[[`, `]]`, wörtliche Klammern nach REQ-SEM-01) dagegen nicht. Außerhalb von Strings zählen auch verdoppelte Klammern als Klammern (FF-129).
    * Die Probe muss gültige Syntax enthalten (FF-118, FF-129).
  * Liefert die Probe einen Fehler, wird er als gewöhnlicher Syntaxfehler gemeldet (mit Datei, Zeile und Spalte nach NFR-03), nicht als `Falscher Dateityp` (FF-133; ersetzt die frühere Regel, nach der jeder Fehler der Probe `Falscher Dateityp.` ergab).
  * Zeichen, die es im Deutschen nicht gibt (FF-118, FF-129): Außerhalb von Strings sind in der ganzen Datei nur die Buchstaben `A`–`Z`, `a`–`z`, `Ä`, `Ö`, `Ü`, `ä`, `ö`, `ü`, `ß`, `ẞ`, Ziffern, Satzzeichen, Leerraum und Währungssymbole erlaubt; innerhalb von Strings und in Anmerkungen (REQ-LEX-07) ist jedes Zeichen erlaubt (FF-133).
    * Erkennen die Magic Bytes einen anderen Dateityp, gilt `[FEHLER]: Falscher Dateityp.`; zeigt eine Byte Order Mark (BOM) für UTF-16 oder UTF-32 am Dateianfang schon vor der Prüfung, dass die Codierung falsch ist, gilt der Fehler aus REQ-FILE-04 (FF-129, FF-133; mit „Metadaten“ sind nur diese Byte Order Marks gemeint).
    * Bricht der Kompiler dadurch nicht ab und ist die übrige Syntax der Probe in Ordnung, wird jedes andere Zeichen außerhalb von Strings und Anmerkungen als Fehler gemeldet, und die Kompilierung wird abgebrochen (FF-129). Text: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Das Zeichen '<Zeichen>' ist außerhalb eines Strings nicht erlaubt.` (NFR-03, FF-133)
  * Unabhängig von der Probe wird die vollständige Datei auf gültiges UTF-8 geprüft (REQ-FILE-04).
* REQ-FILE-06 (Byte Order Mark): Ein UTF-8-BOM wird akzeptiert und vor der weiteren Verarbeitung übersprungen, auch bei der Probe nach REQ-FILE-05.
* REQ-FILE-07 (Nicht vorhandene und unlesbare Dateien):
  * Ein nicht existierendes Hauptprogramm ist ein Fehler. Der Kompiler bricht sofort ab, unabhängig vom Inhalt der anderen Dateien. Dies ist der einzige Fall, in dem der Kompiler beim ersten Fehler abbricht (Ausnahme zu NFR-03).
  * Eine nicht existierende Bibliothek oder ein Verzeichnis führt zu einem Fehler („Datei existiert nicht“), wenn darauf über eine Einbindung (`Das Modul ... wird eingebunden.`) zugegriffen wird; ohne Zugriff über eine Einbindung wird nur eine Warnung ausgegeben.
    * Fehlertext: `[FEHLER]: Die Datei "<Dateiname der fehlenden Datei>" sollte in "<Dateiname der Datei, in der ihre Funktionen bzw. Strukturen verwendet werden>" verwendet werden, aber die Datei "<Dateiname der fehlenden Datei>" fehlt.` (FF-098)
    * Warnungstext: `[WARNUNG]: Die Datei "<Dateiname der fehlenden Datei>" fehlt.` (FF-098, FF-110, FF-120)
    * „Verwendet“ bedeutet in diesen Texten: Die Datei wird eingebunden (`Das Modul ... wird eingebunden.`) (FF-110).
  * Eine unlesbare Datei, die eingebunden wird (und ein unlesbares Hauptprogramm), ist ein Fehler: `[FEHLER]: Die Datei <Dateiname> kann durch fehlende Leserechte nicht gelesen werden.` (FF-098, FF-110)
  * Eine unlesbare Datei, die übergeben, aber von keiner Datei eingebunden wird, erzeugt nur eine Warnung: `[WARNUNG]: Die Datei <Dateiname> kann durch fehlende Leserechte nicht gelesen werden.` (FF-098, FF-110). Ob eine Datei eingebunden wird, steht erst nach dem Lesen der einbindenden Dateien fest; die Meldung wird deshalb erst danach festgelegt.
  * Fehlende Schreibrechte auf Quelldateien (Hauptprogramm und Bibliotheken) werden ignoriert, da der Kompiler die Quelldateien nur liest (FF-098).
* REQ-FILE-08 (Leere Dateien):
  * Eine leere Bibliothek ist für sich kein Fehler. Ein Fehler entsteht erst, wenn auf eine Funktion oder Struktur verwiesen wird, die in dieser Datei existieren müsste. Allgemein gilt: Jeder Verweis auf eine nicht existierende Funktion oder Struktur ist ein Fehler.
  * Ein leeres Hauptprogramm erzeugt eine Warnung. Es wird trotzdem ein ausführbares Programm erzeugt, das nichts tut und mit dem Exit-Code `0` endet (entspricht `int main() { return 0; }` in C/C++).

### 2.3 Module und Bibliotheken

* REQ-MOD-01 (Modulname): Der Modulname entspricht dem Dateinamen ohne Endung (analog zu Python): `Multiplikation.deu` → `Das Modul Multiplikation wird eingebunden.`
* REQ-MOD-02 (Übergabepflicht): Eingebundene Bibliotheken müssen auf der Kommandozeile übergeben werden.
  * Wird eine eingebundene Bibliothek nicht übergeben, wird eine Warnung ausgegeben, dass das Modul nicht übergeben wurde; die Position der Meldung (NFR-03) ist die Zeile der Einbindung.
  * Wird anschließend eine Funktion dieses Moduls verwendet, bricht die Kompilierung mit folgender Fehlermeldung ab; die Position der Meldung ist die Stelle, an der die Funktion verwendet wird (NFR-03, FF-120):
    ```text
    [FEHLER]: Die Bibliothek <Bibliothekname> aus der Zeile <Zeilennummer der Einbindung> wurde für die Kompilierung nicht übergeben, und kann dadurch nicht gefunden werden.
    Hier wird die Funktion <Funktionsname> von diesem Modul verwendet.
    ```
* REQ-MOD-03 (Nicht verwendete Bibliothek): Wird eine Bibliothek übergeben, aber nirgends eingebunden, gibt der Kompiler einen Hinweis aus und verfährt so, als wäre sie nicht übergeben worden.
* REQ-MOD-04 (Mehrfache Einbindung):
  * Wird dasselbe Modul in mehreren Dateien eingebunden, stellt der Kompiler (nach dem Prinzip von Include-Guards in C/C++) unsichtbar für den Benutzer sicher, dass seine Definitionen nur einmal im Programm vorhanden sind.
  * Wird dasselbe Modul in derselben Datei mehrfach eingebunden, ist nur die erste Einbindung gültig. Zu jeder weiteren Einbindung wird ein Hinweis ausgegeben; bezieht sie sich eindeutig auf dieselbe Datei, hat sie keine weitere Auswirkung auf die Kompilierung.
* REQ-MOD-05 (Export und qualifizierter Zugriff):
  * Aus einer Bibliothek werden nur Funktionen und Strukturen exportiert, keine Variablen (FF-088). Top-Level-Variablen einer Bibliothek: REQ-SYN-08.
  * Exportierte Namen werden nicht in den globalen Namensraum importiert, sondern qualifiziert angesprochen: `<Modulname>.<Funktions- oder Strukturname>` (Punkt ohne Whitespace).
  * Funktionen anderer Module werden ausschließlich mit dem voll qualifizierten Namen angesprochen, auch am Ende von `… welches <Funktion> zurückgibt` (Beispiel 25: `Emma übergibt Multiplikation.Flurina …`).
  * Funktionen des eigenen Moduls werden unqualifiziert aufgerufen (in `Multiplikation.deu`: `Paul übergibt Flurina …`).
  * Imports sind transitiv. Bindet das Hauptprogramm `A` ein und `A` bindet `B` ein, ruft das Hauptprogramm eine Funktion aus `B` über `A.B.<Funktionsname>` auf; bindet das Hauptprogramm `B` direkt ein, über `B.<Funktionsname>`. Einschränkung bei Zyklen: REQ-MOD-10.
  * Lexikalische Unterscheidung zu Dateinamen: Eine Folge `<Modulname>.<Funktions- oder Strukturname>` ist ein qualifizierter Name (REQ-LEX-05). Eine Datei wie `Multiplikation.txt` bei eingebundenem Modul `Multiplikation` ist zulässig und führt zu keiner Meldung, da die Endung sie eindeutig vom qualifizierten Namen unterscheidet (FF-047). Das allgemeine Verbot aus der Antwort zu FF-004 entfällt damit (FF-074).
  * Namenskonflikt: Ergibt ein im Quelltext fest angegebener Dateiname `<Dateiname>.<Endung>` denselben Text wie `<Modul>.<Funktion>` oder `<Modul>.<Struktur>` eines eingebundenen Moduls (z. B. Datei `Multiplikation.Flurina`, wenn das Modul `Multiplikation` die Funktion oder Struktur `Flurina` besitzt), ist das ein Fehler zur Compilezeit (Namenskonflikt) (FF-074, FF-092). Voraussetzung ist, dass der Teil vor dem Punkt dem Modulnamen gleicht. Meldungstexte (FF-092):
    * Funktion: `[FEHLER]: Der Dateiname <Dateiname> ist gleich wie die Funktion <Funktionsname> des Moduls <Modulname>.`
    * Struktur: `[FEHLER]: Der Dateiname <Dateiname> ist gleich wie die Struktur <Strukturname> des Moduls <Modulname>.`
    * Der Fehler gilt auch, wenn der Dateiname als Pfad oder Dateiname in Anführungszeichen steht (FF-106). Ein relativer Pfad kann nur dann kollidieren, wenn nur der Dateiname dasteht; ein absoluter Pfad kollidiert nie (FF-117). Steht `./` ausdrücklich davor (`"./Multiplikation.Flurina"`), gibt es keine Kollision (FF-128).
    * In der Meldung steht der Dateiname bzw. Pfad so, wie er im Quelltext steht (FF-117).
  * Funktions- und Modulnamen werden bei der Kompilierung so umbenannt (Name Mangling), dass sie im erzeugten Programm nicht mehr im Klartext vorkommen (FF-074). Dateinamen, die erst zur Laufzeit übergeben werden (z. B. aus einer Variable oder Eingabe), gibt es in der Erstversion nicht (FF-092); Dateinamen stehen immer fest im Quelltext (EBNF `file_ref`).
* REQ-MOD-06 (Marker und Export): Funktionen und Strukturen, die nach dem Marker `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.` definiert werden, werden nicht an einbindende Programme weitergegeben. Wird die Datei als Bibliothek verwendet, wird der Code nach dem Marker nicht kompiliert (er erscheint nicht im erzeugten Programm).
* REQ-MOD-07 (Namenskollisionen und doppelte Übergabe):
  * Durch die Qualifizierung kollidieren Funktionen und Strukturen einer Bibliothek nicht mit gleichnamigen Variablen oder Funktionen des einbindenden Programms (z. B. `A.Flurina` und eine Funktion `Flurina` im Hauptprogramm mit gleichen Parametern).
  * Wird dieselbe Datei mehrfach übergeben (auch einmal mit relativem und einmal mit absolutem Pfad), gibt der Kompiler eine Warnung in der Art von `Das Modul <Modulname> wurde dem Kompiler doppelt übergeben.` aus und behandelt die Übergaben als eine.
  * Werden zwei verschiedene Dateien mit gleichem Modulnamen (unterschiedliche Pfade) übergeben:
    * Wird das Modul eingebunden, ist das ein Fehler in der Art von `In der Datei <Dateiname> konnte das Modul <Modulname> an Position <Position> nicht aufgelöst werden, da das Modul mit zwei unterschiedlichen Pfaden dem Kompiler übergeben wurde.`
    * Wird das Modul nicht eingebunden, wird nur eine Warnung ausgegeben.
* REQ-MOD-08 (Ausführung): Ausgeführt wird ausschließlich der Top-Level-Code des Hauptprogramms (der ersten übergebenen Datei), vor und nach dem optionalen Marker `Dieses Programm wird nur dann ausgeführt, wenn es aufgerufen wird.`. Top-Level-Code von Bibliotheken wird nie ausgeführt; Bibliotheken liefern nur Funktionen und Strukturen. Beispiel 24: Bei `deutsch Hauptprogramm.deu Multiplikation.deu` wird nur `Emma übergibt …` ausgeführt, bei `deutsch Multiplikation.deu Hauptprogramm.deu` nur `Paul übergibt …`. Nach dem Marker dürfen auch Funktions- und Strukturdefinitionen stehen. Diese werden jedoch nicht dem Hauptprogramm übergeben.
* REQ-MOD-09 (Gesamtprogramm): Der Kompiler analysiert zuerst das Hauptprogramm (eingebundene Bibliotheken, verwendete Funktionen), danach jede Bibliothek, und erzeugt aus allen Teilen eine einzige ausführbare Binärdatei. Funktionsaufrufe werden zu Sprüngen bzw. Aufrufen innerhalb dieser Binärdatei. Einzelne Bibliotheken dürfen intern als Objektdateien vorgehalten werden (NFR-01).
* REQ-MOD-10 (Zyklische Einbindungen): Ein Zyklus (z. B. `A` bindet `B` ein und `B` bindet `A` ein) erzeugt eine Warnung. In einem qualifizierten Namen darf kein Modul vorkommen, das in der Einbindungskette bereits vorkommt (einschließlich des Hauptprogramms):
  * `deutsch A.deu B.deu`: `B.Funktion` ist gültig; `B.A.Funktion` und alle längeren Ketten sind Fehler.
  * `deutsch B.deu A.deu`: `A.Funktion` ist gültig; `A.B.Funktion` und alle längeren Ketten sind Fehler.
  * Diese Fehler werden gesammelt (NFR-03).
  * Im Zyklus rufen beide Module die Funktionen des jeweils anderen mit einfach qualifiziertem Namen auf: Bindet `A` das Modul `B` ein und `B` das Modul `A`, ruft `A` die Funktion `Funktionb` von `B` über `B.Funktionb` auf und `B` die Funktion `Funktiona` von `A` über `A.Funktiona`.

---

## 3. Lexikalische Analyse & Formale Grammatik

### 3.1 Lexer-Regeln
* REQ-LEX-01 (Identifikation von Variablen/Entitäten durch Großschreibung): Ein Token wird vom Lexer nur dann als Bezeichner (Identifier) erkannt, wenn es mit einem Großbuchstaben beginnt. Klein geschriebene Wörter (z. B. ist, heißt, sagt, und, wenn) werden strikt als Schlüsselwörter, Verben oder Operatoren klassifiziert.
  * Regulärer Ausdruck: `[A-ZÄÖÜẞ][a-zäöüß0-9_]*`. Großbuchstaben sind nur als erstes Zeichen erlaubt, der Unterstrich nicht als erstes Zeichen. Es gelten nur deutsche Buchstaben; andere Buchstaben (é, ñ …) sind nicht zulässig. Es erfolgt keine Unicode-Normalisierung. Der Unterstrich ist an jeder Stelle außer der ersten erlaubt (`Max_muster_2`). Die Regel gilt auch für automatisch erzeugte Parameternamen (REQ-SYN-07).
  * Reservierte Wörter: Kein Wort aus `Synonyme.md` und keine Wortliste der EBNF (Pronomen, Artikel, Einheiten, Wertnomen, Ordinalzahlen, Zahlwörter, Schlüsselwörter) darf als Variablenname verwendet werden. Strukturfelder dürfen Wertnomen als Namen tragen (z. B. Feld `Alter`, Beispiel 30). Ausgeschriebene Währungsnamen (z. B. `Euro`) sind gewöhnliche Bezeichner (REQ-SYN-02).
* REQ-LEX-01a (Satzanfang): Am Satzanfang großgeschriebene Schlüsselwörter und Artikel (`Wenn`, `Falls`, `Solange`, `Das`, `Der`, `Eine`, `Ein`, `Im`, `Dieses` …) werden nicht als Bezeichner erkannt.
  * Verfahren: Es wird gezählt, wie viele Wörter vor dem Zuweisungsverb stehen. Steht mehr als ein Wort davor, handelt es sich um einen Satzanfang, und der erste Buchstabe des Satzes wird für die Analyse in einen Kleinbuchstaben umgewandelt.
  * Zuweisungsverben sind alle Phrasen aus `Synonyme.md`, Abschnitt 1. Sätze ohne Zuweisungsverb werden anhand der übrigen Phrasen aus `Synonyme.md` behandelt.
  * Enthält ein Satz kein bekanntes Verb, markiert der Parser ihn als `ungültiger Satz`, gibt eine Warnung aus und ignoriert ihn bei der Kompilierung.
  * Enthält ein Satz ein bekanntes Verb, passt aber zu keiner Grammatikregel, ist das ein Syntaxfehler (Familie „Syntax und Grammatik“, NFR-04), z. B. bei einem Tippfehler wie `Flurina berechnet den Qutienten …` (FF-052).
  * Bekannte Verben sind alle Phrasen der EBNF (Abschnitt 3.2) und alle Phrasen aus `Synonyme.md` einschließlich ihrer Pluralformen (REQ-LEX-09), z. B. auch `besteht aus`, `hineingeschrieben`, `sind`, `ist das Negative von` (FF-079). EBNF und `Synonyme.md` sind gegenseitig abgeglichen; Phrasen der EBNF ohne eigene Zeile in den Abschnitten 1–7 stehen in `Synonyme.md`, Abschnitt 11.
  * Ist der erste Buchstabe eines Satzes kleingeschrieben, wird eine Warnung ausgegeben (für den Kompiler irrelevant, im Deutschen aber ein Fehler). Das gilt für jeden Satz, auch innerhalb von Blöcken.
  * Folgt ein Block auf `, ` (Komma und Leerzeichen), setzt er den Satz fort: Sein erstes Wort ist kein Satzanfang und darf kleingeschrieben sein; dort ist die Inversionsstellung erlaubt (`Solange Anna größer als 2 ist, "verliert Anna den Wert 2. …"` ist gleichbedeutend mit `"Anna verliert den Wert 2. …"`).
* REQ-LEX-02 (Pronomen & Irrelevante Füllwörter / Whitespace):
  * Pronomen (z. B. ihr, ihren, seinen, sein, er, sie, es, sich) werden vom Lexer als eigene Token geliefert. Der Parser verwendet sie dort, wo die Grammatik sie vorschreibt, und überspringt sie überall sonst wie Whitespace. Feste Phrasen, die ein Pronomen enthalten (z. B. `merkt sich`, `rechnet es aus`, `wenn es aufgerufen wird`), haben Vorrang.
  * In der ersten vollwertigen Version wird ein „falsches“ Genus beim Pronomen (z. B. Emma sagt seinen Wert statt ihren Wert) ignoriert.
  * Ein Pronomen bezieht sich auf das Subjekt des Satzes. Steht ein Pronomen als Subjekt in der Aktion einer Wenn-Anweisung (z. B. `gibt er ihren Wert aus`, Beispiel 6), bezieht es sich auf das Subjekt der Bedingung.
  * Ausnahme Struktur-/Attributzugriff: Taucht ein Pronomen in Kombination mit einem Wort auf (z. B. `ihr Tank`), verweist es auf das gleichnamige Feld, falls die Variable eine Struktur mit diesem Feld ist; andernfalls auf die gesamte Variable (kein Zeiger im klassischen Sinne). Die Typbeschränkung der Wertnomen gilt auch nach Pronomen (REQ-SYN-10).
* REQ-LEX-02a (Whitespace):
  * Zeilenumbrüche innerhalb eines Satzes: Außerhalb von Anführungszeichen dürfen keine Zeilenumbrüche in einen Satz eingefügt werden; ein Satz steht dort in einer Zeile (FF-050, FF-077; die Antwort zu F-023 ist damit ersetzt). Innerhalb von Anführungszeichen (Strings, Blöcke, Funktionskörper) sind Zeilenumbrüche erlaubt. Ausnahmen: `Anmerkung:` mit dem Text in der nächsten Zeile (REQ-LEX-07); ein Zeilenumbruch direkt vor einem öffnenden Anführungszeichen ist erlaubt, z. B. zwischen `merkt sich folgende Schritte:` und dem öffnenden `'` eines Funktionskörpers (Beispiele 21–25) oder zwischen `Wenn Anna größer als 2 ist,` und dem öffnenden `"` eines Blocks (FF-094).
    * Ein anderer Zeilenumbruch in einem Satz außerhalb von Anführungszeichen ist ein Fehler; die Kompilierung wird verhindert (FF-094). Meldung: `[FEHLER]: Ein Satz wird mit einem Zeilenumbruch unterbrochen. Ein Satz muss in einer Zeile stehen.` Die Position der Meldung (NFR-03) ist der Beginn des Satzes (FF-120).
  * Mehr als ein Leerzeichen hintereinander ist ein Fehler, auch zwischen zwei Sätzen (z. B. zwei Leerzeichen nach dem Punkt). Meldung in der Art von `[FEHLER]: Hier stehen zu viele Leerzeichen.` (Zeile und Position stehen nach NFR-03 vor dem Text, FF-120)
  * Ein Tabulator wird nach denselben Regeln behandelt. Meldung in der Art von `[FEHLER]: Hier steht ein Tabulator.` (FF-120)
  * Ausnahme Einrückung: Leerzeichen am Zeilenanfang innerhalb von Anführungszeichen (z. B. in Blöcken und Funktionskörpern) werden ignoriert, wenn ihre Anzahl modulo 4 den Rest 0 oder 1 ergibt. Bei Rest 2 oder 3 ist das ein Fehler mit der Meldung `[FEHLER]: Es dürfen nur 0, 1 oder ein Vielfaches von 4 plus 0 oder 1, Leerzeichen als Einrückung existieren. Du verwendest zu viele oder zu wenige, je nachdem was du als Optik willst.` (FF-050, FF-077)
  * Tabulatoren am Zeilenanfang werden nach derselben Regel behandelt. Ein Tabulator zählt dabei wie ein Leerzeichen als eine Einrückung (FF-077); bei gemischter Einrückung zählt jedes Leerzeichen und jeder Tabulator als eins (z. B. zwei Leerzeichen und zwei Tabulatoren = 4 → gültig).
  * Mehrere Leerzeichen und Einrückungen im Inhalt eines String-Literals sind erlaubt und bleiben erhalten.
  * Leerzeichen und Tabulatoren am Zeilenende werden ignoriert.
* REQ-LEX-03 (Literale):
  * Zeichenketten (Strings) werden in Anführungszeichen eingeschlossen. Zulässig sind `"..."`, `'...'`, `´...´`, `` `...` ``, `„...“` und `»...«`. Ein in `'...'` eingeschlossener Text ist immer ein String, unabhängig von der Anzahl der Zeichen (auch `'Apfel'` und `'a'`).
  * Typ Buchstabe: Ein Wert des Typs Buchstabe entsteht, wenn ein String in einen Buchstaben-Kontext geschrieben wird (z. B. `'a'` in ein Array aus Buchstaben, Beispiel 28). Hat der String mehr als ein Zeichen, wird das erste Zeichen übernommen und eine Warnung ausgegeben; Kompilierung bzw. Programm laufen weiter (FF-058). Auch bei einem String mit genau einem Zeichen wird eine Warnung ausgegeben (FF-083).
  * Strings dürfen mehrzeilig sein. Ein Anführungszeichen innerhalb eines Strings wird am besten durch Wahl einer anderen Anführungszeichenart geschrieben; zusätzlich ist Escaping mit `\` möglich. Zulässige Escape-Sequenzen: `\"`, `\'`, `\\`, `\n`, `\ ` (Leerzeichen), `\„`, `\“`, `\»`, `\«`, `` \` `` und `\´`. Eine unbekannte Escape-Sequenz erzeugt eine Warnung; der Backslash wird wörtlich übernommen (`\x` wird zu `\\x`, also `\` gefolgt von `x`), und die Verarbeitung läuft weiter.
  * Wörtliche spitze bzw. eckige Klammern in String-Literalen, in denen Platzhalter gelten (Ausgaben, Eingabeaufforderungen, Schreiben in Dateien, Argumente von Funktionsaufrufen; REQ-SEM-01, FF-112, FF-113), werden nicht mit `\`, sondern durch Verdoppeln geschrieben: `[[`, `]]`, `<<`, `>>` (FF-101).
  * `''` steht für das NUL-Zeichen. Auch der leere String `""` ist ein String aus dem NUL-Zeichen und hat die Länge 1 (FF-057).
    * Ausgabe: Ein String aus dem NUL-Zeichen wird als leerer String ausgegeben (kein NUL-Byte; bei `sagt` folgt nur der Zeilenumbruch) (FF-082).
    * Verkettung: Das NUL-Zeichen entfällt (`""` + `"5"` → `"5"`, Länge 1) (FF-082).
    * Länge: Auch beim Vergleich mit `länger`/`kürzer` hat ein String aus dem NUL-Zeichen die Länge 1; `""` und `"a"` sind damit gleich lang (FF-105).
    * `""` + `""` ergibt einen String, der das NUL-Zeichen genau einmal enthält (Länge 1) (FF-105).
  * Ein nicht geschlossenes Anführungszeichen ist ein Fehler, der an der Position des öffnenden Anführungszeichens gemeldet wird.
  * Zahlen (Ganzzahlen und Gleitkommazahlen) werden als numerische Literale erkannt. Dezimaltrenner ist ausschließlich das Komma; es ist nur dann Dezimaltrenner, wenn unmittelbar davor und danach eine Ziffer steht. Ein Komma gefolgt von Whitespace trennt Listenelemente. Der Punkt ist kein Dezimaltrenner.
  * Weitere Kommas: Enthält eine Zahl bereits ein gültiges Dezimalkomma, werden weitere Kommas ohne folgendes Leerzeichen verschluckt (`1,2,4` → `1,24`). `1,2,4 und 5` ist die Liste aus `1,24` und `5`; ohne `und` liegt keine gültige Liste vor (REQ-LEX-10).
  * Zahlwörter: `eins` bis `zwölf` werden als Zahlen erkannt, aber nur außerhalb von Anführungszeichen; in Anführungszeichen sind sie Teil eines Strings.
  * Sonderfall Blöcke: `'...'` dient als Block-Delimiter für Funktionskörper (siehe function_def). Die Kontextregel aus Abschnitt 3.3 (Anweisungsanfang → Block, nach Kommunikations- und Zuweisungsverben → String) gilt für alle Anführungszeichenarten, auch auf oberster Ebene.
* REQ-LEX-04 (Statement-Terminator): Ein Punkt `.` gilt nur dann als Statement-Terminator, wenn ihm unmittelbar ein Whitespace-Zeichen (Leerzeichen, Tab, Zeilenumbruch) oder das Dateiende folgt. Andernfalls ist der Punkt Teil eines Tokens (z. B. Dateiname `Emma.txt`, qualifizierter Name `Multiplikation.Flurina`).
* REQ-LEX-05 (Dateinamen-Token): Sequenzen der Form `<Name>.<Endung>` werden als einzelnes `FILE_TOKEN` erkannt, um Kollisionen mit dem Statement-Terminator auszuschließen.
  * Eine durch einen Punkt abgetrennte Dateiendung ist Pflicht; welche Endung, ist egal.
  * Der Dateiname darf beliebig beginnen (auch klein oder mit einer Ziffer); er muss nur dem tatsächlichen Dateinamen entsprechen.
  * Ist der Teil vor dem Punkt der Name eines eingebundenen Moduls und der Teil danach eine Funktion oder Struktur dieses Moduls, handelt es sich um einen qualifizierten Namen (REQ-MOD-05). `Multiplikation.txt` bleibt ein Dateiname (FF-047). Gleicht ein fest angegebener Dateiname `<Modul>.<Funktion>`, `<Modul>.<Struktur>` oder `<Modul>.<Variablenname>` eines eingebundenen Moduls, ist das ein Fehler (REQ-MOD-05, FF-074, FF-092).
  * Pfade: Der Pfadtrenner richtet sich nach dem Betriebssystem (unter Linux `/`). Absolute und relative Pfade sind erlaubt. Pfade müssen in Anführungszeichen geschrieben werden; reine Dateinamen ohne Pfad stehen ohne Anführungszeichen (`Emma.txt`, Beispiel 26).
  * Ein Anführungszeichenpaar am Satzanfang ist ein Pfad und kein Block (Abschnitt 3.3), wenn es Schrägstriche ohne Leerzeichen davor oder danach enthält und ein Dateiverb folgt (`notiert sich:`, `schreibt sich auf:`, `wird mit:` und ihre Synonyme), z. B. `"/home/anna/Emma.txt" notiert sich: "Eier".` (FF-047)
  * Zu escapende Zeichen: REQ-LEX-03.
  * Pfade werden zur Laufzeit relativ zum Arbeitsverzeichnis des Programms aufgelöst.
* REQ-LEX-06 (Block-Terminatoren): Innerhalb von Block-Kontexten dient der Punkt als Statement-Trenner; die letzte Anweisung eines Blocks darf den Punkt vor dem schließenden Delimiter weglassen (der Delimiter wirkt als Terminator).
* REQ-LEX-06a (Terminator-Sonderfälle):
  * Fehlt der Punkt nach der letzten Anweisung einer Datei, wird eine Warnung ausgegeben und die Anweisung trotzdem verarbeitet.
  * `!` und `?` sind keine Statement-Terminatoren.
  * Mehrere Anweisungen in einer Zeile sind erlaubt.
  * Leere Blöcke führen zu einer Warnung.
* REQ-LEX-07 (Kommentare / Anmerkungen):
  * Eine Anmerkung liegt nur vor, wenn `Anmerkung:` davor steht.
  * Einzeilig: Die Anmerkung ist der Text in derselben Zeile wie `Anmerkung:`; steht dort kein Text, ist es die nächste Zeile.
  * Mehrzeilig: `Anmerkung: "` … `"`. Alle sechs Anführungszeichenarten sind zulässig. Ein Punkt nach dem schließenden Anführungszeichen ist nicht nötig; steht einer da, wird er ignoriert.
* REQ-LEX-08 (Synonyme und Alternativen): Ein Schrägstrich in den Beispielen (z. B. `gegeben/übergeben`, `eingebunden/aufgerufen`) bezeichnet gleichwertige Alternativen, nicht den Schrägstrich als Zeichen. Die Liste der zulässigen Alternativen ist abschließend in `Synonyme.md` festgelegt; „etc“ in den Beispielen verweist auf diese Liste. Je Operation gibt es bis zu fünf zusätzliche Alternativen zu den Grundformen; Zeilen mit vier Alternativen sind in dieser Phase vollständig. Die in den Antworten und Beispielen verwendeten Phrasen (`merkt sich:`, `nimmt …`, `übernimmt …`, `nimmt … entgegen`, die Parameterarten, `wird um … erhöht`, `tuscheln`, `leise sprechen`, `fragt nach einem Gewicht`, `fragt nach einer Eingabe`, `wird dieser Schleifendurchgang abgebrochen`, `wird diese Schleife übersprungen`) sind in `Synonyme.md` aufgenommen (FF-055).
* REQ-LEX-09 (Flexion):
  * Ordinalzahlen werden in allen Flexionsformen akzeptiert (`erste`, `ersten`, `erster`, `erstes` … `zwölfte`, `zwölften` …). Ab 13 werden Ordinalzahlen als Ziffern mit Endung geschrieben (`13te`, `13ten`, `13ter`, `13tes` …), bis zur Grenze des Ganzzahlbereichs.
  * Bezeichner werden nicht auf eine Grundform zurückgeführt (Feld `Namen` bleibt `Namen`). Genus und Kasus von Artikeln werden nicht geprüft.
  * Genitiv: In dieser Version wird der Genitiv eines Bezeichners durch Anhängen eines `s` gebildet, auch bei Namen auf s, ß, x oder z (`Pauls Alter`). Gibt es sowohl eine Variable `Pauls` als auch `Paul`, ist das ein Fehler.
  * Plural-Subjekte gehören zum Umfang vor `1.0.0`. Zulässige Formen: `die zwei`, `beide`, `<Bezeichner 1> und <Bezeichner 2>`. Zunächst gelten sie nur für zwei Variablen; die Implementierung muss für mehr Variablen erweiterbar sein. `die zwei` und `beide` beziehen sich auf die Variablen der Bedingung desselben Satzes (Beispiel 36, FF-061).
  * Eine Anweisung mit Plural-Subjekt wird immer einmal ausgeführt, nicht je Subjekt (Beispiel 36: `Wir sind gleich groß.` erscheint einmal) (FF-085).
  * Verbformen: Es gelten die Pluralformen (3. Person Plural) aller Verben aus `Synonyme.md`, z. B. `sagen`, `geben … aus`, `rufen`, `flüstern` (FF-085; `Synonyme.md`, Abschnitt 0).
  * Wertausgabe: Eine Wertausgabe mit Plural-Subjekt gibt die Werte aller Subjekte in einer Zeile aus, getrennt wie bei Listen (REQ-SYN-13): `Anna und Paula sagen ihren Wert.` gibt bei den Werten 55 und 26 `55 und 26` aus; bei mehr Subjekten (spätere Erweiterung) z. B. `1, 2 und 3` (FF-099).
  * Geltungsbereich: Plural-Subjekte sind bei allen Anweisungen zulässig, nicht nur bei Ausgaben (FF-099). Die Anweisung wird einmal ausgeführt; erhält das Subjekt ein Ergebnis (REQ-SYN-09, z. B. eine Zuweisung), erhalten es alle Subjekte (`Anna und Paula sind 5.` → beide erhalten 5).
  * Vorrang vor der Listenbildung: `<Bezeichner 1> und <Bezeichner 2> sind …` ist eine Zuweisung mit Plural-Subjekt, wenn alle Elemente vor `sind` bekannte Variablen sind; sonst gilt die Listenbildung (REQ-SYN-13, `"Äpfel", … und "Trauben" sind Obst.`) (FF-099). Folge: Sind `Anna` und `Paula` bekannt, weist `Anna und Paula sind Obst.` beiden den Wert der Variable `Obst` zu; ist `Obst` nicht deklariert, ist das ein Fehler (REQ-SYN-09).
* REQ-LEX-10 (Mehrwortphrasen): Mehrwortphrasen werden im Parser als Folge von Wort-Token abgeglichen (Phrasenabgleich). `:` und `,` sind eigene Token. Für Listen sind beide Formulierungen gültig: `… eine Liste, auf dieser stehen die Zahlen ….` und `… eine Liste, auf der die Zahlen … stehen`.

### 3.2 Formale Syntax (EBNF)

Der Parser überführt den Token-Strom anhand folgender formaler Grammatik in einen Abstrakten Syntaxbaum (AST). Die Grammatik ist nicht LL(1); sie wird mit rekursivem Abstieg, Auswahl der Regel über das Verb und begrenztem Backtracking geparst. Passen mehrere Alternativen, gilt die längste vollständige Ableitung, bei Gleichstand die zuerst genannte Alternative.

Wörter in Anführungszeichen sind die Grundformen. Zulässige Synonyme stehen in `Synonyme.md`, zulässige Flexionsformen in REQ-LEX-09. Am Satzanfang dürfen Schlüsselwörter und Artikel großgeschrieben sein (REQ-LEX-01a).

```EBNF
(* ========================================================================= *)
(* DEUTSCH-KOMPILER: FORMALE SYNTAX *)
(* ========================================================================= *)

program           ::= { statement | comment } ;

(* Statement-Terminator ist ein Punkt, auf den Whitespace oder EOF folgt.
   In Blöcken darf der Punkt vor dem schließenden Delimiter entfallen.
   Mehrere einfache Anweisungen dürfen mit "und" zu einem Satz verbunden
   werden (Beispiel 35). *)
statement         ::= ( simple_statement { "und" simple_statement }
                      | control_structure ) "." ;
                      (* "und" nach einer Verkettung mit "heißt":
                         folgt eine vollständige Anweisung, gilt diese
                         Regel, sonst concat_op (FF-144) *)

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

comment           ::= "Anmerkung:" ( REST_OF_LINE | NEXT_LINE
                                   | block_quoted_text ) ;
                      (* REQ-LEX-07; mehrzeilig: alle sechs Anführungs-
                         zeichenarten, ein folgender Punkt wird ignoriert *)

(* --- 1. Basiselemente --- *)
identifier        ::= CAPITAL_LETTER { LOWER_LETTER | DIGIT | "_" } ;
                      (* REQ-LEX-01; "_" an jeder Stelle außer der ersten *)
qualified_name    ::= identifier { "." identifier } ;
                      (* ohne Whitespace um den Punkt; erster Teil ist ein
                         eingebundenes Modul, REQ-MOD-05, REQ-MOD-10 *)
number_literal    ::= [ "-" ] DIGIT { DIGIT } [ "," DIGIT { DIGIT | "," } ] ;
                      (* ohne Whitespace; weitere Kommas werden verschluckt,
                         REQ-LEX-03; 256 Bit, REQ-SYN-01 *)
number_word       ::= "eins" | "zwei" | "drei" | "vier" | "fünf" | "sechs"
                    | "sieben" | "acht" | "neun" | "zehn" | "elf" | "zwölf" ;
                      (* nur außerhalb von Anführungszeichen, REQ-LEX-03 *)
negation          ::= "das Negative von" value ;
                      (* "Anna ist das Negative von Paula." (FF-059) *)
string_literal    ::= QUOTE_OPEN { CHARACTER | ESCAPE } QUOTE_CLOSE ;
                      (* QUOTE: " " | ' ' | ´ ´ | ` ` | „ “ | » « ; '...' ist
                         immer ein String; REQ-LEX-03 *)
literal           ::= string_literal | number_literal | number_word ;
                      (* Typ Buchstabe: String im Buchstaben-Kontext,
                         REQ-LEX-03 *)
field_access      ::= identifier "s" identifier
                        (* Genitiv: Bezeichner + "s", ohne Leerzeichen *)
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
                         ist auch eine Rechnung erlaubt
                         ("Paul hat den Wert von <Emma + 2>."). Innerhalb
                         von Anführungszeichen bleibt das Ergebnis ein
                         String (FF-125). *)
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
                         Bedingung desselben Satzes; Anweisung wird einmal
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
   in eine Zahl umgewandelt (REQ-SYN-01, FF-054, FF-080). Bei Feldern von
   Strukturen und Arrays entscheidet der Typ des Feldes, nicht das Verb
   (FF-096).
   "list_literal sind identifier": Sind alle Elemente bekannte Variablen,
   ist es eine Zuweisung mit Plural-Subjekt, sonst eine Listenbildung
   (REQ-LEX-09, FF-099). *)
assignment        ::= [ article ] identifier ( "heißt" | "ist" )
                        ( literal | identifier | placeholder ) [ unit ]
                        [ "alt" ]
                    | [ article ] identifier "heißt"
                        ( literal | identifier | placeholder )
                        concat_op ( literal | identifier | placeholder )
                        { concat_op ( literal | identifier | placeholder ) }
                        (* Verkettung als Text, ohne Rechnung:
                           "Paul heißt Emma + 2." → "222" (FF-135);
                           "+", "plus" und "und" (FF-142; ersetzt FF-137,
                           Frage 4). Folgt auf "und" eine vollständige
                           Anweisung (Subjekt und Verb), verbindet "und"
                           zwei Anweisungen (statement), sonst wird
                           angehängt (FF-144) *)
                    | [ article ] identifier ( "hat" | "besitzt" )
                        "den Wert" [ "von" ]
                        ( literal | identifier | placeholder )
                        (* "von" ist optional, auch bei den Synonymen
                           ("besitzt den Wert von"), FF-131 *)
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

concat_op         ::= "+" | "plus" | "und" ;
                      (* nur bei der Verkettung mit "heißt", FF-142 *)

type_declaration  ::= identifier "ist" ( "ein" | "eine" )
                        ( "Text" | "Zahl" | "Gleitkommazahl" ) ;
                      (* Deklaration ohne Wert: "Anna ist ein Text." → "";
                         Zahl → 0, Gleitkommazahl → 0,0 (FF-140) *)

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
   anhand des "*" unterschieden. *)
array_def         ::= ( "Ein" | "Eine" ) identifier "besteht aus"
                        number_literal "*" number_literal "Feldern"
                        [ "," "wo" array_element_kind
                          ( "hinengeschrieben" | "hineingeschrieben" )
                          "werden können" ] ;
                      (* ohne Zusatz: Elementtyp aus der ersten Zuweisung,
                         REQ-SYN-12 *)
array_element_kind ::= "Buchstaben" | "Zahlen"
                     | "Zeichenketten" | "Strings" | "Text" ;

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
   - "berechnet <Nomen> zwischen A und B aus" ist gültig (Beispiel 41).
   Synonyme der Verben ("ermittelt", "bildet", "summiert" …): Synonyme.md.
   - Das Verbot von "zusammen" gilt auch in Funktionskörpern (FF-097).
   - "dividiert A und B" ist ungültig; gültig ist "dividiert A durch B"
     (FF-097). *)
calculation_stmt  ::= identifier calc_phrase
                        [ "," "und sagt das Ergebnis" ]
                        [ "," "und" "dividiert" argument "durch" result_ref ]
                    | identifier "berechnet" calc_noun "zwischen"
                        argument "und" argument "aus"
                        [ "und merkt sich das Ergebnis" ]
                    | identifier "zählt" argument "dazu"
                        (* eigener Wert + argument *)
                    | identifier "zieht" argument "ab"
                        (* eigener Wert - argument *)
                    | identifier "ist minus" argument
                        (* eigener Wert - argument, FF-059 *)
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
                    | "nimmt" argument "mal" argument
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
                    | subject "sagt" [ [ pronoun ] value_noun
                                     | ":" string_literal ]
                        [ inline_condition ]
                        (* Text nur mit Doppelpunkt direkt vor dem
                           öffnenden Anführungszeichen: 'Anna sagt: "…".'
                           (FF-102); ohne Doppelpunkt Syntaxfehler
                           (REQ-LEX-01a) *)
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
                    | [ identifier "rechnet es aus" "," "und" ]
                        identifier "antwortet:" string_literal
                        (* Platzhalter "<…>" oder "[…]" in den String-
                           Literalen aller Ausgaben und beim Schreiben in
                           Dateien; wörtliche Klammern verdoppelt ("[[",
                           "<<"), REQ-SEM-01 (FF-089, FF-101) *)
                    ;

(* Nach der Bedingung einer Wenn-Anweisung (und nach "dann") sowie am Anfang
   eines Blocks, der auf ", " folgt, darf eine Aktion in Inversionsstellung
   stehen: Verb vor Subjekt, z. B. "sagt Anna ihren Wert", "gibt er ihren
   Wert aus", "verliert Anna den Wert 2" (Beispiele 6, 35-39; REQ-LEX-01a).
   Das Subjekt darf dort ein Pronomen sein (REQ-LEX-02). *)

(* --- 5. Kontrollstrukturen --- *)
control_structure ::= if_statement | while_statement ;

operand           ::= [ article ] ( value | "dies" ) ;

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
                          condition } ;
                      (* "sonst" ist nur mit nachgestellter Bedingung erlaubt *)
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
block             ::= QUOTE_OPEN { statement } [ simple_statement ] QUOTE_CLOSE ;

(* --- 6. Funktionen & Module --- *)
function_def      ::= identifier ( "merkt sich folgende Schritte:"
                                   | "merkt sich:" )
                        "'" { statement } [ simple_statement ] "'" ;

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
                      (* number_word ohne "eins". Das Zahlwort muss der Anzahl der Parameter
                         entsprechen, sonst Fehler; "diese Zahlen" steht
                         für alle Parameter; Text-Parameter werden mit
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
                         (FF-127). *)

return_stmt       ::= identifier "gibt" return_value "zurück" ;
return_value      ::= "das Ergebnis" | "das Produkt" | "die Summe"
                    | "die Differenz" | "den Quotienten"
                    | identifier | literal ;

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
                    | identifier ( "zeigt" | "teilt" ) identifier
                        "diese Liste"
                    | identifier "löscht die letzte Zahl der Liste"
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
list_position     ::= number_literal | identifier ;
                      (* Zählung ab 1; außerhalb der Liste: Fehler des
                         Kompilers, wenn es beim Kompilieren feststeht,
                         sonst Laufzeitfehler (SF-123) *)

(* --- 8. Bewegung / Modifikation (Beispiele 9, 45) --- *)
movement_stmt     ::= [ article ] identifier "befördert" identifier
                        "um" number_literal unit
                        [ "und verliert dabei immer" number_literal unit
                          [ value_noun ] ]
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
file_ref          ::= FILE_TOKEN | QUOTED_PATH ;
                      (* FILE_TOKEN: Dateiname ohne Pfad, ohne Anführungs-
                         zeichen; QUOTED_PATH: Pfad in Anführungszeichen
                         mit "/", REQ-LEX-05 (FF-047) *)
```

### 3.3 Anführungszeichen-Konventionen und Blockbildung
Anführungszeichenarten: `"..."`, `'...'`, `´...´`, `` `...` ``, `„...“`, `»...«`.

Strings oder Blöcke (kontextabhängig)
1. Strings: Nach Kommunikationsverben (sagt, antwortet, fragt, brüllt, flüstert etc.) und nach Zuweisungsverben ist ein Anführungszeichenpaar ein String-Literal. Bei Ausgaben steht direkt vor dem öffnenden Anführungszeichen ein Doppelpunkt (`sagt: "…"`, FF-102).
2. Multi-Statement-Blöcke (Verzweigungen & Schleifen): Am Anfang einer Anweisung (bzw. als Aktion einer Verzweigung oder als Körper einer Schleife) ist ein Anführungszeichenpaar ein Block. Diese Regel gilt für alle Anführungszeichenarten, auch auf oberster Ebene. Ausnahme: ein Pfad in Anführungszeichen vor einem Dateiverb (REQ-LEX-05). Blöcke werden zur Kompilierzeit einem Sub-Parser übergeben, der die enthaltenen Anweisungen in AST-Knoten übersetzt. Bei mehreren Anweisungen pro Verzweigung/Schleife müssen die Anweisungen in einen Block gesetzt werden, sonst werden die Anweisungen, die nicht in der Verzweigung/Schleife stehen, als unabhängig davon angesehen.
3. Verschachtelung: Verschachtelte Schleifen und Verzweigungen verwenden unterschiedliche Anführungszeichenarten; damit sind bis zu sechs Ebenen möglich. Die Reihenfolge der Arten ist frei wählbar. Ein String oder Block innerhalb eines Blocks darf nicht mit dem Anführungszeichen eines umschließenden Blocks begrenzt werden (sonst endet der umschließende Block).
4. Parameter-Namen in Funktionsdefinitionen: Innerhalb eines Funktionskörpers kennzeichnen Anführungszeichen in den Parameter-Phrasen (`wobei die erste Zahl "X" … heißen`, `wobei die erste "X" heißt …`) den Namen des jeweiligen Parameters. Dies ist kontextsensitiv zu unterscheiden von String-Literalen (vgl. C++-Overloading).

Einfache Anführungszeichen (`'...'`) als Funktionskörper
1. Funktionsdefinitionen: Umschließen den internen Ablauf einer Funktionsdefinition in Kombination mit `merkt sich folgende Schritte:'...'.` Innerhalb dieses Blocks werden Strings, Verzweigungen und Schleifen mit `"..."`, `´...´`, `` `...` ``, `„...“` oder `»...«` geschrieben.

---

## 4. Funktionale Anforderungen & Semantik

### 4.1 Datentypen, Typinferenz & Konvertierung
* REQ-SYN-01 (Statische Typinferenz):
  * Bei Erstzuweisung erhält ein Bezeichner einen festen Typ (`int`, `double`, `str`, `zeichen` (Buchstabe), `list<T>`, `array`, `struct`).
  * Ganzzahlen belegen 256 Bit mit Vorzeichen. Bei einem Überlauf wird wie in C/C++ am anderen Ende des Wertebereichs weitergezählt (Wrap-around).
  * Gleitkommazahlen verwenden das Format IEEE 754 binary256 (Software-Implementierung). Bei einem Überlauf wechselt das Vorzeichen (FF-059): Überschreitet ein Ergebnis (nach dem Runden) den größten darstellbaren Wert von binary256 (≈ `1,61 * 10^{78913}`), ist das Ergebnis immer der kleinste Wert (−größter Wert) (FF-084, FF-105, FF-115). Unterschreitet ein Ergebnis den kleinsten Wert (Überlauf in negativer Richtung, z. B. `-1,61 * 10^{78913}` mal 2), ist das Ergebnis der größte Wert (FF-115).
  * Die Werte ±Unendlich und NaN werden nie erzeugt (FF-084).
  * Ein Zahl-Literal außerhalb des darstellbaren Bereichs erzeugt eine Warnung und wird per Wrap-around abgebildet (FF-059).
  * Gemischte Listen: Direkt nach dem Anlegen werden die Werte bei Bedarf in Richtung `int` → `double` → `str` konvertiert:
    * `int` und `double` gemischt → alle Werte werden `double` (Beispiel 27: `list<double>`).
    * `int` und `str` gemischt → alle Werte werden `str`.
    * `double` und `str` gemischt → alle Werte werden `str`.
    * `int`, `double` und `str` gemischt → alle Werte werden `str`; `int`-Werte werden direkt in `str` umgewandelt (ohne Zwischenschritt über `double`).
    * Beim Anlegen einer gemischten Liste wird sofort konvertiert und eine Warnung ausgegeben.
    * Beim späteren Hinzufügen wird der neue Wert mit Warnung in den beim Anlegen festgelegten Typ der Liste konvertiert, auch bei `int` → `double` (Beispiel 27: `8` → `8,0`) (FF-064).
  * Ein Name darf innerhalb eines Moduls nicht gleichzeitig Funktion und Variable sein (Fehler). Funktionen und Strukturen anderer Module werden qualifiziert angesprochen (REQ-MOD-05) und kollidieren daher nicht.
  * Funktionsüberladung ist nur über die Arität erlaubt: Mehrere Funktionen dürfen denselben Namen tragen, sofern sie sich in der Anzahl der Parameter unterscheiden. Funktionen mit gleichem Namen und gleicher Parameteranzahl, die sich nur in den Parametertypen unterscheiden, sind nicht erlaubt.
  * Der Typ ergibt sich aus dem zugewiesenen Wert (String → `str`, Gleitkommazahl → `double`, Ganzzahl → `int`). Die Gruppe „Zuweisung (Typ aus dem Wert)“ in `Synonyme.md` (`hat den Wert`, `besitzt den Wert` …) ist nur eine Gruppierung.
  * Ausnahme `heißt` und seine Synonyme („Zuweisung eines Texts“, `Synonyme.md`, Abschnitt 1): Sie weisen immer einen Text zu; eine Zahl wird nach REQ-SYN-02 in einen String umgewandelt, und dabei wird die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Zahl <Wert> wird bei „heißt“ in einen Text umgewandelt.` ausgegeben (FF-125, FF-131, FF-134). Steht der Wert in Anführungszeichen (`Paul heißt "22".`, `Paul heißt "<Emma>".`), ist er bereits ein String; dann gibt es keine Warnung (FF-134). Steht der Wert beim Kompilieren noch nicht fest (z. B. nach einer Eingabe), steht für `<Wert>` der Standardwert `0` bzw. bei einer Gleitkommazahl `0,0` (FF-136). Das gilt immer, sobald der Wert von einer Eingabe abhängt, da der Kompiler die Eingabe nicht kennt (FF-138). Beispiele mit `Emma ist 22.`:
    * `Paul heißt "<Emma>".` → `Paul` ist der String `"22"` (wegen `heißt` und weil der Platzhalter in Anführungszeichen steht).
    * `Paul heißt <Emma>.` → `Paul` ist der String `"22"` (wegen `heißt`), mit Warnung (FF-134).
    * `Paul hat den Wert von "<Emma>".` → `Paul` ist der String `"22"` (wegen der Anführungszeichen).
    * `Paul hat den Wert von <Emma>.` → `Paul` ist die Zahl `22`.
    * `Paul heißt Emma.` → `Paul` ist der String `"22"`, da `Emma` nicht in Anführungszeichen steht und deshalb die Variable gemeint ist (FF-131), mit Warnung (FF-134).
    * `Paul heißt <Emma + 2>.` → Zuerst wird `Emma + 2` gerechnet (`24`), dann wird das Ergebnis in einen Text umgewandelt: `Paul` ist der String `"24"` (FF-135).
    * `Paul heißt Emma + 2.` → Ohne Klammern wird nicht gerechnet: `Emma` wird in einen Text umgewandelt und `2` als Text angehängt; `Paul` ist der String `"222"`. Ist `Emma` ein String (`Emma heißt "Anna".`), wird ebenso angehängt: `"Anna2"` (FF-135). Ist `Emma` eine Zahl, gibt es für den ganzen Satz eine einzige Warnung, da das Ergebnis eine Umwandlung ist (FF-136); für `<Wert>` steht das Ergebnis: `Die Zahl 222 wird bei „heißt“ in einen Text umgewandelt.` (FF-138). Statt `+` sind auch `plus` und `und` zulässig (`Paul heißt Emma plus 2.`, `Paul heißt Emma und 2.`) (FF-142; ersetzt FF-137, Frage 4). Folgt auf `und` eine vollständige Anweisung (Subjekt und Verb), verbindet `und` zwei Anweisungen; sonst wird angehängt (FF-144): `Paul heißt Emma und Anna.` hängt an, `Paul heißt Emma und Anna sagt ihren Namen.` sind zwei Anweisungen (`Paul heißt Emma.` und `Anna sagt ihren Namen.`).
  * Rechnen mit Texten: siehe REQ-SYN-14 (FF-135, FF-137).
  * Ein Platzhalter ohne Anführungszeichen (`<Emma>`, `[Emma]`) ist überall zulässig, wo ein Variablenname als Wert stehen darf, und bedeutet dasselbe wie der Name; darin darf auch eine Rechnung stehen (`Paul hat den Wert von <Emma + 2>.`) (FF-131, EBNF `placeholder`).
  * `hat den Wert von` ist gleichbedeutend mit `hat den Wert`, auch bei den Synonymen (`besitzt den Wert von` …) (FF-131).
  * Ausnahme `ist` und seine Synonyme („Zuweisung einer Zahl“, `Synonyme.md`, Abschnitt 1): Ein String-Wert wird mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt (`X ist "Apfel".`, FF-054). Das gilt auch für den Wert einer String-Variable (`Paul heißt "Paul". X ist Paul.` → `X` erhält die UTF-8-Byte-Summe von `"Paul"`) (FF-080).
  * Allgemein gilt: Passt der Wert (Ganzzahl, Gleitkommazahl, String) nicht zum Zuweisungsverb, wird er umgewandelt; das gilt für alle Formen mit `ist`, z. B. auch `X ist das Negative von Y` mit einem String `Y` (FF-080).
  * Ausnahme Felder von Strukturen und Arrays: Hier entscheidet der Typ des Feldes, nicht das Zuweisungsverb `ist` (FF-096):
    * `Paul ist eine Person, …, sein Wohnort ist "Salzburg"` (Beispiel 30): `"Salzburg"` bleibt ein String. Hat das Feld noch keinen Typ, ergibt er sich bei dieser ersten Zuweisung aus dem Wert (`str`), nicht aus `ist`.
    * `Das erste Feld von der ersten Zeile vom Spielbrett ist Anna.`: Der Wert von `Anna` wird bei Bedarf in den Elementtyp des Arrays umgewandelt (REQ-SYN-02).
    * `Anna ist der Wert, der im ersten Feld in der ersten Zeile vom Spielbrett steht.`: `Anna` erhält den Elementtyp des Arrays, bei einem Array aus `int` also `int`, bei einem Array aus Strings `str` (FF-096, FF-116). Das gilt nur, wenn `Anna` dabei ihren Typ erhält. Hat `Anna` bereits einen anderen Typ, behält sie ihn, und der Wert wird mit Warnung nach REQ-SYN-02 umgewandelt (FF-126).
  * Eine Variable wechselt ihren Typ nie: Bei jeder späteren Zuweisung mit `ist` (und allen anderen Zuweisungsformen) wird der Wert nach REQ-SYN-02 in den bereits festgelegten Typ umgewandelt (FF-126).
  * Typen von Strukturfeldern werden bei der ersten Zuweisung an das Feld festgelegt (per Backtracking über die Quelltextreihenfolge), und zwar innerhalb der Bibliothek, in der die Struktur definiert ist. Ist dort keine Typzuweisung möglich, ist der Feldtyp `str`; spätere Zuweisungen anderer Typen (z. B. aus dem Hauptprogramm) werden nach REQ-SYN-02 konvertiert.
  * Standardwerte: Buchstabe `''` (NUL-Zeichen), String `""`, Int `0`, Double `0,0`. Eine Variable kann ohne Wert deklariert werden (`Anna ist ein Text.`, `Emma ist eine Zahl.`, `Lena ist eine Gleitkommazahl.`, EBNF `type_declaration`). Bis zu ihrer ersten Eingabe oder Zuweisung hat sie den Standardwert ihres Typs (`""`, `0`, `0,0`) (FF-138, FF-140). Wird sie vorher gelesen, gibt es die Warnung `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Die Variable <Name> hat hier noch keinen Wert.` (FF-140). Beispiel: `Anna ist ein Text. Max heißt Anna + "3". Anna hat den Wert "52".` → `Max` ist `"3"`, mit dieser Warnung in der zweiten Zeile (FF-140). (Statt `+` ist auch `plus` zulässig: `Max heißt Anna plus "3".`, FF-142) `""`, `'\0'` und `0x0` bezeichnen bei Strings dasselbe: einen String aus dem NUL-Zeichen mit der Länge 1 (FF-057, REQ-LEX-03).
* REQ-SYN-02 (Deterministische Typkonvertierung):
  * Zahl $\rightarrow$ String: Konvertierung in Dezimaldarstellung (`2` $\rightarrow$ `"2"`); Gleitkommazahlen mit Komma (`1,25`).
  * String $\rightarrow$ Zahl: Aufsummierung der vorzeichenlosen UTF-8-Bytes (nicht Codepoints) des Strings. Bei jeder impliziten Konvertierung wird eine Warnung inkl. Zeilennummer ausgegeben: `[WARNUNG]: String wird implizit in eine Zahl konvertiert (UTF-8-Byte-Summe).` (Datei, Zeile und Spalte nach NFR-03, FF-120)
  * String $\rightarrow$ Double: Der String wird zuerst nach obiger Regel in einen `int` und dieser dann in einen `double` umgewandelt.
  * Int $\rightarrow$ Double: implizit, ohne Warnung. Ausnahme: beim Anlegen einer gemischten Liste und beim Hinzufügen zu einer Liste mit Warnung (REQ-SYN-01).
  * Double $\rightarrow$ Int: Es wird mathematisch zur geraden Zahl gerundet (Banker's Rounding: `2,5` → `2`, `3,5` → `4`, `-2,5` → `-2`). Bei jeder solchen Umwandlung wird eine Warnung ausgegeben.
  * Ganzzahl im Vergleich mit Gleitkommazahl: Die Ganzzahl wird in eine Gleitkommazahl umgewandelt.
  * Währungen: Ein Wert mit Währungsangabe wird automatisch als `double` gespeichert (Multiplikation mit `1,0`), auch ohne Komma (`5000€` → `5000,0`). Als Währungsangabe gelten die international anerkannten Währungssymbole (z. B. `€`); gibt es für eine Währung kein solches Symbol, gilt ihre erkennbare Abkürzung (z. B. `CHF` für den Schweizer Franken). Ausgeschriebene Währungen (z. B. `Euro`) werden als Variablennamen erkannt. Die Liste der Symbole und Abkürzungen steht in `Synonyme.md`, Abschnitt 10 (alle Unicode-Währungssymbole der Kategorie `Sc`, für Währungen ohne Symbol die Codes nach ISO 4217).
  * Struktur-Fallback: Wird einer Strukturvariable mit irgendeiner Zuweisungsform ein Einzelwert zugewiesen, wird er dem ersten Feld exakt gleichen Typs zugewiesen; gibt es keines, dem ersten Feld, in das er implizit konvertiert werden kann. Es wird eine Compiler-Warnung ausgegeben. Gibt es kein solches Feld, ist das ein Fehler. Sonderregel für `heißt`: REQ-SYN-11.
* REQ-SYN-03 (Referenzen, Deep Copy & Speicherverwaltung):
  * Deep Copy: Die Verben übergibt, kopiert, schenkt sowie Standardzuweisungen und die Übergabe von Strukturen erzeugen eine tiefe Kopie von Listen/Strukturen.
  * Referenz: Die Verben zeigt, teilt (und ihre Synonyme) erzeugen eine Referenz.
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
  * Relative Pfade werden bei der Ausführung vom Ordner aus aufgelöst, in dem das erzeugte Programm liegt, nicht vom Arbeitsverzeichnis (FF-117, FF-128). Liegt das Programm in `/` und steht im Quelltext `../../test.txt`, wird `/test.txt` verwendet; liegt es in `/home/testuser/Documents/Programm`, wird `/home/testuser/test.txt` verwendet.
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
  * Unbenannte Parameter werden automatisch nach dem Alphabet benannt: `A` bis `Z`, dann `Ä`, `Ö`, `Ü`, `ẞ` (30 Namen). Abkürzungen internationaler Währungen (z. B. `CHF`) werden übersprungen. Diese Reihenfolge (Umlaute und `ẞ` nach `Z`) gilt für alle Längen (FF-119; die Reihenfolge aus der Antwort zu FF-108 entfällt).
  * Die Namen werden nur an unbenannte Parameter vergeben, der Reihe nach: Bei `Lisa übernimmt drei Zahlen, wobei die erste "Geschwindigkeit" heißt …, und die zweite heißt "Auto".` heißt der dritte Parameter `A` (FF-066).
  * Auch automatisch erzeugte Namen müssen REQ-LEX-01 entsprechen; die bisherige Fortsetzung `AA`, `AB` … ab dem 31. unbenannten Parameter ist daher nicht zulässig (FF-051).
  * Ab dem 31. unbenannten Parameter: `Aa`, `Ab`, … `Az`, `Aä`, `Aö`, `Aü`, `Aß`, dann `Ba`, `Bb`, … nach demselben Schema. Aus historischen Gründen werden `Ss` und alle Namen übersprungen, die mit `Ss` beginnen (`Ssa`, `Ssb`, …, `Sss`, …) (FF-078, FF-108, FF-119).
  * Übersprungen werden außerdem alle Namen, die einem reservierten Wort, Schlüsselwort oder Pronomen gleichen (REQ-LEX-01, REQ-LEX-01a), z. B. `Ab`, `Am`, `An`, `Da`, `Er`, `Es`, `Im`, `In`, `Ob`, `So`, `Um`, `Wo`, `Zu` (FF-095).
  * Die Anzahl unbenannter Parameter ist (zumindest in der Theorie) unbegrenzt. Sind alle Namen einer Länge vergeben, wird ein Buchstabe mehr verwendet (FF-095, FF-108). Auch längere Namen enthalten die Umlaute und `ß`, jeweils nach `z` (`a` … `z`, `ä`, `ö`, `ü`, `ß`; am Anfang `A` … `Z`, `Ä`, `Ö`, `Ü`, `ẞ`): `Aaa`, `Aab`, … `Aaz`, `Aaä`, `Aaö`, `Aaü`, `Aaß`, `Aba`, … bis `ẞßß`, danach `Aaaa`, … (FF-108, FF-119).
  * Die Namen werden auch bei gemischt benannten und unbenannten Parametern der Reihe nach an die unbenannten vergeben: Bei `Zug übernimmt vier Texte, wobei der erste "Paul" und der dritte "Anna" heißen.` heißen der zweite und vierte Parameter `A` und `B`; bei `… wobei der erste "Paul" und der zweite "Anna" heißen.` der dritte und vierte; bei `… wobei der dritte "Paul" und der vierte "Anna" heißen.` der erste und zweite (FF-091).
  * Argumente werden den Parametern nach Typen zugeordnet: Das n-te Argument eines Typs wird dem n-ten Parameter desselben Typs übergeben (Beispiel: Parametertypen `int, int, double, string, int, string`, Argumenttypen `int, int, int, double, string, string` → die drei `int`-Argumente gehen der Reihe nach an die drei `int`-Parameter, der `double` an den `double`, die beiden Strings der Reihe nach an die beiden String-Parameter).
  * Reihenfolge der Zuordnung (FF-104, FF-114): zuerst die benannten Argumente an die gleichnamigen Parameter, dann die übrigen Argumente nach Typen (wie oben), dann die danach noch übrigen Argumente der Reihe nach an die noch freien Parameter, mit Umwandlung.
  * Passt der Typ eines Arguments nicht zum Typ des Parameters, dem es zugeordnet wird, wird es immer nach REQ-SYN-02 umgewandelt (FF-104). Die bisherige Regel, nach der eine abweichende Anzahl von Argumenten eines Typs ein Fehler ist, entfällt damit.
  * Als Parameter ist jeder Typ zulässig, sofern er vor der Funktion deklariert und definiert wurde (eine Struktur, die erst nach der Funktion definiert wird, ist in der Funktion unbekannt → Fehler).
  * Eine Funktion hat genau einen Rückgabewert; mehrere Werte werden über eine Struktur zurückgegeben. Der Rückgabetyp ist der Typ des zurückgegebenen Werts; ohne Rückgabe ist er `void`.
  * Ein Aufruf ohne Verwendung des Rückgabewerts ist erlaubt. Wird das Ergebnis einer Funktion ohne Rückgabewert einer Variable zugewiesen, ist das ein Fehler.
  * Aufrufe ohne Argumente: `<Funktion> wird ausgeführt.` (Ergebnis wird verworfen); mit Ergebnis: `<Funktion> wird von <Variable> ausgeführt und merkt sich das Ergebnis.` bzw. `<Variable> führt <Funktion> aus und speichert das Ergebnis ab.` (Synonyme: `Synonyme.md`, Abschnitt 4).
  * Aufruf mit einem Argument: `Rad wird die Zahl 2 gegeben.` oder mit einer übergebenden Variable `Emma übergibt Flurina "Emma".` (FF-102): `Emma` ist nur die Übergebende, der Parameter von `Flurina` erhält den String `"Emma"`, das Ergebnis wird verworfen. Platzhalter in Argumenten werden ausgewertet: Bei `Emma übergibt Flurina "<Emma>".` erhält der Parameter den Wert von `Emma` (FF-102, FF-113). Ist `Flurina` keine Funktion, sondern eine Variable, wird der Wert in `Flurina` geschrieben, mit der Zuweisung, die zum Typ von `Flurina` passt (`Emma übergibt Paul "Hallo".` → `Paul` erhält `Hallo`, bei einer Zahlvariable nach REQ-SYN-02 umgewandelt) (FF-113). Ein Argument in Anführungszeichen ist immer ein String, auch wenn es nur aus einem Platzhalter besteht (`"<Emma>"` → `"22"`) (FF-125). Existiert `Paul` weder als Funktion noch als Variable, ist das ein Fehler wie beim Aufruf einer nicht existierenden Funktion (REQ-FILE-08) (FF-125). Aufruf mit Text-Argumenten: `Seilbahn werden die Texte "a" und "b" gegeben.`; die Angabe `die Texte` ist optional (FF-066).
  * Benannte Argumente (`für <Funktion>.<Parameter>`) werden nur verwendet, wenn die Argumente nicht in der deklarierten Reihenfolge übergeben werden. Bei `Zug übernimmt zwei Zahlen, wobei der erste "Hallo" heißt, und die zweite "Bus".` setzt `Zug werden "eins" für Zug.Bus und "zwei" für Zug.Hallo übergeben.` den Parameter `Bus` auf `"eins"` und `Hallo` auf `"zwei"`; `Zug werden "eins" und "zwei" übergeben.` setzt `Hallo` auf `"eins"` und `Bus` auf `"zwei"` (FF-066).
  * Da die Parameter von `Zug` als Zahlen deklariert sind, werden die übergebenen Texte in Zahlen umgewandelt (REQ-SYN-02) (FF-091, FF-104).
  * Benannte und unbenannte Argumente dürfen in einem Aufruf gemischt werden: Zuerst werden die benannten Argumente ihren Parametern zugeordnet, danach die unbenannten der Reihe nach den übrigen Parametern (FF-104). Beispiel: Bei `Zug werden "eins" und "zwei" für Zug.Hallo übergeben.` erhält `Hallo` den Wert `"zwei"` und `Bus` den Wert `"eins"`, jeweils in eine Zahl umgewandelt.
  * Im Funktionskörper muss das Subjekt der Funktionsname sein, außer bei Zuweisungen an lokale Variablen.
  * Eine Funktion darf nicht vor ihrer Definition aufgerufen werden; der Parser sammelt dafür einen Fehler, der die Kompilierung verhindert. Wechselseitige Rekursion ist dadurch ausgeschlossen.
  * Direkte Rekursion ist nur erlaubt, wenn zwischen dem Beginn der Funktion und dem eigenen Aufruf eine Variable, die verändert und als Parameter übergeben wird, in der Bedingung einer Wenn-Verzweigung steht. Geprüft wird per Backtracking vom eigenen Aufruf zurück bis zum Funktionsanfang: Alle veränderten Variablen werden gemerkt, dann wird geprüft, ob eine davon, die als Parameter übergeben wird, in einer solchen Bedingung vorkommt. Andernfalls ist die Rekursion ein Fehler.
* REQ-SYN-08 (Gültigkeitsbereiche):
  * Variablen sind nur innerhalb der Funktion, Schleife oder Verzweigung gültig, in der sie definiert wurden.
  * Funktionen dürfen Top-Level-Variablen lesen und ändern.
  * Es gibt keine Verdeckung: Eine Zuweisung in einem inneren Block an einen Namen, der außen bereits existiert, ändert die äußere Variable.
  * Die Bedingung einer do-while-Schleife darf Variablen verwenden, die erst in ihrem Schleifenkörper definiert werden; die Bedingung einer while-Schleife nicht.
  * Funktionen und Strukturen folgen REQ-MOD-05 bis REQ-MOD-07.
  * Eine Funktion sieht nur Top-Level-Variablen, die vor ihr definiert wurden (FF-065).
  * Ein Parameter mit dem Namen einer Top-Level-Variable ist ein Fehler (FF-065).
  * Bibliotheken geben nur Funktionen und Strukturen weiter, keine Variablen (REQ-MOD-05, FF-088).
  * Eine Bibliothek darf Top-Level-Variablen haben, und ihre Funktionen dürfen sie verwenden, denn jede Bibliothek kann auch als eigenes Hauptprogramm übergeben werden (FF-088). Da der Top-Level-Code einer Bibliothek nie ausgeführt wird (REQ-MOD-08), gilt beim Einbinden:
    * Wird im Hauptprogramm eine Funktion einer Bibliothek verwendet, die einen Wert aus einer Top-Level-Variable der Bibliothek erwartet, ist das ein Fehler: `[FEHLER]: Du willst die Funktion <Funktionsname> von der Bibliothek <Name der Bibliothek> im Hauptprogramm verwenden.`
    * Bindet das Hauptprogramm eine Bibliothek mit einer solchen Funktion ein, verwendet sie aber nicht, ist das eine Warnung: `[WARNUNG]: Die Bibliothek <Name der Bibliothek> besitzt die Funktion <Funktionsname>, die einen Wert von einer Top-Level Variable erwartet.` (FF-088, FF-105)
    * Die Regeln gelten auch bei indirekter Verwendung: Ruft die Funktion `F` die Funktion `G` derselben Bibliothek auf und verwendet `G` die Top-Level-Variable, gilt `F` ebenfalls als solche Funktion (FF-100).
    * Aufrufe aus einer anderen Bibliothek (FF-100): Verwendet die Funktion `A` der Bibliothek `Eins` eine Top-Level-Variable von `Eins` und ruft die Funktion `B` der Bibliothek `Zwei` die Funktion `A` auf, gilt:
      * Wird `B` im Hauptprogramm nicht verwendet, ist das eine Warnung: `[WARNUNG]: Die Funktion <Funktionsname> in der Bibliothek <Bibliothekenname> verwendet eine globale Variable, und diese Funktion wird von der Funktion <Funktionsname, die die originale Funktion aufruft> in der Bibliothek <Bibliothek, die die Funktion von der Bibliothek aufruft> in der Zeile <Zeilennummer> aufgerufen.`
      * Wird `B` im Hauptprogramm aufgerufen, ist das ein Fehler: `[FEHLER]: Die Funktion <Funktionsname> in der Bibliothek <Bibliothekenname> verwendet eine globale Variable, und diese Funktion wird von der Funktion <Funktionsname, die die originale Funktion aufruft> in der Bibliothek <Bibliothek, die die Funktion von der Bibliothek aufruft> in der Zeile <Zeilennummer> aufgerufen. Die Funktion <Funktionsname, die die originale Funktion aufruft> in der Bibliothek <Bibliothek, die die Funktion von der Bibliothek aufruft> in der Zeile <Zeilennummer> wird im Hauptprogramm aufgerufen.` (FF-100, FF-116)
    * Funktionen dürfen Top-Level-Variablen auch schreiben (FF-100). Bibliotheken und Programme, die eine Bibliothek einbinden, können nicht auf deren Top-Level-Variablen zugreifen (FF-111). Fehler und Warnung oben gelten bei jeder Verwendung einer Top-Level-Variable, also auch, wenn eine Funktion sie nur schreibt (FF-122).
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
  * `<Variable> heißt "…"`: Bei einer Struktur wird das Feld `Name` bzw. `Namen` befüllt, falls es existiert, sonst das erste String-Feld. Bei einer String-Variable wird der Wert ersetzt bzw. die Variable als String festgelegt und befüllt. Bei einer Variable anderen Typs wird der Wert nach REQ-SYN-02 mit Warnung umgewandelt. Dasselbe gilt für `… hat sie in … umbenannt` (FF-072).
  * Bei der Übergabe wird eine tiefe Kopie erstellt.
  * Verschachtelte Strukturen sind in Version 1 nicht vorgesehen.
* REQ-SYN-12 (Arrays):
  * `<X> * <Y> Feldern` bedeutet X Zeilen mit je Y Feldern (Beispiel 29: `5 * 9` → `[5][9]`). Zeilen und Felder werden ab 1 gezählt: `Im <m.> Feld in der <n.> Zeile` adressiert `[n-1][m-1]`. Indizes können als Ordinalzahl (`im ersten Feld`) oder als Zahl (`das Feld 1 von der Zeile 1`) angegeben werden (EBNF `field_ref`).
  * Der Name des Arrays ist bei jedem Zugriff Pflicht (`… vom Spielbrett …`), auch beim Lesen in eine Variable und beim Schreiben aus einer Variable (FF-067).
  * Elementtyp: `Buchstaben` → `zeichen`, `Zahlen` → `int` (Beispiel 29), `Zeichenketten`/`Strings`/`Text` → `str` (Beispiel 40). Fehlt der Zusatz `, wo … hineingeschrieben werden können`, ermittelt der Parser den Elementtyp aus der ersten Zuweisung an das Array. In Arrays mit `Zahlen` dürfen auch Gleitkommazahlen geschrieben werden; der Elementtyp bleibt `int`, der Wert wird nach REQ-SYN-02 zur geraden Zahl gerundet, mit Warnung (FF-067).
  * Initialwerte: `""` (String aus dem NUL-Zeichen, REQ-SYN-01) bei Strings, `0` bei Int, `0,0` bei Double, `''` bei Buchstaben.
  * Ausgabe eines Feldes, gleichbedeutende Formen: `Das Spielbrett gibt das erste Feld in der ersten Zeile aus.`, `Das Spielbrett gibt das Feld 1 von der ersten Zeile aus.`, `Das Spielbrett gibt das Feld 1 von der Zeile 1 aus.`
  * Lesen in eine Variable: `Anna ist der Wert, der im ersten Feld in der ersten Zeile vom Spielbrett steht.` Schreiben aus einer Variable: `Das erste Feld von der ersten Zeile vom Spielbrett ist Anna.`
  * Bereichsprüfung: Ein Zugriff außerhalb der Grenzen mit im Quelltext festen Indizes ist ein Fehler des Parsers; ergibt er sich erst zur Laufzeit (z. B. aus einer Eingabe), ist er ein Laufzeitfehler.
* REQ-SYN-13 (Listen):
  * Bei `Lisa übergibt Flurina eine Liste …` werden beide Variablen erzeugt; `Flurina` erhält eine tiefe Kopie.
  * Eine leere Liste ist erlaubt (wie in Python) und wird mit `Lisa ist eine Liste.` angelegt. Ihr Typ ergibt sich per Backtracking aus dem ersten zugeordneten Wert (FF-064). Nur wenn sich der Typ nicht deterministisch ermitteln lässt, ist er `list<str>` (F-057, FF-091).
  * Ausgabe: Die Elemente werden durch `, ` getrennt, die letzten beiden durch ` und ` (Liste mit 1, 2 und 3 → `1, 2 und 3`). Eine leere Liste wird als `Die Liste <Listenname> ist leer.` ausgegeben.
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
      * Herausnehmen eines Werts, der nicht in der Liste ist: Das Programm gibt zur Laufzeit eine Warnung aus.
  * `löscht die letzte Zahl der Liste` auf einer leeren Liste führt zu einem Laufzeitfehler.
* REQ-SYN-14 (Rechnungen):
  * Operanden sind Zahlen oder Bezeichner (`argument`). Die Reihenfolge ist wie geschrieben: `X subtrahiert A und B` → `A - B`, Quotient analog `A / B`.
  * `zusammen` ist bei `addiert`, `subtrahiert`, `multipliziert` und `dividiert` verboten. `X rechnet A und B zusammen` (wie `X zählt A und B zusammen`) addiert A und B. `berechnet <Nomen>` verlangt `von` (`X berechnet das Produkt von A und B`); `X berechnet das Produkt A und B` ist ungültig. `X berechnet den Quotienten von A und B aus` ist gültig (Beispiel 41) (FF-081).
  * Das Subjekt erhält das Ergebnis. `, und sagt das Ergebnis` gibt anschließend den Wert des Subjekts aus. `… aus und merkt sich das Ergebnis` (Beispiel 41) speichert das Ergebnis ebenfalls im Subjekt.
  * `X zählt A dazu` erhöht den eigenen Wert von X um A; `X zieht A ab` und `X ist minus A` vermindern ihn um A (`Synonyme.md`, Abschnitt 3; FF-059).
  * Negation: `X ist das Negative von Y` weist X den negierten Wert von Y zu (FF-059).
  * `, und dividiert <A> durch diese Summe` (Beispiel 42) dividiert A durch das Ergebnis der vorangehenden Rechnung; das Subjekt erhält das Ergebnis.
  * Rechnen mit Texten (FF-135, FF-137; ersetzt die Regel, nach der String-Operanden immer nach REQ-SYN-02 in die UTF-8-Byte-Summe umgewandelt wurden, und die Regel aus FF-135, nach der mit Texten nur addiert werden durfte):
    * Addition: Texte werden ohne Leerzeichen aneinandergehängt; das Ergebnis ist ein Text (`X addiert "Anna" und "Paul".` → `"AnnaPaul"`). Ist ein Operand eine Zahl, wird sie mit Warnung in einen Text umgewandelt (`X addiert "Anna" und 3.` → `"Anna3"`).
    * Subtraktion und Division mit mindestens einem Text: Jeder Text wird ohne Warnung nach REQ-SYN-02 in seine UTF-8-Byte-Summe umgewandelt, die Zahlen werden in der geschriebenen Reihenfolge verrechnet, und das Ergebnis wird zurück in einen Text umgewandelt (`"Paul"` − `"Anna"` → `402 − 382` → `"20"`; `X subtrahiert "Anna" und 3.` → `"379"`) (FF-137, FF-139). Eine Gleitkommazahl als Ergebnis wird wie bei der Ausgabe mit Dezimalkomma in Text umgewandelt (REQ-SYN-02) (FF-139).
    * Multiplikation: Der Text wird so oft hintereinander geschrieben, wie der andere Operand angibt, auch wenn die Zahl zuerst steht (`X multipliziert "Anna" und 3.` und `X multipliziert 3 und "Anna".` → `"AnnaAnnaAnna"`) (FF-139). Sind beide Operanden Texte, wird der erste wiederholt und der zweite dafür in seine UTF-8-Byte-Summe umgewandelt (`"Anna"` mal `"Paul"` → `"Anna"` 402-mal).
      * Mit `0` oder `""` (Byte-Summe `0`) entsteht `""`; eine Gleitkommazahl wird nach REQ-SYN-02 zur geraden Zahl gerundet (`2,5` → `2`) (FF-139).
      * Mit einer negativen Zahl ist das ein Fehler: `[FEHLER]: <Datei>:<Zeile>:<Spalte>: Es wird versucht einen Text weniger als null mal auszugeben.` (FF-139). Steht die Zahl erst zur Laufzeit fest (z. B. nach einer Eingabe) und ist sie bei der Multiplikation negativ, endet das Programm mit einem Laufzeitfehler (Exit-Code `8`, REQ-SEM-06): `[LAUFZEITFEHLER]: Es wird versucht einen Text weniger als null mal auszugeben.` (FF-141). Maßgeblich ist der Wert der Zahl zum Zeitpunkt der Multiplikation; was danach mit der Variable geschieht, spielt keine Rolle (FF-143). Beispiele:
        * `Anna ist -5. Max rechnet Anna mal "Ich" und merkt sich das Ergebnis. Anna ist 6.` → Fehler (der Wert steht beim Kompilieren fest).
        * `Anna ist 5. Max rechnet Anna mal "Ich" und merkt sich das Ergebnis. Anna ist -6.` → `Max` ist `"IchIchIchIchIch"`.
    * Bei Subtraktion, Multiplikation und Division mit Texten wird eine Warnung ausgegeben: `[WARNUNG]: <Datei>:<Zeile>:<Spalte>: Es wird mit Texten subtrahiert.` bzw. `… multipliziert.` / `… dividiert.` (FF-139)
    * Bei `ist` (Zuweisung einer Zahl) wird ein Text dagegen zuerst mit Warnung nach REQ-SYN-02 in eine Zahl umgewandelt und dann gerechnet: `Emma summiert "Anna" und 2.` → `382 + 2` → `384` (FF-137).
    * Die Regeln gelten auch für Text-Parameter bei `diese … Zahlen` (FF-132, FF-137).
    * Ist das Subjekt schon eine Zahl, gilt dasselbe wie bei `ist`: Ein Text wird zuerst in eine Zahl umgewandelt, dann wird gerechnet (`X ist 5. X addiert "Anna" und 3.` → `X` ist `382 + 3` = `385`) (FF-139).
  * Ganzzahl / Ganzzahl ergibt einen `double`. Wird das Ergebnis direkt ausgegeben, wird die Gleitkommazahl ausgegeben; wird es in einem `int` gespeichert, wird nach REQ-SYN-02 mit Warnung gerundet (Beispiel 41: `1,25` → `1`).
  * Division durch 0: Steht zur Compile-Zeit deterministisch fest, dass durch 0 dividiert wird, ist das ein Compile-Fehler (`[FEHLER]`). Sonst – z. B. wenn der Divisor aus einer Eingabe stammt – wird vor jeder Division geprüft, ob der Divisor 0 ist; in diesem Fall endet das Programm mit einem Laufzeitfehler (FF-098). Meldung zur Laufzeit: `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` (REQ-SEM-06, FF-082, FF-109; Beispiele 14, 41, 42). Meldung des Compile-Fehlers: `[FEHLER]: Hier wird durch 0 geteilt.`; Datei, Zeile und Spalte stehen nach NFR-03 vor dem Text, die Datei immer (FF-109, FF-120).
  * In Funktionen: `zählt … zusammen` summiert alle Werte zwischen `zählt` und `zusammen`. Das Verbot von `zusammen` bei `addiert`, `subtrahiert` und `multipliziert` gilt auch in Funktionskörpern; dort gelten für diese Verben dieselben Formen wie außerhalb (EBNF `calculation_stmt`) (FF-097).
  * `dividiert A und B` ist ungültig; gültig ist `dividiert A durch B` (FF-097).
  * `das Ergebnis` ist der zuletzt berechnete Wert der Funktion; wurde nichts berechnet, ist es die Summe der Parameter (kein Fehler). `das Produkt`, `die Summe`, `die Differenz`, `den Quotienten` sind der zuletzt berechnete Wert dieser Operation; wurde keiner berechnet, wird die Operation auf alle Parameter von links nach rechts angewendet (Beispiele 23, 24).
  * In Funktionskörpern darf bei `addiert` und `multipliziert` `diese zwei Zahlen` (EBNF `parameter_ref`) für die Parameter stehen (`Flurina addiert diese zwei Zahlen.`); bei `subtrahiert` und `dividiert` nicht, da dort die Reihenfolge eine Rolle spielt (FF-127).
    * Statt `zwei` ist jedes Zahlwort bis `zwölf` zulässig (`diese drei Zahlen` …). Das Zahlwort muss der Anzahl der Parameter entsprechen; sonst ist das ein Fehler (`Flurina addiert diese zwei Zahlen.` bei drei Parametern) (FF-132).
    * `diese Zahlen` ohne Zahlwort steht für alle Parameter (FF-132).
    * Text-Parameter gehören ebenfalls dazu; für sie gelten die Regeln zum Rechnen mit Texten (`addiert diese Zahlen` hängt Texte aneinander) (FF-132, FF-137).
  * Bei `… und merkt sich die Zahl …, welches <Funktion> zurückgibt` ist das Subjekt die Zielvariable.
  * `das Ergebnis` ist außerhalb der Funktion nur verwendbar, wenn es zurückgegeben und einer Variable zugewiesen wurde.
* REQ-SYN-15 (Vergleiche):
  * `größer` (>), `kleiner` (<), `größer gleich` (≥), `kleiner gleich` (≤), `gleich` (=), `ungleich` (≠) und ihre Synonyme aus `Synonyme.md`, Abschnitt 6.
  * `älter`, `schwerer`, `jünger`, `leichter` sind nur für Zahlen (Ganzzahlen und Gleitkommazahlen) zulässig.
  * `länger` und `kürzer` sind für Zahlen und Strings zulässig; bei Strings wird die Länge der Strings verglichen. Ein String aus dem NUL-Zeichen (`""`) hat dabei die Länge 1 (REQ-LEX-03, FF-105).
  * Strings können mit `gleich` und `ungleich` verglichen werden sowie mit `länger`/`kürzer` (Länge).
  * Vorrang in Bedingungen: 1. Klammern, 2. `und` vor `oder`, 3. von links nach rechts.
  * Fehlt in einer Bedingung der Vergleichspartner (`falls Anna kleiner ist`, Beispiel 36), gilt der Vergleichspartner der vorhergehenden Bedingung derselben Wenn-Anweisung.
  * `<Operand> <Operand> ist` (z. B. `Wenn Anna 52 ist`, Beispiel 43) prüft auf Gleichheit.
* REQ-SYN-16 (Bewegung):
  * `X befördert Y um N <Einheit>` erhöht den Wert von Y um N. Ist Y ein String, wird die Zahl an den String angehängt. Zwischen `int` und `double` wird der Betrag in den Typ von Y umgewandelt (Double→Int nach REQ-SYN-02).
  * `X verliert N <Einheit> [Wertnomen]` bzw. `X verliert den Wert N` vermindert den Wert von X um N (Beispiele 9, 45).
  * `X wird um N [Einheit] erhöht` erhöht den Wert von X um N (`Synonyme.md`, Abschnitt 3, „Erhöhen“; FF-079).
  * `verliert` ist ein Compile-Fehler, wenn X ein String, ein Buchstabe, eine Liste mit Strings oder eine Struktur ist, deren Felder alle Strings sind. Ist X eine Zahl und N ein String, wird N nach REQ-SYN-02 in eine Zahl umgewandelt. Ist X eine Liste mit Zahlen, werden alle Elemente vermindert; ist X eine Struktur, werden alle Zahlfelder vermindert, sofern kein bestimmtes Feld (Wertnomen) angesprochen wird (FF-068).
  * `immer` hat keine eigene Bedeutung. Bei Strukturen bezeichnet das Wertnomen das gleichnamige Feld.
* REQ-SYN-17 (Einheiten): Einheiten werden geparst und im AST gespeichert, aber nicht geprüft und haben – außer Währungen (REQ-SYN-02) – keinen Einfluss auf Typ oder Ausgabe. Der Lexer trennt ein Währungssymbol von einer direkt vorangehenden Zahl (`5000€`).
* REQ-SYN-18 (Ein- und Ausgabe):
  * `gibt … aus` und `sagt` sind gleichwertig. `X sagt.` gibt den Wert von X aus. `X sagt: "<Text>"` gibt den Text aus. Ausgaben eines Textes sind nur mit einem Doppelpunkt direkt vor dem öffnenden Anführungszeichen gültig (FF-102), auch in Inversionsstellung (`sagt Anna: "gleich"`) und mit Plural-Subjekt (`sagen die zwei: "…"`).
  * Jede Ausgabeanweisung endet mit einem Zeilenumbruch `\n`; Eingabeaufforderungen (`fragt nach …: "…"`) enden ohne Zeilenumbruch.
  * Gleitkommazahlen werden mit Dezimalkomma in der kürzesten exakten Darstellung ausgegeben (z. B. `1,25`, `5,0`).
  * Programmausgaben erfolgen auf stdout in UTF-8.
  * Eingabe: Es wird genau eine Zeile gelesen; der Zeilenumbruch bestätigt die Eingabe. Wird ein mehrzeiliger Text eingefügt, wird nur die erste Zeile übernommen und der Rest des Eingabepuffers verworfen.
  * Leere Eingabe (nur Enter): `0` bei `int`, `0,0` bei `double`, bei Strings `""` (String aus dem NUL-Zeichen, Länge 1; FF-057).
  * Dateiende (EOF): Wie in C++ erhält die Variable den Wert einer leeren Eingabe (`0`, `0,0` bzw. `""`), und das Programm läuft weiter (FF-082).
  * Typ bei der Erstzuweisung durch eine Eingabe: Es wird per Backtracking geprüft, welcher Typ der Variable danach deterministisch zugewiesen wird. Ist das nicht möglich, ergibt eine Zahl-Eingabe („Eingabe einer Zahl“, `Synonyme.md`, Abschnitt 1) `double` und eine Wert-Eingabe („Eingabe eines Werts“) `str` (FF-057).
  * Ist der Typ bereits festgelegt und wird bei einer Zahlenabfrage ein Buchstabe oder Text eingegeben, wird er nach REQ-SYN-02 umgewandelt. Dabei gibt das Programm eine Warnung aus, die für den Benutzer wie ein Hinweis wirkt. Sie erscheint auf stdout und ist wie die übrigen Meldungen aufgebaut, mit dem Präfix `[HINWEIS]:` (FF-057, FF-082). Text: `[HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die Zahl <Wert> umgewandelt.` (FF-098)
  * Eine Eingabe wird nie als Platzhalter ausgewertet: Spitze oder eckige Klammern in einer Eingabe bleiben unverändert (sie werden automatisch escaped), da der Benutzer des Programms dessen Variablen nicht kennt (FF-101). Gibt der Benutzer bei `Anna fragt nach einem Namen: "Wie heißt du?"` den Text `<Paul>` ein, ist der Wert von `Anna` `<Paul>` (FF-112, FF-123): Die Länge ist 6, umgewandelt wird die Byte-Summe von `<Paul>`, `Anna` ist gleich dem Literal `"<<Paul>>"` (das eine wörtliche Klammer schreibt), in eine Datei wird `<Paul>` geschrieben, und die Ausgabe ist `<Paul>`. Bei einer Zahlenabfrage wird jedes Zeichen der Eingabe (auch die Klammern) nach REQ-SYN-02 umgewandelt (FF-112).
  * Platzhalter werden nur einmal ausgewertet, und zwar im String-Literal des Quelltexts; Werte aus Variablen und Eingaben werden nie erneut ausgewertet (FF-089, FF-123).

### Semantik von Dialogen, Schleifen & Zufall
* REQ-SEM-01 (Dialog-Interpolation & Berechnung):
  * Bei `A fragt B: "..."` und B `antwortet: "..."` werden beide Strings im Terminal ausgegeben. B darf auch antworten, ohne gefragt worden zu sein.
  * Platzhalter: Steht im String-Literal einer Ausgabe ein Variablenname oder eine Rechnung in spitzen oder eckigen Klammern (`<Flurina>`, `[Flurina]`, `<Gelgia durch Flurina>`, `<Gelgia + Flurina>`; Beispiele 13, 14, 41), wird zur Laufzeit der aktuelle Wert eingesetzt; eine Rechnung wird dabei dynamisch ausgeführt (FF-069, FF-089).
    * Beide Klammerarten sind erlaubt (FF-089).
    * Rechnungen dürfen mit Rechenzeichen (`+`, `-`, `*`, `/`) oder mit Wörtern (`plus`, `minus`, `mal`, `durch`) geschrieben werden (FF-089).
    * Platzhalter gelten bei jeder Ausgabe (String-Literale von `sagt:`, `gibt … aus`, `ruft`, `flüstert`, `fragt`, `antwortet:` und ihren Synonymen), im String-Literal einer Eingabeaufforderung (`fragt nach einer Zahl: "…"`, FF-112), beim Schreiben in Dateien (`notiert sich:`, `schreibt sich auf:`, `wird mit: … überschrieben` und ihre Synonyme) (FF-089, FF-101) und in allen Argumenten von Funktionsaufrufen (FF-113), allgemein in allen String-Literalen, auch in Zuweisungen (`Paul heißt "<Emma>".`) (FF-125). Ohne Anführungszeichen ist ein Platzhalter gleichbedeutend mit dem Variablennamen bzw. der Rechnung (REQ-SYN-01, FF-131). Die Verdopplung für wörtliche Klammern gilt damit in allen String-Literalen. Ein eingesetzter Wert wird nicht erneut ausgewertet (FF-089, FF-123). Beispiel mit `Flurina merkt sich: 'Flurina übernimmt einen Text, welcher "Anna" heißt. Anna sagt …'` und `Emma ist 22. Emma übergibt Flurina "<Emma>".` (FF-102, FF-113; ersetzt das Beispiel aus FF-089):
      * `Anna sagt ihren Wert.` gibt `22` aus.
      * `Anna sagt: "Ich heiße <Anna>.".` gibt `Ich heiße 22.` aus.
      * `Anna sagt: "Ich heiße Anna.".` gibt `Ich heiße Anna.` aus.
      * `Anna` erhält dabei den String `"22"`, da das Argument in Anführungszeichen steht (FF-125).
    * Wörtliche Klammern werden durch Verdoppeln geschrieben: `Anna sagt: "[[HINWEIS]] 3 << 5".` gibt `[HINWEIS] 3 < 5` aus (FF-101). Die Antwort nennt das Verdoppeln für `[`; es gilt für beide Klammerarten und für öffnende und schließende Klammern (`[[`, `]]`, `<<`, `>>`).
    * Unbekannter Name in Klammern: Steht in den Klammern ein Name, der keine bekannte Variable ist (auch innerhalb einer Rechnung), ist das ein Fehler zur Compile-Zeit (FF-101). Meldung: `[FEHLER]: Es wird eine nicht existierende Variable aufgerufen.` Datei (Hauptprogramm oder Bibliothek), Zeile und Spalte stehen nach NFR-03 vor dem Text; die bisherigen drei Fassungen mit „In der Zeile …“ (FF-101, FF-116) entfallen damit (FF-120).
    * Platzhalter im String-Literal einer Eingabeaufforderung werden ausgewertet: Bei `Anna fragt nach einer Zahl: "Wie alt ist <Paul>?"` wird der Wert von `Paul` ausgegeben; ist `Paul` nicht definiert, ist das ein Fehler (FF-112).
    * Eingaben des Benutzers werden nie als Platzhalter ausgewertet; Klammern darin werden automatisch escaped (REQ-SYN-18, FF-101, FF-112).
  * Text außerhalb dieser Klammern wird unverändert ausgegeben, auch eine Zahl, die einer erfragten Rechnung entspricht: Rechnungen werden nur ausgeführt, wenn sie in spitzen oder eckigen Klammern stehen (FF-101). Bei `Gelgia fragt nach einer Zahl. Flurina ist 20. Gelgia fragt Flurina: "Wie alt sind wir zusammen?". Flurina antwortet: "Wir sind zusammen 45.".` gibt das Programm bei der Eingabe 30 `Wir sind zusammen 45.` aus (FF-069, FF-101).
  * Die automatische Ersetzung aus den Antworten zu F-062 und FF-037 bleibt samt ihrer Warnung bestehen (FF-089, FF-112). Nach der vorigen Regel (FF-101) ändert sie den ausgegebenen Text nicht: Sind die Werte zur Compile-Zeit bekannt, ergibt sie denselben Text; sind sie unbekannt, wird der Text unverändert ausgegeben. Stehen die Werte erst zur Laufzeit fest, kann die Antwort nicht geprüft werden: Sie wird unverändert ausgegeben, ohne Warnung (FF-124). Enthält die Antwort einen Platzhalter, entfällt die automatische Ersetzung samt Warnung; der Platzhalter ersetzt sie (FF-124). Beschreibung: Erkennt der Compiler im Antwort-String eine Zahl, die exakt dem Ergebnis einer zuvor erfragten Rechenoperation zwischen A (Frager) und B (Gefragter) entspricht, ersetzt er das Zahl-Literal im AST durch den dynamischen Ausdruck (es gilt immer „Frager op Gefragter“):
    * Summe: `A + B`
    * Produkt: `A * B`
    * Differenz: `A - B`
    * Quotient: `A / B`
    * Gleitkommazahlen werden auf die ersten 70 signifikanten Stellen verglichen; nachstehende Nullen werden ignoriert.
    * Passt keine Zahl, wird die Antwort als statischer Text ausgegeben; es wird die Warnung `[WARNUNG]: Keine Zahl in der Antwort entspricht dem Ergebnis der erfragten Rechnung (<Ergebnis>).` ausgegeben (Datei, Zeile und Spalte nach NFR-03) (FF-112, FF-124, FF-130). Es gibt nur diese Fassung mit „Zahl“, da eine Rechnung immer eine Zahl ergibt (FF-130).
  * Welche Rechenoperation erfragt wurde, erkennt der Parser anhand der Fragewörter (`Synonyme.md`, Abschnitt 9; aus dem Vorschlag in FF-069 und aus `Synonyme.md` abgeleitet); wurden mehrere Rechenoperationen durchgeführt, wird die gemeinte per Backtracking ermittelt. Enthält eine Frage Fragewörter mehrerer Operationen (FF-089, FF-101):
    * Eine Rechnung in einem Platzhalter (`<Gelgia durch Flurina>`, Beispiel 14) gibt die Operation selbst an.
    * Sonst (z. B. bei `rechnet es aus`) haben Multiplikation und Division Vorrang vor Addition und Subtraktion. Kommen zwei gleichrangige Operationen vor, gilt die zuerst genannte.
    * Vergleiche (z. B. `älter`, `schwerer`, `größer`) werden dabei ignoriert, wenn die Frage ein Fragewort einer anderen Operation enthält: `Um welchen Faktor bin ich älter als du?` ergibt den Quotienten.
    * Enthält die Frage kein anderes Fragewort, bestimmt das Vergleichswort die Differenz: `Wie viel älter bin ich als du?` (Beispiele 12, 13) (FF-112).
    * `mehr` und `weniger` sind keine Vergleiche, sondern gewöhnliche Fragewörter der Differenz; sie werden nie ignoriert (FF-112).
  * Die Werte von A und B müssen zur Compile-Zeit nicht bekannt sein (sie dürfen aus Schleifen, Berechnungen, Eingaben usw. stammen); die Variablen selbst müssen zur Compile-Zeit bekannt sein.
  * Enthält der Antwort-Satz vorab `B rechnet es aus, und antwortet:`, wird das Ergebnis der erfragten Operation in B gespeichert: `B = A + B` bzw. `B = A * B` bzw. `B = A - B` bzw. `B = A / B` (je nach erfragter Operation); ein Platzhalter `<B>` gibt danach diesen Wert aus (Beispiel 13).
* REQ-SEM-02 (Schleifen-Semantik):
  * Schleifenform: Steht `solange` vor dem Schleifenkörper (`Solange Anna größer als 2 ist, "…"`, `Solange, bis Flurina 6 ist, "…"`), ist es eine while-Schleife. Steht `solange` nach dem Schleifenkörper bzw. der Aktion (`"…", solange Anna größer als 2 ist.`, Beispiele 8, 10, 43–45), ist es eine do-while-Schleife. Das Komma direkt nach `solange` ist optional.
  * Zählschleife (`solange, bis X N ist`): Bedingung `X <= N`; am Ende jedes Schleifendurchlaufs wird automatisch `X += 1` eingefügt (bei `double`: `X += 1,0`). N darf ein Literal oder ein Bezeichner sein.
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
    * Für Gleitkommazahlen (`double`): Zufallszahl im effektiven Bereich `[A+0,1, B-0,1]`.
    * Sind die Grenzen gemischt (eine Ganzzahl, eine Gleitkommazahl), gilt die Gleitkomma-Regel.
  * Compile-Fehler bei leerem effektiven Intervall:
    * Ganzzahlen: `B - A < 2` (d. h. `A+1 > B-1`).
    * Gleitkommazahlen: `B - A <= 0,2`.
  * Konstante Faltung (nur Ganzzahlen): Ist `B - A == 2`, so ist der einzige gültige Wert `A+1 = B-1`; der Compiler ersetzt den Ausdruck durch dieses konstante Literal (z. B. `zwischen 5 und 7` $\rightarrow$ `6`).
  * Bereichsabbildung für Ganzzahlen: `min_eff + (r_int mod (max_eff - min_eff + 1))`.
  * Gleitkommazahlen: Zuerst wird aus der Ganzzahl-Tabelle eine Ganzzahl im ganzzahligen Teil des Bereichs gewählt (bei `zwischen 5 und 10,1`, effektiv `[5,1, 10,0]`, eine Zahl von 5 bis 10) und zu `double` umgewandelt. Dann wird ein Bruchteil aus der Gleitkomma-Tabelle (Werte im Intervall `(0, 1)`) gewählt und addiert.
    * Ist die Summe aus Ganzzahl und Bruchteil kleiner als die Untergrenze (hier Ganzzahl 5 und ein Bruchteil unter 0,1), wird der Bruchteil angepasst: `(<Bruchteil> / 10) + <Bruchteil der Untergrenze>`; das Ergebnis wird zur Ganzzahl addiert. Untergrenze ist die effektive Untergrenze. Beispiel: Ganzzahl 5, Bruchteil 0,08 → `(0,08 / 10) + 0,1 = 0,108` → Zufallszahl `5,108` (FF-070, FF-090).
    * Liegt die Ganzzahl innerhalb des Bereichs (z. B. 8), bleibt der Bruchteil unverändert.
    * Obere Grenze: Liegt die Summe über der Obergrenze, gilt dieselbe Formel `(<Bruchteil> / 10) + <Bruchteil der Untergrenze>` (FF-090, FF-103). Ablauf:
      1. Die Formel wird auf den gewählten Bruchteil angewendet.
      2. Liegt die Summe noch immer über der Obergrenze, wird die Formel ein zweites Mal angewendet, und zwar auf das Ergebnis der ersten Anwendung (kein neuer Bruchteil aus der Tabelle).
      3. Liegt die Summe auch dann über der Obergrenze oder ist die Obergrenze eine ganze Zahl (z. B. `10,0`), wird eine neue Ganzzahl gewählt; der zuletzt berechnete Bruchteil wird beibehalten und zur neuen Ganzzahl addiert. Für diese Summe gelten wieder die Regeln dieses Abschnitts.
    * Beispiel aus der Antwort zu FF-103: `zwischen 5,8 und 10,2`, effektiv `[5,9, 10,1]`; Ganzzahl 10, Bruchteil 0,75.
      1. `(0,75 / 10) + 0,9 = 0,975` → `10,975` liegt über `10,1`.
      2. `(0,975 / 10) + 0,9 = 0,9975` → `10,9975` liegt über `10,1`.
      3. Neue Ganzzahl, z. B. 5: `5 + 0,9975 = 5,9975` liegt im Bereich (größer als `5,9`) → Zufallszahl `5,9975`.
      (In der Antwort stehen bei den Vergleichen die Zahlen `10,875` und `10,8875`; gemeint sind die zuvor berechneten Werte `10,975` und `10,9975`.)
  * `X sagt eine zufällige Zahl zwischen A und B` weist X die Zufallszahl zu und gibt sie aus.
  * Bei `wählt ein <Liste> aus` wird ein zufälliges Element im Indexbereich `[0, Länge - 1]` gewählt.
  * Master-Tabellen: `(Index, Sprung-Index, Wert)` in `Mastertabelle_Ganzzahl.txt` und `Mastertabelle_Gleitkommazahl.txt` (je 250 001 Einträge). Sie werden bei der Installation als Textdateien mitgeliefert; jeder Benutzer kann eine eigene Master-Tabelle verwenden.
  * Erzeugung des Werte-Arrays bei der Kompilierung:
    1. Der Kompiler wählt einen zeitabhängigen Startindex (vergleichbar mit `srand(time(NULL)); Startindex = rand() % 250001;` in C).
    2. Der Wert an diesem Index wird in eine 256-Bit-Zahl umgewandelt und an den Anfang des Werte-Arrays geschrieben.
    3. Der Kompiler springt zum angegebenen Sprung-Index und schreibt dessen Wert als nächsten Wert in das Array; dies wird wiederholt.
    4. Ist der Sprung-Index des aktuellen Index der ausgewählte Startindex (der Zyklus ist geschlossen), wird der aktuelle Index als neuer Seed verwendet und ein neuer Startindex gewählt.
    5. Ein Hilfsarray mit 250 001 Einträgen, mit `-1` initialisiert, merkt sich die besuchten Indizes, damit kein Index doppelt besucht wird. Am Ende müssen alle Indizes besucht worden sein; ein fehlender Index ist damit erkennbar.
    6. Das Hilfsarray wird nach der Kompilierung verworfen. Im erzeugten Programm wird nur das Werte-Array gespeichert, nicht die ganze Tabelle.
    Zu Schritt 4: Der aktuelle Index dient als neuer Seed (vergleichbar mit `srand(Index); Startindex = rand() % 250001;`); das wird wiederholt, bis ein noch nicht besuchter Index gefunden ist (FF-070).
  * Laufzeit: Jeder Programmstart desselben Kompilats verwendet dasselbe Werte-Array. Bei der ersten Zufallszahl leitet das erzeugte Programm den Index in das Array aus der Systemzeit ab, analog zu `srand(time(NULL))` in C (vergleichbar mit Schritt 1). Für jede weitere Zufallszahl im selben Programmlauf wird ein Zähler um 1 erhöht; der Eintrag mit dem Index 250 000 wird noch verwendet, danach springt der Zähler auf 0 (FF-070, FF-090). Index und Sprung-Index der Master-Tabellen werden im erzeugten Programm nicht gespeichert (FF-070).
  * Der erste Index hängt nur von der Systemzeit ab, nicht von einem gesetzten Seed (FF-090). Die Umgebungsvariable `DEUTSCH_ZUFALL_SEED` (F-063) entfällt ganz, auch für Tests und für den Startindex bei der Kompilierung (FF-103).
* REQ-SEM-04 (Nachgestellte Bedingung): `, wenn dies …` ist bei allen Ausgabeanweisungen zulässig; `dies` bezeichnet den Wert des Subjekts. In `X sagt …, wenn dies … ist solange, bis …` ist `solange, bis …` eine Schleife um die bedingte Ausgabe (mit Erhöhung am Ende jedes Durchlaufs), `wenn dies …` eine Bedingung vor der Ausgabe.
* REQ-SEM-05 (Verzweigungen):
  * Als einzeilige Aktion sind alle `single_loop_action`s erlaubt (insbesondere alle `io_statement`s) sowie `loop_control`.
  * `sonst` ist nur in Verbindung mit einer nachgestellten Bedingung (`…, sonst <Aktion>, falls <Bedingung>`) erlaubt; ein `sonst` ohne `falls` gibt es nicht.
  * `Falls` ist gleichwertig zu `Wenn` (weitere Synonyme: `Synonyme.md`, Abschnitt 6); `dann` nach der Bedingung ist optional.
* REQ-SEM-06 (Laufzeitfehler):
  * Bei einem Laufzeitfehler gibt das Programm nur einen Text aus, der die Art des Fehlers beschreibt, und endet mit dem Exit-Code `8` (Laufzeitfehler, NFR-04). Beispiel: `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` (Division durch 0, FF-082, FF-109).
  * Laufzeitfehler sind nur Fehler, die erst während der Ausführung entstehen (z. B. eine Division durch eine Variable, in die 0 eingegeben wurde). Steht ein Fehler bereits zur Compile-Zeit fest (z. B. eine Division durch das Literal 0), ist er ein Fehler des Kompilers (FF-098).
  * Ausnahme Dateifehler (Datei kann nicht angelegt werden, keine Rechte, ungültiges UTF-8 beim Lesen): Das Programm endet mit dem Exit-Code `3` (Dateifehler, NFR-04); die internen Fehlercodes liegen im Bereich 200–299 (FF-087, REQ-SYN-06). Texte: REQ-SYN-06 (FF-109).
  * Die internen Fehlercodes der übrigen Laufzeitfehler liegen im Bereich 700–799 (NFR-04).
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
    * Meldungen ohne Stelle im Quelltext (z. B. falsche Codierung oder fehlende Datei, REQ-FILE-04 bis REQ-FILE-07) enthalten nur den Dateinamen: `[FEHLER]: <Datei>: <Text>`.
    * Laufzeitfehler des erzeugten Programms (`[LAUFZEITFEHLER]:`, REQ-SEM-06) und der Hinweis bei Eingaben (REQ-SYN-18) sind keine Meldungen des Kompilers; für sie gilt dieses Format nicht.
  * Fehler werden auf stderr ausgegeben, Warnungen und Hinweise auf stdout.
  * Der Parser läuft vollständig durch und sammelt alle Fehler, Warnungen und Hinweise; erst danach werden sie ausgegeben. Liegen nur Warnungen und Hinweise vor, werden diese ausgegeben und die Kompilierung wird fortgesetzt. Einzige Ausnahme: ein nicht existierendes Hauptprogramm (REQ-FILE-07).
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
> Die Werte stehen zur Compile-Zeit fest; `45` entspricht der erfragten Summe und wird durch die automatische Ersetzung zu `Flurina + Gelgia` (REQ-SEM-01; die Ersetzung bleibt laut FF-089 bestehen). Ohne Ersetzung wäre die Ausgabe dieselbe.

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
print(f"Wir sind zusammen {Flurina + Gelgia}.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie alt sind wir zusammen?" << std::endl;
    std::cout << "Wir sind zusammen " << (Flurina + Gelgia) << "." << std::endl;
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
print(f"Du bist um {Gelgia - Flurina} Jahre/kilo/etc als du.")
```

```cpp
#include <iostream>

int main() {
    int Flurina = 20;
    int Gelgia = 25;
    std::cout << "Wie viel äter/schwerer/etc bin ich als du?" << std::endl;
    std::cout << "Du bist um " << (Gelgia - Flurina) << " Jahre/kilo/etc als du." << std::endl;
    return 0;
}
```

### Beispiel 13
> `rechnet es aus` speichert `Gelgia - Flurina` (Fragewort `älter`, `Synonyme.md`, Abschnitt 9) in `Flurina`; der Platzhalter `<Flurina>` gibt diesen Wert aus (REQ-SEM-01). Vergleichswörter werden nur ignoriert, wenn die Frage ein Fragewort einer anderen Operation enthält; hier ist `älter` das einzige Fragewort und bestimmt die Differenz (FF-112).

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
> `<Gelgia durch Flurina>` wird zur Laufzeit berechnet (REQ-SEM-01); `1,25` wird mit Dezimalkomma ausgegeben (REQ-SYN-18). Bei Division durch 0 endet das Programm mit dem Exit-Code `8` und der Meldung `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` auf stderr (REQ-SEM-06, FF-082, FF-109). Die Frage enthält die Fragewörter `Faktor` (Quotient) und `älter` (Vergleich); ausgeführt wird die angegebene Operation, hier die Rechnung im Platzhalter (FF-089, FF-101). Ohne Rechnung im Platzhalter (z. B. mit `rechnet es aus`) gälte ebenfalls der Quotient, da Division Vorrang hat und Vergleiche ignoriert werden (REQ-SEM-01, FF-101).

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
> Ohne `zusammen` angepasst (FF-056); `multipliziert Flurina und Gelgia` ist gültig (FF-081). **Anpassung durch dich nötig:** `berechnet das Produkt Flurina und Gelgia` (ohne `von`) ist laut Antwort zu FF-081 ungültig; gültig ist `berechnet das Produkt von Flurina und Gelgia`.

```text
Flurina ist 20.
Gelgia ist 25.
Emma berechnet das Produkt/multipliziert Flurina und Gelgia, und sagt das Ergebnis.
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
> Wie Beispiel 15 (FF-081). **Anpassung durch dich nötig:** `berechnet das Produkt` ohne `von` (siehe Beispiel 15) und `Gelgias` → `Gelgia` (Tippfehler, laut Antwort zu FF-081 zu korrigieren).

```text
Flurina ist 20.
Gelgia ist 25.
Emma berechnet das Produkt/multipliziert Flurina und Gelgias. Emma sagt ihren Wert/Größe/Alter/etc.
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
> Die Eingabe ist die erste Zuweisung, und `Flurina` wird danach kein Typ zugewiesen: Typ `double` (REQ-SYN-18, FF-057). Es wird genau eine Zeile gelesen; leere Eingabe und Dateiende (EOF) ergeben `0,0` (FF-082), ein Text wird mit einem Hinweis (`[HINWEIS]:`, FF-082) in die UTF-8-Byte-Summe umgewandelt (REQ-SYN-02). Text des Hinweises: `[HINWEIS]: Die Eingabe "<Eingabe>" ist keine Zahl und wird in die Zahl <Wert> umgewandelt.` (FF-098); `<Wert>` ist eine Gleitkommazahl und wird mit Dezimalkomma ausgegeben (REQ-SYN-18).

```text
Flurina fragt nach einer Zahl/einem Alter/einem Gewicht/etc.
```

```python
try:
    Eingabe: str = input()
except EOFError:
    Eingabe = "" # Dateiende wie leere Eingabe (FF-082)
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
    std::getline(std::cin, Eingabe); // bei Dateiende bleibt Eingabe leer (FF-082)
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
> Wert-Eingabe ohne spätere Typzuweisung: Typ `str` (REQ-SYN-18, FF-057). Es wird genau eine Zeile gelesen; leere Eingabe und Dateiende (EOF) ergeben `""`, einen String aus dem NUL-Zeichen (Länge 1) (FF-057, FF-082).

```text
Flurina fragt nach einer Eingabe/einem Namen/etc.
```

```python
try:
    Flurina: str = input()
except EOFError:
    Flurina = "" # Dateiende wie leere Eingabe (FF-082)
if Flurina == "":
    Flurina = "\0"
```

```cpp
#include <iostream>
#include <string>

int main() {
    std::string Flurina;
    std::getline(std::cin, Flurina);
    if (Flurina.empty()) {
        Flurina = std::string(1, '\0');
    }
    return 0;
}
```

### Beispiel 19
> Wie Beispiel 18; die Eingabeaufforderung endet ohne Zeilenumbruch (REQ-SYN-18). Bei Dateiende bleibt `Flurina` in C++ leer und wird wie eine leere Eingabe behandelt (FF-082).

```text
Flurina fragt nach einer Eingabe/einem Namen/etc: "Kannst du mir bitte etwas sagen?".
```

```python
try:
    Flurina: str = input("Kannst du mir bitte etwas sagen?")
except EOFError:
    Flurina = "" # Dateiende wie leere Eingabe (FF-082)
if Flurina == "":
    Flurina = "\0"
```

```cpp
#include <iostream>
#include <string>

int main() {
    std::string Flurina;
    std::cout << "Kannst du mir bitte etwas sagen?";
    std::getline(std::cin, Flurina);
    if (Flurina.empty()) {
        Flurina = std::string(1, '\0');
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
> Unbenannte Parameter heißen `A`, `B`, … (REQ-SYN-07). Der Zeilenumbruch zwischen `merkt sich folgende Schritte:` und dem öffnenden `'` ist erlaubt, da er direkt vor einem Anführungszeichen steht (REQ-LEX-02a, FF-094); das gilt auch für die Beispiele 22–25.

```text
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen.
Flurina zählt diese zwei Zahlen zusammen.
Flurina gibt das Ergebnis zurück.'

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
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina zählt diese zwei Zahlen zusammen.
Flurina gibt das Ergebnis zurück.'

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
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina gibt das Produkt zurück.'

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
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina gibt das Produkt zurück.'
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
Flurina merkt sich folgende Schritte:
'Flurina nimmt zwei Zahlen, wobei die erste Zahl "Emma" und die zweite Zahl "Gelgia" heißen.
Flurina gibt das Produkt zurück.'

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
> Dateinamen ohne Pfad stehen ohne Anführungszeichen (REQ-LEX-05, FF-047). Existiert `Emma.txt` nicht, wird die Datei angelegt (FF-109). Bei Dateifehlern zur Laufzeit endet das Programm mit dem Exit-Code `3` (REQ-SEM-06, FF-087); die Meldung beginnt mit `[LAUFZEITFEHLER]:` und erscheint auf stderr (FF-071, FF-109), im Python-Äquivalent daher `file=sys.stderr`. Texte: REQ-SYN-06. Fehlt die Datei beim Lesen, wird sie nicht angelegt; das Programm endet mit `[LAUFZEITFEHLER]: Die Datei Emma.txt ist nicht vorhanden.` (FF-121).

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
> Typ der Liste: `list<double>` (REQ-SYN-01). `8` wird beim Hinzufügen mit Warnung (beim Kompilieren) zu `8,0` konvertiert (FF-064). Ist `55` nicht in der Liste, gibt das Programm zur Laufzeit eine Warnung aus (REQ-SYN-13); ihr Text ist nicht festgelegt.

```text
Lisa übergibt Flurina eine Liste, auf dieser stehen die Zahlen 1, 2, 3, 55, 55,8 und 4.
Flurina zeigt Emma diese Liste.
Emma löscht die letzte Zahl der Liste.
Flurina fügt der Liste 8 hinzu.
Flurina nimmt aus sich die Zahl 55 heraus.
```

```python
Lisa: list = [1.0, 2.0, 3.0, 55.0, 55.8, 4.0]
Flurina: list = Lisa.copy()
Emma: list = Flurina
Emma.pop()
Flurina.append(8.0)
if 55 in Flurina:
    Flurina.remove(55)
else:
    print("[WARNUNG]: <Text der Warnung>") # Text nicht festgelegt
```

```cpp
#include <iostream>
#include <vector>
#include <algorithm>

int main() {
    std::vector<double> Lisa = {1.0, 2.0, 3.0, 55.0, 55.8, 4.0};
    std::vector<double> Flurina = Lisa;
    std::vector<double>& Emma = Flurina;
    
    Emma.pop_back();
    Flurina.push_back(8.0);
    
    auto it = std::find(Flurina.begin(), Flurina.end(), 55);
    if (it != Flurina.end()) {
        Flurina.erase(it);
    }
    else {
        std::cout << "[WARNUNG]: <Text der Warnung>" << std::endl; // Text nicht festgelegt
    }
    return 0;
}
```

### Beispiel 28
> `'a'` ist ein String; in einem Array aus Buchstaben wird sein erstes Zeichen gespeichert (REQ-LEX-03, FF-058). Auch bei genau einem Zeichen gibt der Kompiler eine Warnung aus, hier also zwei Warnungen (für `'a'` und `'b'`) (FF-083). Nicht beschriebene Felder enthalten `''` (REQ-SYN-12).

```text
Ein Spielbrett besteht aus 3 * 3 Feldern, wo Buchstaben hinengeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird 'a' hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird 'b' hineingeschrieben.
```

```c
int main() {
    char Spielbrett[3][3] = {};
    Spielbrett[0][0] = 'a';
    Spielbrett[1][2] = 'b';
    return 0;
}
```

Hier wurde Python nicht ausgearbeitet, weil ein solches Feld nicht in der Größe verändert werden kann, und man in Python es in der Standard Ausführung über Listen die Größe mit `.append()` verändern kann.

### Beispiel 29
> Nicht beschriebene Felder enthalten `0` (REQ-SYN-12).

```text
Ein Spielbrett besteht aus 5 * 9 Feldern, wo Zahlen hinengeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird 2 hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird 25 hineingeschrieben.
```

```cpp
int main() {
    int Spielbrett[5][9] = {};
    Spielbrett[0][0] = 2;
    Spielbrett[1][2] = 25;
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
> Effektiver Bereich `[5,1, 99,9]` (REQ-SEM-03); Typ `double`, Ausgabe mit Dezimalkomma (REQ-SYN-18).

```text
Anna sagt eine zufällige Zahl zwischen 5,0 und 100,0.
```

```python
import random

Anna: float = random.uniform(5.1, 99.9)
print(str(Anna).replace(".", ","))
```

```cpp
#include <iostream>
#include <random>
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
    std::uniform_real_distribution<double> dis(5.1, 99.9);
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
> `die zwei` bezieht sich auf `Anna` und `Paula` aus der Bedingung desselben Satzes (REQ-LEX-09, FF-061). Der Text wird einmal ausgegeben (FF-085), wie in den Äquivalenten; `sagen` ist die Pluralform von `sagt`. Text-Ausgaben stehen mit Doppelpunkt vor dem Anführungszeichen (FF-102).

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
> Nicht beschriebene Felder enthalten `""`, einen String aus dem NUL-Zeichen mit der Länge 1 (REQ-SYN-01, REQ-SYN-12, FF-057).

```text
Ein Spielbrett besteht aus 3 * 3 Feldern, wo Zeichenketten/Strings/Text hinengeschrieben werden können.
Im ersten Feld in der ersten Zeile vom Spielbrett wird "Apfel" hineingeschrieben.
Im dritten Feld in der zweiten Zeile vom Spielbrett wird "Birne" hineingeschrieben.
```

```cpp
#include <string>

int main() {
    std::string Spielbrett[3][3];
    for (auto& Zeile : Spielbrett) {
        for (auto& Feld : Zeile) {
            Feld = std::string(1, '\0');
        }
    }
    Spielbrett[0][0] = "Apfel";
    Spielbrett[1][2] = "Birne";
    return 0;
}
```

### Beispiel 41
> Speichern von `1,25` in `Flurina` (`int`): Rundung zur geraden Zahl ergibt `1`, mit Warnung beim Kompilieren (REQ-SYN-02); `<Flurina>` gibt `1` aus. Die Frage in den Äquivalenten ist an den Text angepasst. `berechnet den Quotienten zwischen Gelgia und Flurina aus` ist gültig (FF-081). Bei Division durch 0: Exit-Code `8`, Meldung `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` auf stderr (REQ-SEM-06, FF-082, FF-109).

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
> `zusamemn` ist korrigiert (FF-056). `25 / 25 = 1,0` wird in `Flurina` (`int`) gespeichert (REQ-SYN-02). Bei Division durch 0: Exit-Code `8`, Meldung `[LAUFZEITFEHLER]: Du hast versucht durch 0 zu teilen` auf stderr (REQ-SEM-06, FF-082, FF-109). **Anpassung durch dich nötig:** Laut Antwort zu FF-081 ist `zusammen` bei `addiert` verboten (auch in Funktionskörpern, FF-097); gültig wären z. B. `Flurina addiert Emma und Flurina, und dividiert …` oder `Flurina rechnet Emma und Flurina zusammen, und dividiert …`.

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
