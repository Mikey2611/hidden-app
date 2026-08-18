cmake_minimum_required(VERSION 3.15)

project(HiddenApp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Whisper.cpp
set(WHISPER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_SERVER OFF CACHE BOOL "" FORCE)

add_subdirectory(
    "${CMAKE_CURRENT_SOURCE_DIR}/../whisper.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/whisper-build"
    EXCLUDE_FROM_ALL
)

add_executable(HiddenApp WIN32
    src/main.cpp
    src/window.cpp
    src/tray.cpp
    src/notelog.cpp
    src/speech.cpp
    src/audio_capture.cpp
)

add_custom_command(TARGET HiddenApp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/../whisper.cpp/models/ggml-tiny.en.bin"
        "$<TARGET_FILE_DIR:HiddenApp>/ggml-tiny.en.bin"
)

target_include_directories(HiddenApp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/../whisper.cpp/include"
)

target_link_options(HiddenApp PRIVATE -municode)

target_compile_definitions(HiddenApp PRIVATE
    UNICODE
    _UNICODE
)

target_link_libraries(HiddenApp PRIVATE
    whisper
    shell32
    ole32
    sapi
    dwmapi
    mmdevapi
    uuid
    user32
    gdi32
    wininet
)