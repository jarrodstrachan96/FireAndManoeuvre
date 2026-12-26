set(MINIDUMPER_SRC
    "Include/MiniDumper/MiniDumper.h"
    "MiniDumper.cpp"
    # GeneralsX @feature Jarrod Strachan 26/12/2026 Reports that a player can hand on (64-bit Windows)
    "Include/MiniDumper/CrashNote.h"
    "Include/MiniDumper/CrashReport.h"
    "CrashReport.cpp"
)

add_library(core_minidumper STATIC)

target_sources(core_minidumper PRIVATE ${MINIDUMPER_SRC})

target_include_directories(core_minidumper PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Include
)

target_link_libraries(core_minidumper PUBLIC
    core_libraries # Gives force included headers. Link early.
    deps_dbghelp
    stlport
)

target_link_libraries(core_minidumper PRIVATE
    core_config
    deps_utility
    resources
)
