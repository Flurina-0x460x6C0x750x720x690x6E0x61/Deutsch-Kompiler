/**
 * @file Werkzeugkette.cpp
 * @brief Komponente: codegen – Implementierung des clang-Aufrufs.
 */

// ---------------------------------------------------------------------------
// Algorithmen / Ablauf
// ---------------------------------------------------------------------------
//
// 1. clang finden (in dieser Reihenfolge):
//      a) Umgebungsvariable DEUTSCH_CLANG,
//      b) „clang“ im PATH,
//      c) versionierte Namen „clang-18“, „clang-17“, … bis zur
//         Mindestversion (F-071, vorläufig 15).
//    Die Version wird einmal per „clang --version“ geprüft; zu alt →
//    Fehler mit Hinweis auf die Mindestversion.
// 2. Temporäre Dateien anlegen: eindeutiges Verzeichnis unter dem
//    temporären Systemverzeichnis (std::filesystem::temp_directory_path);
//    darin „programm.ll“. Name nicht vorhersagbar (Sicherheit bei
//    gemeinsam genutzten /tmp-Verzeichnissen).
// 3. IR-Text schreiben (binär, ohne Zeilenende-Umwandlung).
// 4. clang aufrufen mit: Zieltripel (nur wenn ≠ Host), Optimierungsstufe,
//    Eingabedatei, Laufzeitbibliothek, Ausgabename und – unter Linux – den
//    Systembibliotheken, die die Laufzeit benötigt (libstdc++ bzw. statisch
//    gelinkt, siehe F-071), sowie libm.
//    Der Prozess wird OHNE Shell gestartet (Argumentliste, kein
//    zusammengesetzter Befehlsstring), damit Dateinamen mit Leerzeichen
//    oder Sonderzeichen keine Probleme/Sicherheitslücken verursachen.
//    POSIX: posix_spawn bzw. fork/exec; Windows: CreateProcessW mit
//    korrekt gequoteter Kommandozeile.
// 5. stdout/stderr von clang einsammeln. Bei Exit-Code ≠ 0: Diagnose
//    „Erzeugung der Binärdatei fehlgeschlagen“ + Werkzeugausgabe als
//    Anhang. Da der IR-Text vom eigenen Generator stammt, ist das fast
//    immer ein interner Fehler; Hinweis auf Fehlerbericht ausgeben.
// 6. Temporäres Verzeichnis löschen (außer „Zwischendateien behalten“).
//
// ---------------------------------------------------------------------------
// Randfälle und Fehlerbedingungen
// ---------------------------------------------------------------------------
//
//   - clang nicht gefunden: klare Meldung mit Installationshinweis
//     (Paketname) und Verweis auf DEUTSCH_CLANG.
//   - Laufzeitbibliothek nicht gefunden: eigener Fehler (häufig bei
//     falscher Installation).
//   - Ausgabedatei nicht schreibbar / Verzeichnis existiert nicht.
//   - Ausgabename kollidiert mit einer Eingabedatei (z. B. Hauptprogramm
//     ohne Endung, F-008): Abbruch statt Überschreiben des Quelltexts.
//   - Cross-Kompilierung nach Windows unter Linux: benötigt
//     Windows-Laufzeit, Import-Bibliotheken und einen COFF-fähigen Linker
//     (lld-link). Bis F-071 geklärt ist, wird nur das Host-Ziel
//     unterstützt; andere Ziele → Fehler „nicht unterstützt“.
//   - Abbruch durch Signal (Ctrl+C): temporäre Dateien trotzdem
//     aufräumen (RAII-Wächter für das Verzeichnis).
//
// ---------------------------------------------------------------------------
// Abhängigkeiten von offenen Fragen
// ---------------------------------------------------------------------------
//
//   F-001, F-007, F-071.
