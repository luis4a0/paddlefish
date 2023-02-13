cmake_minimum_required(VERSION 3.9)
project(paddlefish_examples LANGUAGES CXX)

if (PADDLEFISH_USE_STB_TRUETYPE)
    add_definitions(-DPADDLEFISH_USE_STB_TRUETYPE)
endif (PADDLEFISH_USE_STB_TRUETYPE)

set(EXAMPLES basic blank indexed pattern ttf)

foreach(EXAMPLE IN LISTS EXAMPLES)
    add_executable(${EXAMPLE} ${EXAMPLE}.cpp)
    target_link_libraries(${EXAMPLE} paddlefish)

    if (PADDLEFISH_USE_STB_TRUETYPE)
        target_include_directories(${EXAMPLE} PRIVATE ${CMAKE_SOURCE_DIR}/3rd-party/stb)
    endif (PADDLEFISH_USE_STB_TRUETYPE)

    if(NOT WIN32)
        set_target_properties(${EXAMPLE}
                              PROPERTIES
                              INSTALL_RPATH
                              "${CMAKE_INSTALL_PREFIX}/lib")
    endif(NOT WIN32)
endforeach()

set(PADDLEFISH_EXAMPLE_FONT
    "${CMAKE_SOURCE_DIR}/3rd-party/opensans/fonts/ttf/OpenSans-Regular.ttf")

if(NOT EXISTS "${PADDLEFISH_EXAMPLE_FONT}")
    message(FATAL_ERROR
            "Open Sans font not found. Run: git submodule update --init --recursive")
endif()

target_compile_definitions(ttf PRIVATE
                           PADDLEFISH_EXAMPLE_FONT="${PADDLEFISH_EXAMPLE_FONT}")

install(TARGETS ${EXAMPLES} DESTINATION share/paddlefish/examples)
