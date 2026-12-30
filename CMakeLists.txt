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

enable_testing()
add_subdirectory(tests)
add_subdirectory(doc-images)
