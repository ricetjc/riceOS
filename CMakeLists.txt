cmake_minimum_required(VERSION 3.20)
project(riceOS LANGUAGES CXX)

add_library(riceos_core STATIC src/core/timer.cpp)
target_include_directories(riceos_core PUBLIC src/core)
target_compile_features(riceos_core PUBLIC cxx_std_20)
set_target_properties(riceos_core PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    add_executable(timer_tests tests/timer_tests.cpp)
    target_link_libraries(timer_tests PRIVATE riceos_core)
    set_target_properties(timer_tests PROPERTIES CXX_EXTENSIONS OFF)

    foreach(test_name IN ITEMS idle start pause resume reset expiry delayed restart zero_duration)
        add_test(NAME timer.${test_name} COMMAND timer_tests ${test_name})
    endforeach()
endif()
