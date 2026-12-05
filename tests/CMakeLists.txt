cmake_minimum_required(VERSION 3.9)
project(paddlefish_tests LANGUAGES CXX)

set(PADDLEFISH_TEST_FONT
    "${CMAKE_SOURCE_DIR}/3rd-party/opensans/fonts/ttf/OpenSans-Regular.ttf")

function(add_paddlefish_test TEST_NAME)
    add_executable(${TEST_NAME} ${TEST_NAME}.cpp)
    target_link_libraries(${TEST_NAME} paddlefish)
    target_compile_definitions(${TEST_NAME} PRIVATE
                               PADDLEFISH_TEST_FONT="${PADDLEFISH_TEST_FONT}")
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endfunction()

add_executable(info info.cpp)
target_link_libraries(info paddlefish)
add_test(NAME info COMMAND info)

# The public headers must be usable without the STB include path: STB stays
# entirely inside the library implementation.
add_executable(header_hygiene header_hygiene.cpp)
target_link_libraries(header_hygiene paddlefish)
add_test(NAME header_hygiene COMMAND header_hygiene)

if(PADDLEFISH_USE_STB_TRUETYPE)
    if(NOT EXISTS "${PADDLEFISH_TEST_FONT}")
        message(FATAL_ERROR
                "Open Sans font not found. Run: git submodule update --init --recursive")
    endif()

    add_paddlefish_test(font_name)
    add_paddlefish_test(truetype)
endif(PADDLEFISH_USE_STB_TRUETYPE)
