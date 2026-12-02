cmake_minimum_required(VERSION 3.9)
project(paddlefish_tests LANGUAGES CXX)

set(PADDLEFISH_TEST_FONT
    "${CMAKE_SOURCE_DIR}/3rd-party/opensans/fonts/ttf/OpenSans-Regular.ttf")

if(PADDLEFISH_USE_STB_TRUETYPE)
    if(NOT EXISTS "${PADDLEFISH_TEST_FONT}")
        message(FATAL_ERROR
                "Open Sans font not found. Run: git submodule update --init --recursive")
    endif()

    add_executable(font_name font_name.cpp)
    target_link_libraries(font_name paddlefish)
    target_compile_definitions(font_name PRIVATE
                               PADDLEFISH_USE_STB_TRUETYPE
                               PADDLEFISH_TEST_FONT="${PADDLEFISH_TEST_FONT}")
    target_include_directories(font_name PRIVATE ${CMAKE_SOURCE_DIR}/3rd-party/stb)

    add_test(NAME font_name COMMAND font_name)
endif(PADDLEFISH_USE_STB_TRUETYPE)
