cmake_minimum_required(VERSION 3.21)

project(eProDrums VERSION 2.0.0 LANGUAGES CXX)

# Sound of the metronome: miniaudio is a single header, it loads the libraries of the system itself
find_path(MINIAUDIO_INCLUDE_DIR miniaudio.h REQUIRED)
find_package(Threads REQUIRED)
add_library(eProDrumsAudio INTERFACE)
target_include_directories(eProDrumsAudio INTERFACE "${MINIAUDIO_INCLUDE_DIR}")
target_link_libraries(eProDrumsAudio INTERFACE Threads::Threads ${CMAKE_DL_LIBS})
if(WIN32)
    target_link_libraries(eProDrumsAudio INTERFACE ole32)
else()
    target_link_libraries(eProDrumsAudio INTERFACE m)
endif()

add_subdirectory(src)

enable_testing()
add_subdirectory(tests)
add_subdirectory(doc-images)
