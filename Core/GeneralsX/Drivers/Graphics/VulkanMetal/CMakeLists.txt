# GeneralsX @feature Jarrod Strachan 24/12/2026 The Metal renderer on Vulkan 1.3 (Windows, Linux)
#
# MetalBackend.mm is turned into C++ while building (Tools/objc_to_cpp.py), so there is one renderer to look after.

find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_package(glslang CONFIG REQUIRED)
find_path(SAGE_VULKAN13_INCLUDE_DIR NAMES vulkan/vulkan.h HINTS $ENV{VULKAN_SDK}/include $ENV{VULKAN_SDK}/Include REQUIRED)

set(_metal ${CMAKE_CURRENT_SOURCE_DIR}/../Metal)
set(_tool ${CMAKE_CURRENT_SOURCE_DIR}/Tools/objc_to_cpp.py)
set(_made ${CMAKE_CURRENT_BINARY_DIR}/made)

function(_convert from to)
    add_custom_command(
        OUTPUT ${_made}/${to}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${_made}
        COMMAND Python3::Interpreter ${_tool} ${ARGN} ${_metal}/Source/${from} ${_made}/${to}
        DEPENDS ${_tool} ${_metal}/Source/${from}
        COMMENT "Converting ${from}"
        VERBATIM
    )
endfunction()
_convert(MetalBackend.mm MetalBackend.vulkan.cpp)
_convert(MetalShaders.cpp MetalShaders.vulkan.cpp --texts)
_convert(MetalPostFXShaders.h MetalPostFXShaders.h --texts)

# A library of its own: the converted files are made here, and only here.
add_library(core_gfx_vulkan_metal STATIC
    ${_made}/MetalBackend.vulkan.cpp
    ${_made}/MetalShaders.vulkan.cpp
    ${_made}/MetalPostFXShaders.h
    Include/MetalOnVulkan.h
    Include/MslTranslator.h
    Include/VulkanMetalGraphicsDriver.h
    Source/CardRecorder.h
    Source/GlslCompiler.cpp
    Source/MetalOnVulkan.cpp
    Source/MslTranslator.cpp
    Source/TemporalUpscaler.cpp
    Source/VulkanMetalGraphicsDriver.cpp
    Source/VulkanUpscaler.cpp
)
set_property(TARGET core_gfx_vulkan_metal PROPERTY CXX_STANDARD 20)
target_compile_definitions(core_gfx_vulkan_metal PRIVATE NOMINMAX VK_NO_PROTOTYPES)
if(MSVC)
    target_compile_definitions(core_gfx_vulkan_metal PRIVATE _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
    target_compile_options(core_gfx_vulkan_metal PRIVATE /bigobj /utf-8)
endif()
target_include_directories(core_gfx_vulkan_metal PRIVATE
    ${_made}
    ${CMAKE_CURRENT_SOURCE_DIR}/Include
    ${_metal}/Include
    ${_metal}/Source
    ${SAGE_VULKAN13_INCLUDE_DIR}
)
target_link_libraries(core_gfx_vulkan_metal PRIVATE
    core_config
    corei_graphics_driver_public
    core_gfx_d3d8_frontend
    d3d8_headers
    SDL3::SDL3
    glslang::glslang
    glslang::SPIRV
    glslang::glslang-default-resource-limits
)

target_include_directories(core_graphics_driver PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Include)
target_link_libraries(core_graphics_driver PRIVATE core_gfx_vulkan_metal)
