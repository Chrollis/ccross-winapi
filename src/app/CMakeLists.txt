set(APP_SOURCES
    bridge.c
    main.c
    app.c
    config.c
    image.c
    instance.c
    overlay.c
    path.c
    target.c
    tray.c
    webview_host.cc
    window_list.c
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
    dwmapi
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

find_program(CCROSS_NPM NAMES npm.cmd npm REQUIRED)
add_custom_target(ccross_ui ALL
    COMMAND "${CCROSS_NPM}" run build
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "$<TARGET_FILE_DIR:ccross_winapi>/ui"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_SOURCE_DIR}/ui/dist"
        "$<TARGET_FILE_DIR:ccross_winapi>/ui"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMENT "Building Vue interface"
    VERBATIM
)
add_dependencies(ccross_winapi ccross_ui)
