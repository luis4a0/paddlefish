set(PADDLEFISH_SOURCES cid_to_gid.cpp color_profile.cpp
            colorspace_properties.cpp command.cpp custom_object.cpp
            document.cpp file_stream.cpp flate.cpp font.cpp graphics_state.cpp
            image.cpp info.cpp ocg.cpp page.cpp resources_dict.cpp stb_image_impl.cpp
            text.cpp text_state.cpp truetype.cpp util.cpp version.cpp)

add_library(paddlefish ${PADDLEFISH_LIB_TYPE} ${PADDLEFISH_SOURCES})
add_library(paddlefish::paddlefish ALIAS paddlefish)

set_target_properties(paddlefish PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    EXPORT_NAME paddlefish
    OUTPUT_NAME paddlefish)

# On Windows/MSVC, a shared library produces a DLL but only generates the
# import library (.lib) when all symbols are exported. Tests link against
# paddlefish.lib, so enable it here. This has no effect on Linux/macOS.
if(MSVC)
    set_target_properties(paddlefish PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif(MSVC)

target_include_directories(paddlefish
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

if(PADDLEFISH_USE_ZLIB)
    find_package(ZLIB REQUIRED)
    target_compile_definitions(paddlefish PRIVATE PADDLEFISH_USE_ZLIB)
    target_link_libraries(paddlefish PRIVATE ZLIB::ZLIB)
endif(PADDLEFISH_USE_ZLIB)

if(PADDLEFISH_USE_STB_TRUETYPE)
    target_compile_definitions(paddlefish PUBLIC PADDLEFISH_USE_STB_TRUETYPE)
    target_include_directories(paddlefish PRIVATE ${PROJECT_SOURCE_DIR}/3rd-party/stb)
endif(PADDLEFISH_USE_STB_TRUETYPE)

if(PADDLEFISH_USE_STB_IMAGE)
    target_compile_definitions(paddlefish PUBLIC PADDLEFISH_USE_STB_IMAGE)
    target_include_directories(paddlefish PRIVATE ${PROJECT_SOURCE_DIR}/3rd-party/stb)
endif(PADDLEFISH_USE_STB_IMAGE)

if(NOT MSVC)
    target_link_libraries(paddlefish PRIVATE m)
endif(NOT MSVC)
