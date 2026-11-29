cmake_minimum_required(VERSION 3.13)

project(DynamicArray LANGUAGES CXX)

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(CPPUNIT QUIET cppunit)
endif()

if(NOT CPPUNIT_FOUND)
    find_path(CPPUNIT_INCLUDE_DIR cppunit/Test.h)
    find_library(CPPUNIT_LIBRARY NAMES cppunit)
    if(NOT CPPUNIT_INCLUDE_DIR OR NOT CPPUNIT_LIBRARY)
        message(FATAL_ERROR "CppUnit was not found. Install libcppunit-dev.")
    endif()
    set(CPPUNIT_INCLUDE_DIRS ${CPPUNIT_INCLUDE_DIR})
    set(CPPUNIT_LIBRARIES ${CPPUNIT_LIBRARY})
endif()

option(ARRAY_ENABLE_SANITIZERS "Build tests with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_executable(array_tests
    tests/main.cpp
    tests/test_array.cpp
)

target_include_directories(array_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CPPUNIT_INCLUDE_DIRS}
)

target_link_libraries(array_tests PRIVATE ${CPPUNIT_LIBRARIES})

set_target_properties(array_tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(array_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(array_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(ARRAY_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(array_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(array_tests PRIVATE -fsanitize=address,undefined)
endif()

enable_testing()
add_test(NAME array_tests COMMAND array_tests)
