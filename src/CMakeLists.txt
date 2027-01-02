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
#   module       → lexer, ast, diagnose
#   zahlen       → (Zahl.cpp und Rechnung.cpp der Laufzeit, für die Konstantenfaltung)
#   semantik     → module, lexer, ast, diagnose, zahlen
#   codegen      → semantik, diagnose, zahlen
#   treiber      → alle obigen
#
# Es wird keine fremde Bibliothek eingebunden (NFR-01, „Lizenz“): Zwischencode,
# Maschinencode für x86-64 und Linker sind Teil der Komponente codegen.
#
# Alle *.cpp eines Komponentenordners gehören automatisch zur Komponente.
#
# Öffentliche Header:  include/deutsch/<name>/
# Interne Header:      src/<name>/  (nur innerhalb der Komponente sichtbar)
# ==============================================================================

# deutsch_komponente(<name> [QUELLEN <weitere dateien...>] [ABHAENGIGKEITEN <komponenten...>])
function(deutsch_komponente name)
    cmake_parse_arguments(ARG "" "" "QUELLEN;ABHAENGIGKEITEN" ${ARGN})

    set(ziel deutsch_${name})
    file(GLOB dateien CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${name}/*.cpp)
    add_library(${ziel} STATIC ${dateien} ${ARG_QUELLEN})
    add_library(deutsch::${name} ALIAS ${ziel})

    target_include_directories(${ziel}
        PUBLIC  ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/runtime/include
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/${name})

    target_compile_features(${ziel} PUBLIC cxx_std_20)

    foreach(abh IN LISTS ARG_ABHAENGIGKEITEN)
        target_link_libraries(${ziel} PUBLIC deutsch_${abh})
    endforeach()

    target_link_libraries(${ziel} PRIVATE deutsch_warnungen deutsch_sanitizer)
endfunction()

# deutsch_einbetten(<eingabe> <ausgabe.cpp> <namensraum> <funktion> [<abhängigkeit>])
function(deutsch_einbetten eingabe ausgabe namensraum funktion)
    add_custom_command(
        OUTPUT ${ausgabe}
        COMMAND ${CMAKE_COMMAND} -DEINGABE=${eingabe} -DAUSGABE=${ausgabe} -DNAMENSRAUM=${namensraum}
                -DNAME=${funktion} -P ${PROJECT_SOURCE_DIR}/cmake/Einbetten.cmake
        DEPENDS ${eingabe} ${ARGN} ${PROJECT_SOURCE_DIR}/cmake/Einbetten.cmake
        VERBATIM)
endfunction()

# Rechenregeln der Laufzeit, für den Kompiler mit normalen Schaltern gebaut.
add_library(deutsch_zahlen STATIC
    ${PROJECT_SOURCE_DIR}/runtime/src/Zahl.cpp
    ${PROJECT_SOURCE_DIR}/runtime/src/Rechnung.cpp)
target_include_directories(deutsch_zahlen PUBLIC ${PROJECT_SOURCE_DIR}/runtime/include)
target_compile_features(deutsch_zahlen PUBLIC cxx_std_20)
target_link_libraries(deutsch_zahlen PRIVATE deutsch_warnungen deutsch_sanitizer)

deutsch_komponente(quelle)
deutsch_komponente(diagnose ABHAENGIGKEITEN quelle)
deutsch_komponente(vorpruefung ABHAENGIGKEITEN quelle diagnose)
deutsch_komponente(lexer ABHAENGIGKEITEN quelle diagnose)
deutsch_komponente(ast ABHAENGIGKEITEN quelle)
deutsch_komponente(parser ABHAENGIGKEITEN lexer ast diagnose)
deutsch_komponente(module ABHAENGIGKEITEN lexer ast diagnose)

# Blacklist.txt wird eingebettet: deutsch::semantik::eingebetteteBlacklist().
deutsch_einbetten(${PROJECT_SOURCE_DIR}/Blacklist.txt ${CMAKE_CURRENT_BINARY_DIR}/Blacklist.cpp
    deutsch::semantik eingebetteteBlacklist)
deutsch_komponente(semantik
    QUELLEN ${CMAKE_CURRENT_BINARY_DIR}/Blacklist.cpp
    ABHAENGIGKEITEN module lexer ast diagnose zahlen)

# Die Laufzeitbibliothek wird eingebettet: deutsch::codegen::eingebetteteLaufzeit().
deutsch_einbetten(${PROJECT_BINARY_DIR}/lib/libdeutsch_laufzeit.a ${CMAKE_CURRENT_BINARY_DIR}/Laufzeit.cpp
    deutsch::codegen eingebetteteLaufzeit deutsch_laufzeit)
deutsch_komponente(codegen
    QUELLEN ${CMAKE_CURRENT_BINARY_DIR}/Laufzeit.cpp
    ABHAENGIGKEITEN semantik diagnose zahlen)

deutsch_komponente(treiber
    ABHAENGIGKEITEN quelle diagnose vorpruefung lexer ast parser module semantik codegen)
target_compile_definitions(deutsch_treiber PRIVATE
    DEUTSCH_VERSION="${PROJECT_VERSION}"
    DEUTSCH_QUELLORDNER="${PROJECT_SOURCE_DIR}")

# Sammelziel für Programm und Tests: bindet alle Komponenten ein.
add_library(deutsch_kern INTERFACE)
add_library(deutsch::kern ALIAS deutsch_kern)
target_link_libraries(deutsch_kern INTERFACE deutsch_treiber)
