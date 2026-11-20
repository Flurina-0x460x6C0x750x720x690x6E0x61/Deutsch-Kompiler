# ==============================================================================
# Testkonfiguration
#
# Struktur:
#   tests/support/      eigenes, abhängigkeitsfreies Mini-Testframework
#                       (TestRahmen.hpp – Begründung dort)
#   tests/unit/<komp>/  Unit-Tests je Kompiler-Komponente
#   tests/integration/  End-to-End-Tests mit den Beispielen der Spezifikation
#
# Stand: Die Testdateien enthalten bisher nur die geplanten Testfälle als
# Kommentare. Sie werden registriert, sobald die jeweilige Komponente und das
# Testframework implementiert sind, z. B.:
#
#   deutsch_unittest(LexerTest
#       QUELLEN unit/lexer/LexerTest.cpp
#       KOMPONENTEN lexer)
#
# Die gemeinsame Hauptfunktion aller Testprogramme ist als
# support/TestHauptprogramm.cpp geplant (siehe support/TestRahmen.hpp) und wird
# dann von deutsch_unittest automatisch zu jedem Test hinzugefügt.
#
# Jeder Unit-Test wird ein eigenes Programm; ein Exit-Code ungleich 0
# bedeutet „fehlgeschlagen“ (CTest-Konvention). Labels erlauben gezielte
# Läufe, z. B. `ctest -L lexer`.
# ==============================================================================

# deutsch_unittest(<name> QUELLEN <dateien...> KOMPONENTEN <komponenten...>)
function(deutsch_unittest name)
    cmake_parse_arguments(ARG "" "" "QUELLEN;KOMPONENTEN" ${ARGN})

    add_executable(${name} ${ARG_QUELLEN})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/support)
    foreach(komp IN LISTS ARG_KOMPONENTEN)
        target_link_libraries(${name} PRIVATE deutsch_${komp})
    endforeach()
    target_link_libraries(${name} PRIVATE deutsch_warnungen deutsch_sanitizer)

    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES LABELS "unit;${ARG_KOMPONENTEN}")
endfunction()

# Geplante Unit-Tests (Registrierung folgt mit der Implementierung):
#   unit/quelle/Utf8Test.cpp                     → quelle
#   unit/vorpruefung/DateipruefungTest.cpp       → vorpruefung
#   unit/diagnose/DiagnoseSammlerTest.cpp        → diagnose
#   unit/lexer/LexerTest.cpp                     → lexer
#   unit/parser/ParserTest.cpp                   → parser
#   unit/module/AbhaengigkeitsgraphTest.cpp      → module
#   unit/semantik/TyppruefungTest.cpp            → semantik
#   unit/semantik/KonstantenfaltungTest.cpp      → semantik
#   unit/semantik/DialogAnalyseTest.cpp          → semantik
#   unit/codegen/LlvmIrGeneratorTest.cpp         → codegen
#   unit/treiber/KommandozeileTest.cpp           → treiber

add_subdirectory(integration)
