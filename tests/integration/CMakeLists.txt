# ==============================================================================
# Integrationstests (End-to-End)
#
# Geplanter Ablauf je Testfall (Details in tests/integration/README.md):
#   1. `deutsch beispiele/<Name>.deu` kompilieren (Ziel `deutsch` erforderlich,
#      d. h. DEUTSCH_TREIBER_BAUEN=ON).
#   2. Die erzeugte Binärdatei mit optionaler Eingabe <Name>.eingabe starten.
#   3. stdout mit <Name>.ausgabe bzw. Diagnosen mit <Name>.fehler vergleichen.
#
# Umsetzung geplant als CMake-Skript (cmake -P), das von add_test aufgerufen
# wird, damit keine zusätzliche Skriptsprache benötigt wird. Die Tests werden
# nur registriert, wenn das Ziel `deutsch` existiert.
# ==============================================================================

if(NOT TARGET deutsch)
    return()
endif()

# Registrierung der Beispiel-Testfälle folgt mit der Implementierung.
