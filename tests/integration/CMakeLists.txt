# ==============================================================================
# Integrationstests (End-to-End), Aufbau der Testfälle: README.md
#
# Jede Datei beispiele/<Name>.deu und jeder Ordner beispiele/<Name>/ ist ein
# eigener CTest-Eintrag "integration.<Name>".
# ==============================================================================

add_executable(Testlauf Testlauf.cpp)
target_compile_features(Testlauf PRIVATE cxx_std_20)
target_link_libraries(Testlauf PRIVATE deutsch_warnungen deutsch_sanitizer)

file(GLOB eintraege CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/beispiele/*)
foreach(eintrag IN LISTS eintraege)
    if(IS_DIRECTORY ${eintrag})
        get_filename_component(name ${eintrag} NAME)
    elseif(eintrag MATCHES "\\.deu$")
        get_filename_component(name ${eintrag} NAME_WLE)
    else()
        continue()
    endif()
    add_test(NAME integration.${name}
        COMMAND Testlauf $<TARGET_FILE:deutsch>
            ${PROJECT_SOURCE_DIR}/include/deutsch/diagnose/Fehlermeldungen.hpp
            ${CMAKE_CURRENT_SOURCE_DIR}/beispiele/${name}
            ${CMAKE_CURRENT_BINARY_DIR}/lauf/${name})
    set_tests_properties(integration.${name} PROPERTIES LABELS integration TIMEOUT 150)
endforeach()

add_test(NAME Meldungskatalog
    COMMAND ${CMAKE_COMMAND} -DQUELLORDNER=${PROJECT_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/PruefeMeldungen.cmake)
set_tests_properties(Meldungskatalog PROPERTIES LABELS "unit;diagnose")
