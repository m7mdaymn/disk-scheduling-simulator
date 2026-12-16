cmake_minimum_required(VERSION 3.16)
project(DiskSchedulingSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# Everything except main.cpp is a library shared by the program and the tests.
file(GLOB_RECURSE DISKSIM_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM DISKSIM_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)

add_library(disksim_core STATIC ${DISKSIM_SOURCES})
target_include_directories(disksim_core PUBLIC include)

add_executable(disksim src/main.cpp)
target_link_libraries(disksim PRIVATE disksim_core)

add_executable(disksim_tests tests/TestMain.cpp tests/CoreTests.cpp tests/MlTests.cpp)
target_link_libraries(disksim_tests PRIVATE disksim_core)
target_compile_definitions(disksim_tests PRIVATE DISKSIM_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")

enable_testing()
add_test(NAME unit_tests COMMAND disksim_tests)
