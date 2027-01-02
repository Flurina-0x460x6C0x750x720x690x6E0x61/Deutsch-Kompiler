# ==============================================================================
# Kommandozeilenprogramm `deutsch`
# ==============================================================================

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

add_executable(deutsch main.cpp)
target_link_libraries(deutsch PRIVATE deutsch::kern Threads::Threads deutsch_warnungen deutsch_sanitizer)
if(DEUTSCH_STATISCH)
    target_link_options(deutsch PRIVATE -static)
endif()

include(GNUInstallDirs)
install(TARGETS deutsch RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES
    ${PROJECT_SOURCE_DIR}/Mastertabelle_Ganzzahl.txt
    ${PROJECT_SOURCE_DIR}/Mastertabelle_Gleitkommazahl.txt
    DESTINATION ${CMAKE_INSTALL_DATADIR}/deutsch)
