# ==============================================================================
# Kommandozeilenprogramm `deutsch`
#
# Wird nur mit -DDEUTSCH_TREIBER_BAUEN=ON gebaut. In der Planungsphase enthält
# main.cpp noch keine Funktion `main`, ein Linken wäre daher nicht möglich.
# Sobald main.cpp implementiert ist, kann die Option standardmäßig auf ON
# gesetzt werden.
# ==============================================================================

add_executable(deutsch main.cpp)
target_link_libraries(deutsch PRIVATE deutsch::kern deutsch_warnungen deutsch_sanitizer)

# Der Kompiler muss zur Laufzeit wissen, wo die Laufzeitbibliothek liegt
# (siehe src/codegen/Werkzeugkette.cpp). Geplant: Pfad als Compile-Definition
# übergeben und bei Installation relativ zum Programm auflösen.

include(GNUInstallDirs)
install(TARGETS deutsch RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
