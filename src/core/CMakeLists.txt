set(CORE_SOURCES
    cw_exception.c
    cw_render.c
    cw_vector.c
)

add_library(ccross_core STATIC ${CORE_SOURCES})
target_include_directories(ccross_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_compile_definitions(ccross_core PRIVATE
    $<$<CONFIG:RELEASE>:CW_NDEBUG=1>
)

ccross_enable_warnings(ccross_core)
