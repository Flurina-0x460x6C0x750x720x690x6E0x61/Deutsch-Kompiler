# ==============================================================================
# Kompiler-Komponenten
#
# Jede Komponente ist eine eigene statische Bibliothek `deutsch_<name>`.
# Die Abhängigkeiten bilden die Schichten der Architektur ab und verhindern,
# dass z. B. der Lexer versehentlich die Semantik verwendet:
#
#   quelle
#   diagnose     → quelle
#   vorpruefung  → quelle, diagnose
#   lexer        → quelle, diagnose
#   ast          → quelle
#   parser       → lexer, ast, diagnose
#   module       → ast, diagnose
#   semantik     → ast, diagnose
#   codegen      → semantik, ast, diagnose
#   treiber      → alle obigen
#
# Es wird keine fremde Bibliothek eingebunden (NFR-01, „Lizenz“): Zwischencode,
# Maschinencode für x86-64 und Linker sind Teil der Komponente codegen.
#
# Öffentliche Header:  include/deutsch/<name>/
# Interne Header:      src/<name>/  (nur innerhalb der Komponente sichtbar)
# ==============================================================================

# deutsch_komponente(<name> QUELLEN <dateien...> [ABHAENGIGKEITEN <komponenten...>])
function(deutsch_komponente name)
    cmake_parse_arguments(ARG "" "" "QUELLEN;ABHAENGIGKEITEN" ${ARGN})

    set(ziel deutsch_${name})
    add_library(${ziel} STATIC ${ARG_QUELLEN})
    add_library(deutsch::${name} ALIAS ${ziel})

    target_include_directories(${ziel}
        PUBLIC  ${PROJECT_SOURCE_DIR}/include
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/${name})

    target_compile_features(${ziel} PUBLIC cxx_std_20)

    foreach(abh IN LISTS ARG_ABHAENGIGKEITEN)
        target_link_libraries(${ziel} PUBLIC deutsch_${abh})
    endforeach()

    target_link_libraries(${ziel} PRIVATE deutsch_warnungen deutsch_sanitizer)
endfunction()

deutsch_komponente(quelle
    QUELLEN
        quelle/Quelldatei.cpp
        quelle/Utf8.cpp)

deutsch_komponente(diagnose
    QUELLEN
        diagnose/Diagnose.cpp
        diagnose/DiagnoseSammler.cpp
        diagnose/Meldungskatalog.cpp
    ABHAENGIGKEITEN quelle)

deutsch_komponente(vorpruefung
    QUELLEN
        vorpruefung/Dateipruefung.cpp
    ABHAENGIGKEITEN quelle diagnose)

deutsch_komponente(lexer
    QUELLEN
        lexer/Token.cpp
        lexer/Wortschatz.cpp
        lexer/Lexer.cpp
    ABHAENGIGKEITEN quelle diagnose)

deutsch_komponente(ast
    QUELLEN
        ast/Ast.cpp
        ast/AstAusgabe.cpp
    ABHAENGIGKEITEN quelle)

deutsch_komponente(parser
    QUELLEN
        parser/Parser.cpp
        parser/Phrasenabgleich.cpp
    ABHAENGIGKEITEN lexer ast diagnose)

deutsch_komponente(module
    QUELLEN
        module/Modulaufloesung.cpp
        module/Abhaengigkeitsgraph.cpp
    ABHAENGIGKEITEN ast diagnose)

deutsch_komponente(semantik
    QUELLEN
        semantik/Typ.cpp
        semantik/Symboltabelle.cpp
        semantik/SemantischeAnalyse.cpp
        semantik/Pronomenaufloesung.cpp
        semantik/Namensaufloesung.cpp
        semantik/Typpruefung.cpp
        semantik/Konstantenfaltung.cpp
        semantik/DialogAnalyse.cpp
        semantik/Referenzanalyse.cpp
    ABHAENGIGKEITEN ast diagnose)

deutsch_komponente(codegen
    QUELLEN
        codegen/ZwischencodeGenerator.cpp
        codegen/Zwischencode.cpp
        codegen/Namensmangling.cpp
        codegen/LaufzeitSchnittstelle.cpp
        codegen/X86Codegenerator.cpp
        codegen/ElfLinker.cpp
        codegen/Werkzeugkette.cpp
    ABHAENGIGKEITEN semantik ast diagnose)

deutsch_komponente(treiber
    QUELLEN
        treiber/Kommandozeile.cpp
        treiber/Treiber.cpp
    ABHAENGIGKEITEN quelle diagnose vorpruefung lexer ast parser module semantik codegen)

# Sammelziel für Programm und Tests: bindet alle Komponenten ein.
add_library(deutsch_kern INTERFACE)
add_library(deutsch::kern ALIAS deutsch_kern)
target_link_libraries(deutsch_kern INTERFACE deutsch_treiber)
