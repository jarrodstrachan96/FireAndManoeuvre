# GeneralsX @feature Jarrod Strachan 24/12/2026 A made-up scene through the game's graphics drivers (no game data needed)

add_executable(scene_test SceneTest.cpp SceneModels.h SceneTrees.h)
set_property(TARGET scene_test PROPERTY CXX_STANDARD 20)
target_include_directories(scene_test PRIVATE
    ${CMAKE_SOURCE_DIR}/Core/GameEngine/Include
    ${CMAKE_SOURCE_DIR}/Core/Libraries/Source/WWVegas/WWLib
)
if(MSVC)
    target_compile_definitions(scene_test PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
    target_compile_options(scene_test PRIVATE /utf-8 /bigobj)
endif()
target_link_libraries(scene_test PRIVATE
    core_config
    corei_graphics_driver_public
    core_gfx_d3d8_frontend
    d3d8_headers
    SDL3::SDL3
)
