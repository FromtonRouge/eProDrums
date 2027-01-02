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

# Music of a song behind its score: the sound files of the songs are often Ogg Vorbis, and Rubber Band plays them slower at the same pitch
find_package(Vorbis CONFIG QUIET)
if(NOT TARGET Vorbis::vorbisfile)
    # The packages of some systems have no file for CMake
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(VORBISFILE REQUIRED IMPORTED_TARGET GLOBAL vorbisfile)
    pkg_check_modules(VORBISENC REQUIRED IMPORTED_TARGET GLOBAL vorbisenc)
    add_library(Vorbis::vorbisfile ALIAS PkgConfig::VORBISFILE)
    add_library(Vorbis::vorbisenc ALIAS PkgConfig::VORBISENC)
endif()
find_path(RUBBERBAND_INCLUDE_DIR rubberband/RubberBandStretcher.h REQUIRED)
find_library(RUBBERBAND_LIBRARY NAMES rubberband rubberband-2 REQUIRED)
add_library(eProDrumsMusic INTERFACE)
target_include_directories(eProDrumsMusic INTERFACE "${RUBBERBAND_INCLUDE_DIR}")
target_link_libraries(eProDrumsMusic INTERFACE Vorbis::vorbisfile "${RUBBERBAND_LIBRARY}")
if(NOT WIN32)
    # A static Rubber Band needs its own libraries after it, the one of a system already has them
    foreach(LIBRARY sleefdft sleef fftw3 fftw3f samplerate)
        find_library(${LIBRARY}_LIBRARY NAMES ${LIBRARY})
        if(${LIBRARY}_LIBRARY)
            target_link_libraries(eProDrumsMusic INTERFACE "${${LIBRARY}_LIBRARY}")
        endif()
    endforeach()
    find_package(OpenMP QUIET)
    if(sleefdft_LIBRARY AND TARGET OpenMP::OpenMP_CXX)
        target_link_libraries(eProDrumsMusic INTERFACE OpenMP::OpenMP_CXX)
    endif()
endif()

# The covers of the songs are JPEG files: the plugin of Qt needs this library, but it is not copied with the other ones of vcpkg
if(WIN32 AND DEFINED VCPKG_TARGET_TRIPLET)
    find_package(libjpeg-turbo CONFIG REQUIRED)
endif()
function(eprodrums_copy_jpeg NAME)
    if(TARGET libjpeg-turbo::jpeg)
        add_custom_command(TARGET ${NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:libjpeg-turbo::jpeg>" "$<TARGET_FILE_DIR:${NAME}>" VERBATIM)
    endif()
endfunction()

add_subdirectory(src)

# The plugin of the drum kit and the ASIO sound cards
if(WIN32)
    add_subdirectory(sound)
endif()

enable_testing()
add_subdirectory(tests)
add_subdirectory(doc-images)
