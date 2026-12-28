set(APP_SOURCES
    main.c
    app.c
    config.c
    image.c
    overlay.c
    path.c
    target.c
)

set(APP_RESOURCE "${CMAKE_CURRENT_BINARY_DIR}/ccross.rc")
file(WRITE "${APP_RESOURCE}"
    "101 ICON \"${CMAKE_SOURCE_DIR}/assets/icon.ico\"\n"
)
list(APPEND APP_SOURCES "${APP_RESOURCE}")

add_executable(ccross_winapi WIN32 ${APP_SOURCES})
target_link_libraries(ccross_winapi PRIVATE
    ccross_core
    webview::core_static
    comdlg32
    gdi32
    ole32
    shell32
    user32
    uuid
    windowscodecs
)

set(APP_MANIFEST "${CMAKE_SOURCE_DIR}/assets/ccross.mf")
if(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    target_link_options(ccross_winapi PRIVATE
        "/MANIFESTINPUT:${APP_MANIFEST}"
    )
    set_property(TARGET ccross_winapi APPEND PROPERTY LINK_DEPENDS
        "${APP_MANIFEST}"
    )
elseif(CMAKE_C_COMPILER_ID MATCHES "Clang" AND CMAKE_C_SIMULATE_ID STREQUAL "MSVC")
    target_link_options(ccross_winapi PRIVATE
        -Xlinker
        "/MANIFESTINPUT:${APP_MANIFEST}"
    )
    set_property(TARGET ccross_winapi APPEND PROPERTY LINK_DEPENDS
        "${APP_MANIFEST}"
    )
else()
    message(WARNING "Custom manifest embedding is not configured for ${CMAKE_C_COMPILER_ID}.")
endif()

target_compile_definitions(ccross_winapi PRIVATE
    $<$<CONFIG:RELEASE>:CW_NDEBUG=1> UNICODE
)

ccross_enable_warnings(ccross_winapi)
