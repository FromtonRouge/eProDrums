# Not built with the application:
#   cmake --build --preset tests
#   ctest --preset tests

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets Svg PrintSupport Concurrent)
find_package(Boost REQUIRED COMPONENTS filesystem serialization thread chrono program_options iostreams)
find_package(PortMidi CONFIG REQUIRED)
find_package(unofficial-qwt CONFIG REQUIRED)

add_executable(eProDrumsTests EXCLUDE_FROM_ALL
    Bench.cpp
    Bench.h
    FakePortMidi.cpp
    FakePortMidi.h
    Test.h
    main.cpp
    testChameleon.cpp
    testHiHat.cpp
    testIgnoredHits.cpp
    testReplay.cpp
    testSlotChange.cpp
    testSlots.cpp
    testTriggers.cpp
    testWindow.cpp
    ${EPRODRUMS_TESTED_FILES}
)

if(MSVC)
    target_compile_options(eProDrumsTests PRIVATE /MP /wd4503 /FI"${CMAKE_SOURCE_DIR}/cmake/boost_bind_compat.h")
    target_compile_definitions(eProDrumsTests PRIVATE _SCL_SECURE_NO_WARNINGS)
else()
    target_compile_options(eProDrumsTests PRIVATE -include "${CMAKE_SOURCE_DIR}/cmake/boost_bind_compat.h")
endif()

target_compile_definitions(eProDrumsTests PRIVATE
    EPRODRUMS_VERSION="${PROJECT_VERSION}"
    SAMPLES_DIR="${CMAKE_SOURCE_DIR}/samples")
target_include_directories(eProDrumsTests PRIVATE "${CMAKE_SOURCE_DIR}/src")
if(DEFINED VCPKG_INSTALLED_DIR AND DEFINED VCPKG_TARGET_TRIPLET)
    target_include_directories(eProDrumsTests PRIVATE "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include/qwt")
    # The plugins are not copied next to the tests
    target_compile_definitions(eProDrumsTests PRIVATE
        QT_PLUGINS_DIR="${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/Qt6/plugins")
endif()

# FakePortMidi.cpp replaces the functions of the library, only its headers are used
get_target_property(PORTMIDI_INCLUDE_DIRS PortMidi::portmidi INTERFACE_INCLUDE_DIRECTORIES)
target_include_directories(eProDrumsTests PRIVATE ${PORTMIDI_INCLUDE_DIRS})

target_link_libraries(eProDrumsTests PRIVATE
    Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets Qt6::Svg Qt6::PrintSupport Qt6::Concurrent
    Boost::filesystem Boost::serialization Boost::thread Boost::chrono Boost::program_options Boost::iostreams
    unofficial::qwt::qwt
)

foreach(TEST_NAME chameleon hihat ignored replay slotchange slots triggers window)
    add_test(NAME ${TEST_NAME} COMMAND eProDrumsTests ${TEST_NAME})
    set_tests_properties(${TEST_NAME} PROPERTIES TIMEOUT 30)
endforeach()
