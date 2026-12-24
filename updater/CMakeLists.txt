# GeneralsX @feature Jarrod Strachan 24/12/2026 PlayFireAndManoeuvre.exe: brings the Windows game up to date, then starts it.
# It stands alone (also as a project of its own), and has the C++ runtime inside, as it runs before the game's files are there.
cmake_minimum_required(VERSION 3.25)
project(FireAndManoeuvreUpdater CXX RC)

add_executable(fam_updater WIN32 Updater.cpp UpdateList.h resource.h Updater.rc Updater.manifest)
set_target_properties(fam_updater PROPERTIES
    OUTPUT_NAME PlayFireAndManoeuvre
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)
target_compile_definitions(fam_updater PRIVATE UNICODE _UNICODE _WIN32_WINNT=0x0A00 _CRT_SECURE_NO_WARNINGS)
target_link_libraries(fam_updater PRIVATE winhttp bcrypt shell32 ole32 gdi32 user32 advapi32)
if(MSVC)
    target_compile_options(fam_updater PRIVATE /W4 /utf-8 /guard:cf)
    target_link_options(fam_updater PRIVATE /guard:cf)
else()
    target_link_options(fam_updater PRIVATE -municode -static)
endif()
