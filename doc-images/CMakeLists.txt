# Creates the screenshots and the diagrams of the help, not built with the application:
#   cmake --build --preset doc-images
#   build\release\doc-images\Release\eProDrumsDocImages.exe src\doc\images

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets Svg PrintSupport Concurrent Network)
find_package(Boost REQUIRED COMPONENTS filesystem serialization thread chrono program_options iostreams)
find_package(PortMidi CONFIG REQUIRED)
find_package(unofficial-qwt CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(Ogg CONFIG REQUIRED)
find_package(Opus CONFIG REQUIRED)

eprodrums_add_program(eProDrumsDocImages
    Diagrams.cpp
    Diagrams.h
    Screens.cpp
    Screens.h
    main.cpp
)

# Scores of the images which are not in eProDrums
target_compile_definitions(eProDrumsDocImages PRIVATE DOC_IMAGES_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

# The images of the mixer need the sound program, with the drum kit of the tests
if(TARGET eProDrumsSound)
    target_compile_definitions(eProDrumsDocImages PRIVATE SOUND_PROGRAM="$<TARGET_FILE:eProDrumsSound>" TEST_PLUGIN="$<TARGET_FILE:eProDrumsTestPlugin>")
    add_dependencies(eProDrumsDocImages eProDrumsSound eProDrumsTestPlugin)
endif()
