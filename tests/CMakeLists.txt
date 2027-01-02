# Not built with the application:
#   cmake --build --preset tests
#   ctest --preset tests

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets Svg PrintSupport Concurrent Network)
find_package(Boost REQUIRED COMPONENTS filesystem serialization thread chrono program_options iostreams)
find_package(PortMidi CONFIG REQUIRED)
find_package(unofficial-qwt CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(Ogg CONFIG REQUIRED)
find_package(Opus CONFIG REQUIRED)

# A program with all the sources of the application, on fake midi devices. Also used by doc-images.
function(eprodrums_add_program NAME)
    add_executable(${NAME} EXCLUDE_FROM_ALL
        ${ARGN}
        "${CMAKE_SOURCE_DIR}/tests/Bench.cpp"
        "${CMAKE_SOURCE_DIR}/tests/Bench.h"
        "${CMAKE_SOURCE_DIR}/tests/FakePortMidi.cpp"
        "${CMAKE_SOURCE_DIR}/tests/FakePortMidi.h"
        ${EPRODRUMS_TESTED_FILES}
    )
    set_target_properties(${NAME} PROPERTIES AUTOMOC ON AUTOUIC ON AUTORCC ON CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)

    if(MSVC)
        target_compile_options(${NAME} PRIVATE /MP /bigobj /wd4503 /FI"${CMAKE_SOURCE_DIR}/cmake/boost_bind_compat.h")
        set_source_files_properties("${CMAKE_SOURCE_DIR}/src/Settings.cpp" PROPERTIES COMPILE_DEFINITIONS _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
        target_compile_definitions(${NAME} PRIVATE _SCL_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${NAME} PRIVATE -include "${CMAKE_SOURCE_DIR}/cmake/boost_bind_compat.h")
    endif()

    target_compile_definitions(${NAME} PRIVATE
        EPRODRUMS_VERSION="${PROJECT_VERSION}"
        SAMPLES_DIR="${CMAKE_SOURCE_DIR}/samples"
        TEST_SONGS_DIR="${CMAKE_SOURCE_DIR}/tests/songs")
    target_include_directories(${NAME} PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/tests")
    if(DEFINED VCPKG_INSTALLED_DIR AND DEFINED VCPKG_TARGET_TRIPLET)
        target_include_directories(${NAME} PRIVATE "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include/qwt")
        # The plugins are not copied next to the program
        target_compile_definitions(${NAME} PRIVATE
            QT_PLUGINS_DIR="${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/Qt6/plugins")
    endif()

    # FakePortMidi.cpp replaces the functions of the library, only its headers are used
    get_target_property(PORTMIDI_INCLUDE_DIRS PortMidi::portmidi INTERFACE_INCLUDE_DIRECTORIES)
    target_include_directories(${NAME} PRIVATE ${PORTMIDI_INCLUDE_DIRS})

    target_link_libraries(${NAME} PRIVATE
        Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets Qt6::Svg Qt6::PrintSupport Qt6::Concurrent Qt6::Network
        Boost::filesystem Boost::serialization Boost::thread Boost::chrono Boost::program_options Boost::iostreams
        unofficial::qwt::qwt
        unofficial::sqlite3::sqlite3
        Ogg::ogg
        Opus::opus
        eProDrumsAudio
        eProDrumsMusic
    )
    eprodrums_copy_jpeg(${NAME})

    # With the static Qt of vcpkg (Linux, macOS), only the usual platform plugin is in the program
    get_target_property(QT_TYPE Qt6::Core TYPE)
    if(QT_TYPE STREQUAL "STATIC_LIBRARY")
        qt_import_plugins(${NAME} INCLUDE Qt6::QMinimalIntegrationPlugin)
    endif()
endfunction()

eprodrums_add_program(eProDrumsTests
    FakeAudioOutput.h
    FakeHistory.h
    FakeLilypond.h
    Foot.h
    SngWriter.h
    HiHatLearnDrummer.h
    Test.h
    YargScores.h
    main.cpp
    testAdvisor.cpp
    testAnalysis.cpp
    testTraining.cpp
    testChameleon.cpp
    testColumns.cpp
    testDoubleHitLearner.cpp
    testMinimumVelocityLearner.cpp
    testExercise.cpp
    testFlamLearner.cpp
    testFlams.cpp
    testForceLearner.cpp
    testSoundDelayLearner.cpp
    testHiHat.cpp
    testHiHatLearner.cpp
    testHistory.cpp
    testIgnoredHits.cpp
    testMetronome.cpp
    testMusic.cpp
    testMidiClock.cpp
    testPlayers.cpp
    testReplay.cpp
    testSlotChange.cpp
    testSlots.cpp
    testSong.cpp
    RealSoundProgram.h
    testRehearsal.cpp
    testSoundMixer.cpp
    testTiming.cpp
    testTriggers.cpp
    testWindow.cpp
    testYarg.cpp
    testYargCareer.cpp
)
target_link_libraries(eProDrumsTests PRIVATE Vorbis::vorbisenc) # The tests of the music write their own sound files

# The real sound program, with a small drum kit
if(TARGET eProDrumsSound)
    target_sources(eProDrumsTests PRIVATE ${SOUND_TESTED_FILES})
    target_include_directories(eProDrumsTests PRIVATE "${CMAKE_SOURCE_DIR}/sound" "${SOUND_ASIO_INCLUDE_DIR}")
    target_link_libraries(eProDrumsTests PRIVATE ole32)
    target_compile_definitions(eProDrumsTests PRIVATE SOUND_PROGRAM="$<TARGET_FILE:eProDrumsSound>" TEST_PLUGIN="$<TARGET_FILE:eProDrumsTestPlugin>")
    add_dependencies(eProDrumsTests eProDrumsSound eProDrumsTestPlugin)
    add_test(NAME soundprogram COMMAND eProDrumsTests soundprogram)
    set_tests_properties(soundprogram PROPERTIES TIMEOUT 90)
endif()

foreach(TEST_NAME advisor analysis chameleon clock columns columnswindow doublehits exercise exerciseflow exercisepack exercisestats exercisewindow export flamlearner flams forcelearner graphwindow guide guidesteps hihat hihatlearner hihatwindow history hitsearch ignored mcp mcpevents mcpfiles mcpwindow metronome metronomewindow minimumvelocity mixer mixerwindow music objectives patterns players playerschange playersimport playersresults playerswindow rehearsal rehearsalwindow replay report reportmcp reportpads reportsettings reportwindow scoreview slotchange slots song sounddelaylearner tempoladder timing training triggers window windowactivity windowcareers windowsongs yarg yargcareer yargexercise)
    add_test(NAME ${TEST_NAME} COMMAND eProDrumsTests ${TEST_NAME})
    set_tests_properties(${TEST_NAME} PROPERTIES TIMEOUT 30)
endforeach()
set_tests_properties(tempoladder exercisestats objectives PROPERTIES TIMEOUT 90 PROCESSORS 2) # Several attempts of an exercise, played in real time: a busy computer makes a note late
set_tests_properties(exercisewindow playerschange playersimport playersresults playerswindow PROPERTIES TIMEOUT 90) # Several windows, one after the other
set_tests_properties(yargexercise music guidesteps PROPERTIES TIMEOUT 90) # The sounds of several exercises are written, several exercises are played, all the guides are followed
