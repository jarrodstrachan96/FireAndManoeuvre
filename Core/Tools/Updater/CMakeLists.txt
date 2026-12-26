# GeneralsX @feature Jarrod Strachan 24/12/2026 PlayFireAndManoeuvre.exe: brings the Windows game up to date, then starts it.
# It stands alone (also as a project of its own), and has the C++ runtime inside, as it runs before the game's files are there.
cmake_minimum_required(VERSION 3.25)
project(FireAndManoeuvreUpdater CXX RC)

add_executable(fam_updater WIN32 Updater.cpp Report.cpp Report.h UpdateList.h resource.h Updater.rc Updater.manifest)
set_target_properties(fam_updater PROPERTIES
    OUTPUT_NAME PlayFireAndManoeuvre
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)
target_compile_definitions(fam_updater PRIVATE UNICODE _UNICODE _WIN32_WINNT=0x0A00 _CRT_SECURE_NO_WARNINGS)
target_include_directories(fam_updater PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../Libraries/Source/MiniDumper/Include)
target_link_libraries(fam_updater PRIVATE winhttp bcrypt shell32 ole32 gdi32 user32 advapi32 comctl32 psapi)
if(MSVC)
    target_compile_options(fam_updater PRIVATE /W4 /utf-8 /guard:cf)
    target_link_options(fam_updater PRIVATE /guard:cf)
else()
    target_link_options(fam_updater PRIVATE -municode -static)
endif()

# GeneralsX @feature Jarrod Strachan 26/12/2026 A program that crashes in every way we know, for the test of the crash reports
if(MSVC AND CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(crash_reports ${CMAKE_CURRENT_SOURCE_DIR}/../../Libraries/Source/MiniDumper)
    add_executable(fam_crash_test CrashTest.cpp ${crash_reports}/CrashReport.cpp)
    set_target_properties(fam_crash_test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
    target_include_directories(fam_crash_test PRIVATE ${crash_reports}/Include)
    target_compile_definitions(fam_crash_test PRIVATE RTS_ENABLE_CRASHDUMP=1 _CRT_SECURE_NO_WARNINGS)
    target_compile_options(fam_crash_test PRIVATE /W4 /utf-8 /EHsc)
endif()
