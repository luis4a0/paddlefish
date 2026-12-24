cmake_minimum_required(VERSION 3.16)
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

add_executable(util util.cpp)
target_link_libraries(util paddlefish)
add_test(NAME util COMMAND util)

add_executable(flate flate.cpp)
target_link_libraries(flate paddlefish)
add_test(NAME flate COMMAND flate)

add_executable(text text.cpp)
target_link_libraries(text paddlefish)
add_test(NAME text COMMAND text)

add_executable(graphics_state graphics_state.cpp)
target_link_libraries(graphics_state paddlefish)
add_test(NAME graphics_state COMMAND graphics_state)

add_executable(color_profile color_profile.cpp)
target_link_libraries(color_profile paddlefish)
add_test(NAME color_profile COMMAND color_profile)

add_executable(page page.cpp)
target_link_libraries(page paddlefish)
add_test(NAME page COMMAND page)

add_executable(document document.cpp)
target_link_libraries(document paddlefish)
add_test(NAME document COMMAND document)

add_executable(image image.cpp)
target_link_libraries(image paddlefish)
target_compile_definitions(image PRIVATE PADDLEFISH_TEST_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources")
if(PADDLEFISH_USE_STB_IMAGE)
    target_compile_definitions(image PRIVATE PADDLEFISH_USE_STB_IMAGE)
endif()
add_test(NAME image COMMAND image)

add_executable(document_integration document_integration.cpp)
target_link_libraries(document_integration paddlefish)
target_compile_definitions(document_integration PRIVATE
                           PADDLEFISH_TEST_FONT="${PADDLEFISH_TEST_FONT}")
if(PADDLEFISH_USE_STB_TRUETYPE)
    target_compile_definitions(document_integration PRIVATE PADDLEFISH_USE_STB_TRUETYPE)
    target_include_directories(document_integration PRIVATE ${CMAKE_SOURCE_DIR}/3rd-party/stb)
endif()
add_test(NAME document_integration COMMAND document_integration)

add_executable(page_drawing page_drawing.cpp)
target_link_libraries(page_drawing paddlefish)
add_test(NAME page_drawing COMMAND page_drawing)

add_executable(image_stream image_stream.cpp)
target_link_libraries(image_stream paddlefish)
add_test(NAME image_stream COMMAND image_stream)

add_executable(lowlevel lowlevel.cpp)
target_link_libraries(lowlevel paddlefish)
target_compile_definitions(lowlevel PRIVATE
                           PADDLEFISH_TEST_FONT="${PADDLEFISH_TEST_FONT}")
if(PADDLEFISH_USE_STB_TRUETYPE)
    target_compile_definitions(lowlevel PRIVATE PADDLEFISH_USE_STB_TRUETYPE)
    target_include_directories(lowlevel PRIVATE ${CMAKE_SOURCE_DIR}/3rd-party/stb)
endif()
add_test(NAME lowlevel COMMAND lowlevel)

add_executable(error_paths error_paths.cpp)
target_link_libraries(error_paths paddlefish)
add_test(NAME error_paths COMMAND error_paths)

if(PADDLEFISH_USE_STB_TRUETYPE)
    if(NOT EXISTS "${PADDLEFISH_TEST_FONT}")
        message(FATAL_ERROR
                "Open Sans font not found. Run: git submodule update --init --recursive")
    endif()

    add_paddlefish_test(font_name)
    add_paddlefish_test(truetype)
endif(PADDLEFISH_USE_STB_TRUETYPE)

# The library defines PADDLEFISH_USE_ZLIB privately, but several tests guard
# their compression checks with that macro; propagate it to those targets so
# zlib-enabled builds actually exercise them.
if(PADDLEFISH_USE_ZLIB)
    find_package(ZLIB REQUIRED)
    foreach(paddlefish_test IN ITEMS flate image_stream lowlevel error_paths truetype)
        if(TARGET ${paddlefish_test})
            target_compile_definitions(${paddlefish_test} PRIVATE PADDLEFISH_USE_ZLIB)
            target_include_directories(${paddlefish_test} PRIVATE ${ZLIB_INCLUDE_DIRS})
            target_link_libraries(${paddlefish_test} ZLIB::ZLIB)
        endif()
    endforeach()
endif()

# Smoke-test the generated install tree from a separate consumer project.
if(CMAKE_CONFIGURATION_TYPES)
    set(_paddlefish_multi_config ON)
else()
    set(_paddlefish_multi_config OFF)
endif()

add_test(NAME install_tree_consumer
    COMMAND ${CMAKE_COMMAND}
        -DPADDLEFISH_BINARY_DIR=${CMAKE_BINARY_DIR}
        -DCMAKE_BUILD_TYPE=$<CONFIG>
        -DPADDLEFISH_MULTI_CONFIG=${_paddlefish_multi_config}
        -DPADDLEFISH_EXE_SUFFIX=${CMAKE_EXECUTABLE_SUFFIX}
        -DPADDLEFISH_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}
        -DPADDLEFISH_CXX_FLAGS=${CMAKE_CXX_FLAGS}
        -DPADDLEFISH_EXE_LINKER_FLAGS=${CMAKE_EXE_LINKER_FLAGS}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/install_tree_consumer.cmake)

