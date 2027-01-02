# ==============================================================================
# Testkonfiguration
#
# Struktur:
#   tests/support/      eigenes, abhängigkeitsfreies Mini-Testframework (TestRahmen.hpp)
#   tests/unit/<komp>/  Unit-Tests je Komponente; jede Datei *Test.cpp wird
#                       automatisch ein eigenes Testprogramm
#   tests/integration/  End-to-End-Tests mit den Beispielen der Spezifikation
#
# Ein Exit-Code ungleich 0 bedeutet „fehlgeschlagen“ (CTest-Konvention). Labels
# erlauben gezielte Läufe, z. B. `ctest -L lexer`.
# ==============================================================================

add_library(deutsch_testrahmen STATIC support/TestHauptprogramm.cpp)
target_include_directories(deutsch_testrahmen PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/support)
target_compile_features(deutsch_testrahmen PUBLIC cxx_std_20)
target_link_libraries(deutsch_testrahmen PRIVATE deutsch_warnungen deutsch_sanitizer)

# deutsch_unittests(<ordner> <bibliotheken...>) registriert unit/<ordner>/*Test.cpp.
function(deutsch_unittests ordner)
    file(GLOB dateien CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/unit/${ordner}/*Test.cpp)
    foreach(datei IN LISTS dateien)
        get_filename_component(name ${datei} NAME_WE)
        add_executable(${name} ${datei})
        target_include_directories(${name} PRIVATE
            ${PROJECT_SOURCE_DIR}/src/${ordner} ${PROJECT_SOURCE_DIR}/runtime/src)
        target_link_libraries(${name} PRIVATE deutsch_testrahmen ${ARGN} deutsch_sanitizer)
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES LABELS "unit;${ordner}" TIMEOUT 900)
    endforeach()
endfunction()

deutsch_unittests(quelle deutsch_quelle)
deutsch_unittests(diagnose deutsch_diagnose)
deutsch_unittests(vorpruefung deutsch_vorpruefung)
deutsch_unittests(lexer deutsch_lexer)
deutsch_unittests(parser deutsch_parser)
deutsch_unittests(module deutsch_module deutsch_parser)
deutsch_unittests(semantik deutsch_semantik deutsch_parser)
deutsch_unittests(codegen deutsch_codegen deutsch_parser)
deutsch_unittests(treiber deutsch_treiber)
deutsch_unittests(zahlen deutsch_zahlen)
deutsch_unittests(laufzeit deutsch_laufzeittest)

add_subdirectory(integration)
