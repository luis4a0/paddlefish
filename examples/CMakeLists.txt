cmake_minimum_required(VERSION 3.16)
project(paddlefish_examples LANGUAGES CXX)

set(EXAMPLES basic blank indexed invoice labels pattern)

if (PADDLEFISH_USE_STB_IMAGE)
    list(APPEND EXAMPLES jpeg)
endif (PADDLEFISH_USE_STB_IMAGE)

if (PADDLEFISH_USE_STB_TRUETYPE)
    list(APPEND EXAMPLES ttf)
endif (PADDLEFISH_USE_STB_TRUETYPE)

foreach(EXAMPLE IN LISTS EXAMPLES)
    add_executable(${EXAMPLE} ${EXAMPLE}.cpp)
    target_link_libraries(${EXAMPLE} paddlefish)

    if(NOT WIN32)
        set_target_properties(${EXAMPLE}
                              PROPERTIES
                              INSTALL_RPATH
                              "${CMAKE_INSTALL_PREFIX}/lib")
    endif(NOT WIN32)
endforeach()

# Run the invoice example and check the markers that make it interesting:
# both pages, the COPY watermark and the transparency of its graphics
# state. Only registered when testing is enabled at the top level.
if(PADDLEFISH_BUILD_TESTS)
    add_test(NAME invoice
             COMMAND ${CMAKE_COMMAND}
                     "-DINVOICE_BIN=$<TARGET_FILE:invoice>"
                     "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}"
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/check_invoice.cmake)

    add_test(NAME labels
             COMMAND ${CMAKE_COMMAND}
                     "-DLABELS_BIN=$<TARGET_FILE:labels>"
                     "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}"
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/check_labels.cmake)
endif(PADDLEFISH_BUILD_TESTS)

if (PADDLEFISH_USE_STB_TRUETYPE)
    set(PADDLEFISH_EXAMPLE_FONT
        "${CMAKE_SOURCE_DIR}/3rd-party/opensans/fonts/ttf/OpenSans-Regular.ttf")

    if(NOT EXISTS "${PADDLEFISH_EXAMPLE_FONT}")
        message(FATAL_ERROR
                "Open Sans font not found. Run: git submodule update --init --recursive")
    endif()

    add_custom_command(
        TARGET ttf POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${PADDLEFISH_EXAMPLE_FONT}"
                "$<TARGET_FILE_DIR:ttf>/OpenSans-Regular.ttf"
        COMMENT "Copying Open Sans next to the ttf example")

    install(FILES "${PADDLEFISH_EXAMPLE_FONT}"
            DESTINATION share/paddlefish/examples)
    install(FILES "${CMAKE_SOURCE_DIR}/3rd-party/opensans/OFL.txt"
            DESTINATION share/paddlefish/examples
            RENAME OpenSans-OFL.txt)
endif (PADDLEFISH_USE_STB_TRUETYPE)

install(TARGETS ${EXAMPLES} DESTINATION share/paddlefish/examples)
