set(APP_SOURCES
    main.c
    overlay.c
)

set(APP_RESOURCE "${CMAKE_CURRENT_BINARY_DIR}/ccross.rc")
file(WRITE "${APP_RESOURCE}"
    "101 ICON \"${CMAKE_SOURCE_DIR}/assets/icon.ico\"\n"
)
list(APPEND APP_SOURCES "${APP_RESOURCE}")

add_executable(ccross_winapi WIN32 ${APP_SOURCES})
target_link_libraries(ccross_winapi PRIVATE
    ccross_core
    comdlg32
    gdi32
    ole32
    shell32
    user32
    uuid
    windowscodecs
)

target_compile_definitions(ccross_winapi PRIVATE
    $<$<CONFIG:RELEASE>:CW_NDEBUG=1> UNICODE
)

ccross_enable_warnings(ccross_winapi)
