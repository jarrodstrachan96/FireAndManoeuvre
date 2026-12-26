# GeneralsX @refactor Mr. Meeseeks 08/12/2026 Modular Graphics Driver Subsystem

add_library(corei_graphics_driver_public INTERFACE)
add_library(core_graphics_driver STATIC
    Include/GraphicsDriver/GpuSelection.h
    Include/GraphicsDriver/GraphicsDriver.h
    Include/GraphicsDriver/IGfxBackend.h
    Include/GraphicsDriver/PostFX.h
    Include/GraphicsDriver/SkyLight.h
    Include/GraphicsDriver/FamUpscaler.h
    Include/GraphicsDriver/FamGroundTiles.h
    Include/GraphicsDriver/FamLeaves.h
    Include/GraphicsDriver/FamModel.h
    Null/Include/NullGraphicsDriver.h
    Source/GpuSelection.cpp
    Source/GraphicsDriverFactory.cpp
    Source/PostFX.cpp
    Source/SkyLight.cpp
    Source/FamUpscaler.cpp
    Source/FamBreakup.cpp
    Source/FamSimplify.cpp
    Source/FamGroundTiles.cpp
    Source/FamLeaves.cpp
    Source/FamModel.cpp
    Source/FamModelBuilder.h
    Source/FamModelsChina.cpp
    Source/FamModelsChinaAir.cpp
    Source/FamModelsChinaBase.cpp
    Source/FamModelsChinaDefences.cpp
    Source/FamModelsChinaSoldiers.cpp
    Source/FamModelsGLA.cpp
    Source/FamModelsGLABase.cpp
    Source/FamModelsGLADefences.cpp
    Source/FamModelsGLASoldiers.cpp
    Source/FamModelsNeutral.cpp
    Source/FamModelsNeutralDepots.cpp
    Source/FamModelsNeutralField.cpp
    Source/FamModelsNeutralTech.cpp
    Source/FamModelsNeutralTowns.cpp
    Source/FamModelsTownsAsiaCity.cpp
    Source/FamModelsTownsAsiaOld.cpp
    Source/FamModelsTownsStan.cpp
    Source/FamModelsTownsDesert.cpp
    Source/FamModelsTownsEurope.cpp
    Source/FamModelsTownsAmerica.cpp
    Source/FamModelsTownsIndustry.cpp
    Source/FamModelsTownsSites.cpp
    Source/FamModelsCars.cpp
    Source/FamModelsTrucks.cpp
    Source/FamModelsCivilians.cpp
    Source/FamModelsStreetProps.cpp
    Source/FamModelsYardProps.cpp
    Source/FamModelsMonuments.cpp
    Source/FamModelsCinema.cpp
    Source/FamModelsLoads.cpp
    Source/FamModelsTrees.cpp
    Source/FamModelsMountains.cpp
    Source/FamModelsWorks.cpp
    Source/FamModelsUSA.cpp
    Source/FamModelsUSAAir.cpp
    Source/FamModelsUSABuildings.cpp
    Source/FamModelsUSASoldiers.cpp
    Source/FamPicture.cpp
    Source/FamPortrait.cpp
)

# Fire & Manoeuvre: AI texture upscaling keeps its per-machine cache compressed with zlib.
find_package(ZLIB QUIET)
if(ZLIB_FOUND)
    target_link_libraries(core_graphics_driver PRIVATE ZLIB::ZLIB)
    target_compile_definitions(core_graphics_driver PRIVATE FAM_HAVE_ZLIB)
endif()

set_property(TARGET core_graphics_driver PROPERTY CXX_STANDARD 20)

target_include_directories(corei_graphics_driver_public INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Include
)

target_include_directories(core_graphics_driver PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Null/Include
    ${CMAKE_SOURCE_DIR}/Core/Libraries/Source/WWVegas/WWLib
)

target_link_libraries(core_graphics_driver PRIVATE
    core_config
    d3d8_headers
    $<$<BOOL:${WIN32}>:deps_dbghelp>
    $<$<BOOL:${SAGE_USE_SDL3}>:SDL3::SDL3>
)

target_link_libraries(corei_graphics_driver_public INTERFACE
    core_graphics_driver
)

add_subdirectory(Common)

if(SAGE_GFX_DXVK)
    add_subdirectory(DXVK)
endif()

if(SAGE_GFX_D3D8TO9)
    add_subdirectory(D3D8To9)
endif()

if(SAGE_GFX_D3D11)
    add_subdirectory(D3D11)
endif()

if(SAGE_GFX_D3D8_NATIVE)
    add_subdirectory(D3D8Native)
endif()

if(SAGE_GFX_OPENGL)
    add_subdirectory(OpenGL)
endif()

if(SAGE_GFX_METAL)
    add_subdirectory(Metal)
endif()

if(SAGE_GFX_VULKAN)
    add_subdirectory(Vulkan)
endif()

if(SAGE_GFX_VULKAN_METAL)
    add_subdirectory(VulkanMetal)
endif()

if(SAGE_GFX_WEBGPU)
    add_subdirectory(WebGPU)
endif()

if(SAGE_GFX_WEBGL2)
    add_subdirectory(WebGL)
endif()

if(EMSCRIPTEN)
    add_library(core_emscripten_bridge STATIC
        WebGPU/Source/WebGPUBrowserBridge.cpp
    )
    set_property(TARGET core_emscripten_bridge PROPERTY CXX_STANDARD 20)
    target_link_libraries(core_emscripten_bridge PRIVATE emscripten_runtime)
endif()
