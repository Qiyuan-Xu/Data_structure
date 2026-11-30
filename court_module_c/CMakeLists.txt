cmake_minimum_required(VERSION 3.16)
project(CourtModuleC LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(A_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../court_module_a")

function(configure_c_target target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(${target} PRIVATE
                -finput-charset=UTF-8 -fexec-charset=UTF-8)
        endif()
    endif()
endfunction()

add_library(court_search STATIC
    CaseSearch.cpp
    KmpMatcher.cpp
    CauseTrie.cpp
    AhoCorasick.cpp
    AdvancedSearch.cpp
    "${A_DIR}/CsvLoader.cpp"
)
target_include_directories(court_search PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${A_DIR}"
)
configure_c_target(court_search)

add_executable(module_c_demo examples/Demo.cpp)
target_link_libraries(module_c_demo PRIVATE court_search)
configure_c_target(module_c_demo)

add_executable(module_c_tests tests/TestModuleC.cpp)
target_link_libraries(module_c_tests PRIVATE court_search)
configure_c_target(module_c_tests)

add_executable(module_c_validate tests/ValidateRealData.cpp)
target_link_libraries(module_c_validate PRIVATE court_search)
configure_c_target(module_c_validate)

add_executable(module_c_advanced_tests tests/TestAdvanced.cpp)
target_link_libraries(module_c_advanced_tests PRIVATE court_search)
configure_c_target(module_c_advanced_tests)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME module_c_small_cases
        COMMAND module_c_tests "${A_DIR}/examples/sample.csv")
    add_test(NAME module_c_advanced
        COMMAND module_c_advanced_tests)
endif()
