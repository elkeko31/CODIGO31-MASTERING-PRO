cmake_minimum_required(VERSION 3.20)

project(Codigo31MasteringPro
    VERSION 0.3.0
    DESCRIPTION "CPU-first mastering DSP core for Código31"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
    # Ship a self-contained Windows executable without requiring a separate VC++ runtime install.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_library(codigo31_dsp
    src/dsp/gain_stage.cpp
    src/dsp/peak_meter.cpp
    src/dsp/audio_analyzer.cpp
    src/dsp/biquad_filter.cpp
    src/dsp/compressor.cpp
    src/dsp/three_band_crossover.cpp
    src/dsp/three_band_dynamics.cpp
    src/dsp/true_peak_limiter.cpp
    src/dsp/harmonic_color.cpp
    src/dsp/stereo_engine.cpp
    src/dsp/mastering_presets.cpp
    src/dsp/mastering_chain.cpp
    src/io/wav_file.cpp
)

target_include_directories(codigo31_dsp
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(codigo31_dsp PRIVATE /W4 /permissive-)
else()
    target_compile_options(codigo31_dsp PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(codigo31_mastering
    src/app/main.cpp
)

target_link_libraries(codigo31_mastering PRIVATE codigo31_dsp)

if(WIN32)
    add_executable(codigo31_mastering_gui WIN32
        src/app/windows_gui.cpp
    )
    target_link_libraries(codigo31_mastering_gui PRIVATE codigo31_dsp comdlg32)
    target_compile_definitions(codigo31_mastering_gui PRIVATE UNICODE _UNICODE NOMINMAX)
    if(MSVC)
        target_compile_options(codigo31_mastering_gui PRIVATE /W4 /permissive-)
    endif()
endif()

enable_testing()

add_executable(codigo31_dsp_smoke tests/dsp_smoke.cpp)
target_link_libraries(codigo31_dsp_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_dsp_smoke COMMAND codigo31_dsp_smoke)

add_executable(codigo31_analyzer_smoke tests/audio_analyzer_smoke.cpp)
target_link_libraries(codigo31_analyzer_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_analyzer_smoke COMMAND codigo31_analyzer_smoke)

add_executable(codigo31_analyzer_edge_smoke tests/analyzer_edge_smoke.cpp)
target_link_libraries(codigo31_analyzer_edge_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_analyzer_edge_smoke COMMAND codigo31_analyzer_edge_smoke)

add_executable(codigo31_eq_smoke tests/biquad_filter_smoke.cpp)
target_link_libraries(codigo31_eq_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_eq_smoke COMMAND codigo31_eq_smoke)

add_executable(codigo31_eq_response_smoke tests/eq_response_smoke.cpp)
target_link_libraries(codigo31_eq_response_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_eq_response_smoke COMMAND codigo31_eq_response_smoke)

add_executable(codigo31_compressor_smoke tests/compressor_smoke.cpp)
target_link_libraries(codigo31_compressor_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_compressor_smoke COMMAND codigo31_compressor_smoke)

add_executable(codigo31_three_band_crossover_smoke tests/three_band_crossover_smoke.cpp)
target_link_libraries(codigo31_three_band_crossover_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_three_band_crossover_smoke COMMAND codigo31_three_band_crossover_smoke)

add_executable(codigo31_three_band_dynamics_smoke tests/three_band_dynamics_smoke.cpp)
target_link_libraries(codigo31_three_band_dynamics_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_three_band_dynamics_smoke COMMAND codigo31_three_band_dynamics_smoke)

add_executable(codigo31_true_peak_limiter_smoke tests/true_peak_limiter_smoke.cpp)
target_link_libraries(codigo31_true_peak_limiter_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_true_peak_limiter_smoke COMMAND codigo31_true_peak_limiter_smoke)

add_executable(codigo31_mastering_chain_smoke tests/mastering_chain_smoke.cpp)
target_link_libraries(codigo31_mastering_chain_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_mastering_chain_smoke COMMAND codigo31_mastering_chain_smoke)

add_executable(codigo31_harmonic_color_smoke tests/harmonic_color_smoke.cpp)
target_link_libraries(codigo31_harmonic_color_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_harmonic_color_smoke COMMAND codigo31_harmonic_color_smoke)

add_executable(codigo31_stereo_engine_smoke tests/stereo_engine_smoke.cpp)
target_link_libraries(codigo31_stereo_engine_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_stereo_engine_smoke COMMAND codigo31_stereo_engine_smoke)

add_executable(codigo31_mastering_presets_smoke tests/mastering_presets_smoke.cpp)
target_link_libraries(codigo31_mastering_presets_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_mastering_presets_smoke COMMAND codigo31_mastering_presets_smoke)

add_executable(codigo31_wav_file_smoke tests/wav_file_smoke.cpp)
target_link_libraries(codigo31_wav_file_smoke PRIVATE codigo31_dsp)
add_test(NAME codigo31_wav_file_smoke COMMAND codigo31_wav_file_smoke)
