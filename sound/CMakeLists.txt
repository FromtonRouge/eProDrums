# Sound program of eProDrums: VST3 plugin of the drum kit, ASIO or Windows sound cards. Only on Windows for the moment.

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

set(SOUND_ROOT "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
find_path(VST3_INCLUDE_DIR pluginterfaces/vst/ivstcomponent.h PATHS "${SOUND_ROOT}/include/vst3sdk" NO_DEFAULT_PATH REQUIRED)
find_path(ASIO_INCLUDE_DIR iasiodrv.h PATHS "${SOUND_ROOT}/include/asiosdk/common" NO_DEFAULT_PATH REQUIRED)

add_library(eProDrumsVst3 INTERFACE)
target_include_directories(eProDrumsVst3 INTERFACE "${VST3_INCLUDE_DIR}")
foreach(NAME sdk_hosting sdk_common base pluginterfaces)
    target_link_libraries(eProDrumsVst3 INTERFACE
        optimized "${SOUND_ROOT}/lib/vst3sdk/${NAME}.lib"
        debug "${SOUND_ROOT}/debug/lib/vst3sdk/${NAME}.lib")
endforeach()
target_compile_definitions(eProDrumsVst3 INTERFACE $<IF:$<CONFIG:Debug>,DEVELOPMENT=1,RELEASE=1>)

# The tests compile the same files, except main.cpp
set(SOUND_TESTED_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/AsioDevice.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/AsioDevice.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/SoundEngine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/SoundEngine.h"
)
set(SOUND_TESTED_FILES ${SOUND_TESTED_FILES} PARENT_SCOPE)
set(SOUND_ASIO_INCLUDE_DIR "${ASIO_INCLUDE_DIR}" PARENT_SCOPE)

add_executable(eProDrumsSound WIN32
    ${SOUND_TESTED_FILES}
    KitRecorder.cpp
    KitRecorder.h
    main.cpp
    PluginWindow.cpp
    PluginWindow.h
    SilentDevice.cpp
    SoundDevice.h
    SoundServer.cpp
    SoundServer.h
    Vst3Plugin.cpp
    Vst3Plugin.h
    WindowsDevice.cpp
    "${CMAKE_SOURCE_DIR}/src/AudioOutput.cpp"
    "${CMAKE_SOURCE_DIR}/src/AudioOutput.h"
    "${CMAKE_SOURCE_DIR}/src/SampleClock.h"
    "${CMAKE_SOURCE_DIR}/src/SoundLink.h"
    sound.rc
)
set_target_properties(eProDrumsSound PROPERTIES
    AUTOMOC ON
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    # Next to eProDrums, which starts it
    RUNTIME_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:eProDrums>")
target_include_directories(eProDrumsSound PRIVATE "${CMAKE_SOURCE_DIR}/src" "${ASIO_INCLUDE_DIR}")
target_link_libraries(eProDrumsSound PRIVATE Qt6::Widgets Qt6::Network eProDrumsAudio eProDrumsVst3 ole32)

# Drum kit of the tests
add_library(eProDrumsTestPlugin MODULE EXCLUDE_FROM_ALL "${CMAKE_SOURCE_DIR}/tests/plugin/TestPlugin.cpp")
set_target_properties(eProDrumsTestPlugin PROPERTIES SUFFIX ".vst3" CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_link_libraries(eProDrumsTestPlugin PRIVATE
    optimized "${SOUND_ROOT}/lib/vst3sdk/sdk.lib" debug "${SOUND_ROOT}/debug/lib/vst3sdk/sdk.lib"
    eProDrumsVst3 ole32)
