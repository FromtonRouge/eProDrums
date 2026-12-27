cmake_minimum_required(VERSION 3.21)

project(eProDrums VERSION 2.0.0 LANGUAGES CXX)

add_subdirectory(src)

enable_testing()
add_subdirectory(tests)
add_subdirectory(doc-images)
