cmake_minimum_required(VERSION 3.24)
project(DirectionalSoundIndicator VERSION 1.0.6 LANGUAGES CXX)
option(DSI_BUILD_PLUGIN "Build the Skyrim SKSE plugin (Windows/MSVC)" ON)
option(DSI_BUILD_DEMO "Build the standalone Windows HUD preview" ON)
option(DSI_BUILD_TESTS "Build portable sound geometry tests" ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)

if(DSI_BUILD_TESTS)
    enable_testing()
    add_executable(IndicatorTests tests/IndicatorTests.cpp)
    target_include_directories(IndicatorTests PRIVATE include)
    add_test(NAME IndicatorTests COMMAND IndicatorTests)
endif()

if(DSI_BUILD_PLUGIN OR DSI_BUILD_DEMO)
    if(NOT WIN32)
        message(FATAL_ERROR "The plugin and preview require Windows. Disable both for portable tests.")
    endif()
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG f5befd2d29e66809cd1110a152e375a7f1981f06)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/imgui/CMakeLists.txt" OR EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/imgui/imgui.cpp")
        set(FETCHCONTENT_SOURCE_DIR_IMGUI "${CMAKE_CURRENT_SOURCE_DIR}/vendor/imgui")
    endif()
    FetchContent_MakeAvailable(imgui)
    add_library(dsi_hud STATIC src/Hud.cpp src/IconTextures.cpp third_party/lodepng/lodepng.cpp
        ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp)
    target_include_directories(dsi_hud PUBLIC include PRIVATE ${imgui_SOURCE_DIR})
    target_compile_definitions(dsi_hud PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(dsi_hud PUBLIC d3d11 dxgi d3dcompiler)
endif()

if(DSI_BUILD_DEMO)
    add_executable(IndicatorPreview src/Demo.cpp)
    target_link_libraries(IndicatorPreview PRIVATE dsi_hud user32)
    if(DSI_BUILD_TESTS)
        add_test(NAME HudSmoke COMMAND IndicatorPreview --smoke-test)
        add_test(NAME HudIcons COMMAND IndicatorPreview --icon-legend)
    endif()
endif()

if(DSI_BUILD_PLUGIN)
    if(NOT MSVC)
        message(FATAL_ERROR "The SKSE plugin requires the MSVC ABI and the Windows C++ SDK.")
    endif()
    set(BUILD_TESTS OFF CACHE BOOL "CommonLib tests" FORCE)
    set(ENABLE_SKYRIM_SE ON CACHE BOOL "SE" FORCE)
    set(ENABLE_SKYRIM_AE ON CACHE BOOL "AE" FORCE)
    set(ENABLE_SKYRIM_VR OFF CACHE BOOL "VR" FORCE)
    set(COMMONLIB_ENABLE_IPO OFF CACHE BOOL "CommonLib link time optimization" FORCE)
    FetchContent_Declare(CommonLibSSE
        GIT_REPOSITORY https://github.com/alandtse/CommonLibSSE-NG.git
        GIT_TAG a898f469851c464d05137bb74b069dd234897643)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/CommonLibSSE-NG/CMakeLists.txt")
        set(FETCHCONTENT_SOURCE_DIR_COMMONLIBSSE "${CMAKE_CURRENT_SOURCE_DIR}/vendor/CommonLibSSE-NG")
    endif()
    FetchContent_MakeAvailable(CommonLibSSE)
    include(${commonlibsse_SOURCE_DIR}/cmake/CommonLibSSE.cmake)
    add_commonlibsse_plugin(DirectionalSoundIndicator
        NAME "DirectionalSoundIndicator" AUTHOR "Directional Sound Indicator contributors"
        USE_ADDRESS_LIBRARY SOURCES src/Plugin.cpp)
    target_link_libraries(DirectionalSoundIndicator PRIVATE dsi_hud user32)
    target_compile_definitions(DirectionalSoundIndicator PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_include_directories(DirectionalSoundIndicator PRIVATE include)
    target_precompile_headers(DirectionalSoundIndicator PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include/PCH.h")
    target_compile_options(DirectionalSoundIndicator PRIVATE /W4 /permissive-)
    install(TARGETS DirectionalSoundIndicator RUNTIME DESTINATION SKSE/Plugins COMPONENT DSI LIBRARY DESTINATION SKSE/Plugins COMPONENT DSI)
    install(FILES config/DirectionalSoundIndicator.ini DESTINATION SKSE/Plugins COMPONENT DSI)
    install(FILES config/DirectionalSoundIndicator.categories.tsv DESTINATION SKSE/Plugins COMPONENT DSI)
    install(FILES README.md LICENSE COPYING VALIDATION.md DESTINATION . COMPONENT DSI)
    install(FILES ${imgui_SOURCE_DIR}/LICENSE.txt DESTINATION licenses RENAME DearImGui.txt COMPONENT DSI)
    install(FILES ${commonlibsse_SOURCE_DIR}/COPYING.txt DESTINATION licenses RENAME CommonLibSSE-NG.txt COMPONENT DSI)
    install(DIRECTORY ${commonlibsse_SOURCE_DIR}/licenses/ DESTINATION licenses/CommonLibSSE COMPONENT DSI)
    if(DEFINED VCPKG_INSTALLED_DIR AND DEFINED VCPKG_TARGET_TRIPLET)
        install(DIRECTORY ${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/ DESTINATION licenses/vcpkg COMPONENT DSI FILES_MATCHING PATTERN copyright)
    endif()
    install(DIRECTORY src include tests config scripts docs assets third_party DESTINATION source COMPONENT DSI PATTERN "__pycache__" EXCLUDE)
    install(FILES third_party/lodepng/LICENSE DESTINATION licenses RENAME LodePNG.txt COMPONENT DSI)
    install(FILES assets/icons/CREDITS.md DESTINATION licenses COMPONENT DSI)
    install(FILES scripts/Prepare-NativeIcons.ps1 DESTINATION . COMPONENT DSI)
    install(FILES CMakeLists.txt vcpkg.json README.md LICENSE COPYING DESTINATION source COMPONENT DSI)
endif()







