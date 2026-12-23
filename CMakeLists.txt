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

    foreach(test_name IN ITEMS idle start pause resume reset expiry delayed restart zero_duration countdown)
        add_test(NAME timer.${test_name} COMMAND timer_tests ${test_name})
    endforeach()
endif()

option(RICEOS_BUILD_SIMULATOR "Build the SDL desktop simulator" OFF)
option(RICEOS_BUILD_JOGGLER "Build the Linux framebuffer and touchscreen application" OFF)
if(RICEOS_BUILD_SIMULATOR AND RICEOS_BUILD_JOGGLER)
    message(FATAL_ERROR "Use separate build directories for the simulator and Joggler")
endif()

if(RICEOS_BUILD_SIMULATOR OR RICEOS_BUILD_JOGGLER)
    find_package(SDL2 CONFIG REQUIRED)
    include(FetchContent)
    set(LV_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/lv_conf.h")
    set(LV_CONF_BUILD_DISABLE_EXAMPLES ON)
    set(LV_CONF_BUILD_DISABLE_DEMOS ON)
    set(LV_CONF_BUILD_DISABLE_THORVG_INTERNAL ON)

    FetchContent_Declare(lvgl
        GIT_REPOSITORY https://github.com/lvgl/lvgl.git
        GIT_TAG 7f07a129e8d77f4984fff8e623fd5be18ff42e74 # v9.2.2
    )
    FetchContent_MakeAvailable(lvgl)

    # Embed the same outline font LVGL uses for its built-in Montserrat sizes.
    # The application can then be launched from any working directory.
    file(READ "${lvgl_SOURCE_DIR}/scripts/built_in_font/Montserrat-Medium.ttf" font_hex HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," font_bytes "${font_hex}")
    file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/montserrat.inc" CONTENT "@font_bytes@" @ONLY)

    if(RICEOS_BUILD_SIMULATOR)
        target_compile_definitions(lvgl PUBLIC LV_USE_SDL=1)
        target_link_libraries(lvgl PRIVATE SDL2::SDL2)
        add_executable(riceos_simulator src/platform/desktop.cpp)
        set(frontend riceos_simulator)
    else()
        target_compile_definitions(lvgl PUBLIC LV_USE_LINUX_FBDEV=1 LV_USE_EVDEV=1)
        add_executable(riceos_joggler src/platform/joggler.cpp)
        set(frontend riceos_joggler)
    endif()

    target_sources(${frontend} PRIVATE src/apps/timer_screen.cpp)
    target_include_directories(${frontend} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    target_link_libraries(${frontend} PRIVATE riceos_core lvgl::lvgl SDL2::SDL2)
    set_target_properties(${frontend} PROPERTIES CXX_EXTENSIONS OFF)
endif()
