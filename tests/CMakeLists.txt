function(ccross_add_test name source)
    add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    target_link_libraries(${name} PRIVATE ccross_core)
    ccross_enable_warnings(${name})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

ccross_add_test(test_vector test_vector.c)
ccross_add_test(test_render test_render.c)
