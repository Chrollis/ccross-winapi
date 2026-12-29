function(ccross_add_test name source)
    add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    target_link_libraries(${name} PRIVATE ccross_core)
    ccross_enable_warnings(${name})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

ccross_add_test(test_vector test_vector.c)
ccross_add_test(test_render test_render.c)

add_executable(test_config
    test_config.c
    "${CMAKE_SOURCE_DIR}/src/app/config.c"
)
target_include_directories(test_config PRIVATE "${CMAKE_SOURCE_DIR}/src/app")
target_link_libraries(test_config PRIVATE ccross_core)
ccross_enable_warnings(test_config)
add_test(NAME test_config COMMAND test_config)

add_executable(test_image
    test_image.c
    "${CMAKE_SOURCE_DIR}/src/app/image.c"
)
target_include_directories(test_image PRIVATE "${CMAKE_SOURCE_DIR}/src/app")
target_link_libraries(test_image PRIVATE
    ccross_core
    ole32
    uuid
    windowscodecs
)
target_compile_definitions(test_image PRIVATE
    CCROSS_TEST_ICON_PNG=L"${CMAKE_SOURCE_DIR}/assets/icon.png"
)
ccross_enable_warnings(test_image)
add_test(NAME test_image COMMAND test_image)

add_executable(test_path
    test_path.c
    "${CMAKE_SOURCE_DIR}/src/app/path.c"
)
target_include_directories(test_path PRIVATE "${CMAKE_SOURCE_DIR}/src/app")
target_link_libraries(test_path PRIVATE
    ccross_core
    ole32
    shell32
    uuid
)
ccross_enable_warnings(test_path)
add_test(NAME test_path COMMAND test_path)

add_executable(test_window_list
    test_window_list.c
    "${CMAKE_SOURCE_DIR}/src/app/window_list.c"
)
target_include_directories(test_window_list PRIVATE "${CMAKE_SOURCE_DIR}/src/app")
target_link_libraries(test_window_list PRIVATE
    ccross_core
    dwmapi
    user32
)
ccross_enable_warnings(test_window_list)
add_test(NAME test_window_list COMMAND test_window_list)

add_executable(test_instance
    test_instance.c
    "${CMAKE_SOURCE_DIR}/src/app/instance.c"
)
target_include_directories(test_instance PRIVATE "${CMAKE_SOURCE_DIR}/src/app")
target_link_libraries(test_instance PRIVATE
    ccross_core
    user32
)
ccross_enable_warnings(test_instance)
add_test(NAME test_instance COMMAND test_instance)

add_executable(test_target
    test_target.c
    "${CMAKE_SOURCE_DIR}/src/app/target.c"
)
target_include_directories(test_target PRIVATE "${CMAKE_SOURCE_DIR}/src/app")
target_link_libraries(test_target PRIVATE
    ccross_core
    user32
)
ccross_enable_warnings(test_target)
add_test(NAME test_target COMMAND test_target)

add_executable(test_overlay
    test_overlay.c
    "${CMAKE_SOURCE_DIR}/src/app/overlay.c"
)
target_include_directories(test_overlay PRIVATE "${CMAKE_SOURCE_DIR}/src/app")
target_link_libraries(test_overlay PRIVATE
    ccross_core
    gdi32
    user32
)
ccross_enable_warnings(test_overlay)
add_test(NAME test_overlay COMMAND test_overlay)
