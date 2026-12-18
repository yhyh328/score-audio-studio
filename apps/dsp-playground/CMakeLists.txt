cmake_minimum_required(VERSION 3.20)

project(dsp_playground LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(
    BUILD_DSP_PLAYGROUND_BENCHMARK
    "Build the DSP Playground Google Benchmark target"
    OFF
)

set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

find_package(OpenGL REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(nlohmann_json REQUIRED)
pkg_check_modules(
    GLFW REQUIRED
    IMPORTED_TARGET
    glfw3
)
pkg_check_modules(
    PORTAUDIO REQUIRED
    IMPORTED_TARGET
    portaudio-2.0
)

include(FetchContent)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.93.0
)
FetchContent_MakeAvailable(imgui)

FetchContent_Declare(
    imgui_file_dialog
    GIT_REPOSITORY https://github.com/aiekick/ImGuiFileDialog.git
    GIT_TAG v0.6.8
)
FetchContent_MakeAvailable(imgui_file_dialog)

add_executable(dsp_playground
    src/main.cpp
    src/runPlaybackCompiler.cpp
    src/wavPath.cpp

    ${CMAKE_CURRENT_LIST_DIR}/../portaudio-player/src/PortAudioHost.cpp
    ${CMAKE_CURRENT_LIST_DIR}/../wav-renderer/src/WavRenderer.cpp

    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp

    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

add_subdirectory(
    "${CMAKE_CURRENT_LIST_DIR}/../../packages/dsp-core"
    "${CMAKE_CURRENT_BINARY_DIR}/dsp-core"
)

get_filename_component(
    SCORE_AUDIO_STUDIO_ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/../.."
    ABSOLUTE
)

set(
    DSP_PLAYGROUND_BENCHMARK_RESULT_DIR
    "${SCORE_AUDIO_STUDIO_ROOT}/build/benchmark-results"
)

set(
    DSP_PLAYGROUND_BENCHMARK_RESULT_PATH
    "${DSP_PLAYGROUND_BENCHMARK_RESULT_DIR}/audio-engine.json"
)

target_include_directories(dsp_playground PRIVATE
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${GLFW_INCLUDE_DIRS}
    ${CMAKE_CURRENT_LIST_DIR}/../../packages/dsp-core/include
    ${CMAKE_CURRENT_LIST_DIR}/../portaudio-player/include
    ${CMAKE_CURRENT_LIST_DIR}/../wav-renderer/include
)

target_include_directories(ImGuiFileDialog
    PRIVATE ${imgui_SOURCE_DIR}
)

target_link_libraries(dsp_playground
	PRIVATE
    OpenGL::GL
    PkgConfig::GLFW
    nlohmann_json::nlohmann_json
    score_audio_studio::dsp_core
    ImGuiFileDialog
    PkgConfig::PORTAUDIO
)

target_compile_definitions(dsp_playground
    PRIVATE
    DSP_PLAYGROUND # ifdef DSP_PLAYGROUND
    PROJECT_CONFIG_DIR="${CMAKE_CURRENT_SOURCE_DIR}/config"
    PLAYBACK_EMITTER_PATH="${CMAKE_CURRENT_SOURCE_DIR}/script/emitPlaybackBuffer.mjs"
    BENCHMARK_RESULT_PATH="${DSP_PLAYGROUND_BENCHMARK_RESULT_PATH}"
)

target_compile_definitions(score_audio_studio_dsp_core
    PRIVATE
    DSP_PLAYGROUND # ifdef DSP_PLAYGROUND
)

if(BUILD_DSP_PLAYGROUND_BENCHMARK)
    if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
        message(FATAL_ERROR
            "DSP Playground benchmarks must be built in Release mode"
        )
    endif()

    FetchContent_Declare(
        googlebenchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG v1.10.0
    )
    FetchContent_MakeAvailable(googlebenchmark)

    set(
        DSP_PLAYGROUND_BENCHMARK_SOURCE
        "${CMAKE_CURRENT_SOURCE_DIR}/benchmark/BM_AudioEngineProcess.cpp"
    )

    if(NOT EXISTS "${DSP_PLAYGROUND_BENCHMARK_SOURCE}")
        message(FATAL_ERROR
            "Missing benchmark source: ${DSP_PLAYGROUND_BENCHMARK_SOURCE}"
        )
    endif()

    add_executable(dsp_playground_benchmark
        "${DSP_PLAYGROUND_BENCHMARK_SOURCE}"
    )

    add_dependencies(
        dsp_playground
        dsp_playground_benchmark
    )

    target_compile_features(dsp_playground_benchmark
        PRIVATE cxx_std_20
    )

    target_include_directories(dsp_playground_benchmark
        PRIVATE
            ${CMAKE_CURRENT_LIST_DIR}/../../packages/dsp-core/include
    )

    target_compile_definitions(dsp_playground_benchmark
        PRIVATE
            DSP_PLAYGROUND
    )

    target_compile_definitions(dsp_playground
        PRIVATE
            BENCHMARK_EXECUTABLE_PATH="$<TARGET_FILE:dsp_playground_benchmark>"
    )

    target_link_libraries(dsp_playground_benchmark
        PRIVATE
            score_audio_studio::dsp_core
            benchmark::benchmark
            benchmark::benchmark_main
    )

    add_custom_target(run_dsp_playground_benchmark
        COMMAND
            ${CMAKE_COMMAND} -E make_directory
            "${DSP_PLAYGROUND_BENCHMARK_RESULT_DIR}"
        COMMAND
            $<TARGET_FILE:dsp_playground_benchmark>
            --benchmark_repetitions=5
            --benchmark_report_aggregates_only=true
            --benchmark_out="${DSP_PLAYGROUND_BENCHMARK_RESULT_PATH}"
            --benchmark_out_format=json
        DEPENDS
            dsp_playground_benchmark
        WORKING_DIRECTORY
            "${CMAKE_CURRENT_SOURCE_DIR}"
        USES_TERMINAL
    )
endif()

if(
    CMAKE_BUILD_TYPE STREQUAL "Debug"
    AND
    CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang"
)
    target_compile_options(dsp_playground
        PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -fno-sanitize-recover=all
    )

    target_link_options(dsp_playground
        PRIVATE
            -fsanitize=address,undefined
    )
endif()
