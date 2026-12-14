cmake_minimum_required(VERSION 3.24)
option(SPACE_INVADERS_BUILD_PICO "Build the RP2350 frontend instead of the Windows frontend" OFF)
if(SPACE_INVADERS_BUILD_PICO)
    include(src/pico_frontend/pico.cmake)
    return()
endif()
project(space_invaders_desktop LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "This initial desktop build requires Windows and MSVC.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT win_frontend)

add_library(desktop_settings INTERFACE)
target_include_directories(desktop_settings INTERFACE
    "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/external")
target_compile_definitions(desktop_settings INTERFACE UNICODE _UNICODE NOMINMAX)
target_compile_options(desktop_settings INTERFACE /W3 /permissive- /sdl)

add_library(common STATIC
    external/imgui/imgui.cpp
    external/imgui/imgui_demo.cpp
    external/imgui/imgui_draw.cpp
    external/imgui/imgui_impl_dx11.cpp
    external/imgui/imgui_impl_win32.cpp
    external/imgui/imgui_tables.cpp
    external/imgui/imgui_widgets.cpp
    src/common/logger_backends.cpp
    src/common/logger_filter.cpp
    src/common/logger_impl.cpp
    src/common/profile.cpp
    src/common/stopwatch.cpp
    src/common/timer.cpp
    src/common/string_util.cpp
)
target_link_libraries(common PUBLIC desktop_settings)

add_library(space_invaders STATIC
    src/space_invaders/cpu8080.cpp
    src/space_invaders/disasm8080.cpp
    src/space_invaders/interrupt.cpp
    src/space_invaders/io.cpp
    src/space_invaders/main.cpp
)
target_link_libraries(space_invaders PUBLIC desktop_settings)

add_library(video_backends STATIC
    external/DDSTextureLoader/DDSTextureLoader11.cpp
    external/stb_image/stb_image.cpp
    src/video_backends/command_queue.cpp
    src/video_backends/d3d11_backend.cpp
    src/video_backends/device_context.cpp
    src/video_backends/err.cpp
    src/video_backends/gpu_profiler.cpp
    src/video_backends/graphics_pipeline_cache.cpp
    src/video_backends/handle_manager.cpp
    src/video_backends/render_target.cpp
    src/video_backends/shader_cache.cpp
    src/video_backends/buffer.cpp
    src/video_backends/device.cpp
    src/video_backends/staging_buffer.cpp
    src/video_backends/staging_texture.cpp
    src/video_backends/state_manager.cpp
    src/video_backends/swap_chain.cpp
    src/video_backends/texture2d.cpp
    src/video_backends/util.cpp
)
target_link_libraries(video_backends PUBLIC desktop_settings)

add_executable(win_frontend WIN32
    src/win_frontend/application.cpp
    src/win_frontend/console.cpp
    src/win_frontend/entrypoint.cpp
    src/win_frontend/window.cpp
)
target_link_libraries(win_frontend PUBLIC desktop_settings)

target_link_libraries(common PUBLIC d3d11 d3dcompiler dxgi dwmapi)
target_link_libraries(space_invaders PUBLIC common)
target_link_libraries(video_backends PUBLIC common d3d11 d3dcompiler dxgi)
target_link_libraries(win_frontend PRIVATE space_invaders video_backends)

# Runtime paths in the existing application are relative to its working directory.
set_target_properties(win_frontend PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:win_frontend>")
add_custom_target(desktop_assets ALL
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${PROJECT_SOURCE_DIR}/src/win_frontend/rom" "$<TARGET_FILE_DIR:win_frontend>/rom"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${PROJECT_SOURCE_DIR}/src/win_frontend/shaders" "$<TARGET_FILE_DIR:win_frontend>/shaders"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${PROJECT_SOURCE_DIR}/src/win_frontend/textures" "$<TARGET_FILE_DIR:win_frontend>/textures"
    COMMENT "Copying desktop runtime assets"
    VERBATIM)
add_dependencies(win_frontend desktop_assets)


option(SPACE_INVADERS_BUILD_AUDIO_DEMO "Build the separate XAudio2 experiment" OFF)
if(SPACE_INVADERS_BUILD_AUDIO_DEMO)
    add_executable(audio_core WIN32 src/audio_core/main.cpp)
    target_link_libraries(audio_core PRIVATE desktop_settings xaudio2 ole32)
endif()
