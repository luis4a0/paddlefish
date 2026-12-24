# Verify that an installed Paddlefish package can be consumed from a clean
# project tree, with no source-tree include paths or build-target references.

set(_test_root "${CMAKE_CURRENT_BINARY_DIR}/install-tree-consumer")
file(MAKE_DIRECTORY "${_test_root}")

file(WRITE "${_test_root}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.16)
project(paddlefish_install_consumer LANGUAGES CXX)
find_package(paddlefish CONFIG REQUIRED)
add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE paddlefish::paddlefish)
set_target_properties(consumer PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
]=])

file(WRITE "${_test_root}/main.cpp" [=[
#include <paddlefish/paddlefish.h>
#include <cstdlib>
#include <sstream>
#include <string>

int main()
{
  paddlefish::Document doc;
  doc.get_info().title = "paddlefish install-tree consumer";
  std::ostringstream pdf;
  doc.to_stream(pdf);
  return pdf.str().compare(0, 5, "%PDF-") == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
]=])

set(_install_command "${CMAKE_COMMAND}" --install "${PADDLEFISH_BINARY_DIR}" --prefix "${_test_root}/prefix")
execute_process(COMMAND ${_install_command} RESULT_VARIABLE _result)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "cmake --install failed: ${_result}")
endif()

set(_configure_args
    -S "${_test_root}"
    -B "${_test_root}/build"
    -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
    -DCMAKE_PREFIX_PATH=${_test_root}/prefix)
if(PADDLEFISH_TOOLCHAIN_FILE)
  # Forward the toolchain file (e.g. vcpkg) so find_dependency(ZLIB) in the
  # installed package can locate zlib on platforms where it is not a system
  # library (Windows).
  list(APPEND _configure_args
      "-DCMAKE_TOOLCHAIN_FILE=${PADDLEFISH_TOOLCHAIN_FILE}")
endif()
if(PADDLEFISH_CXX_FLAGS)
  # Forward compiler flags (e.g. -fsanitize=address,undefined) so a consumer
  # of an instrumented build links and runs correctly. Empty in normal builds.
  list(APPEND _configure_args "-DCMAKE_CXX_FLAGS=${PADDLEFISH_CXX_FLAGS}")
endif()
if(PADDLEFISH_EXE_LINKER_FLAGS)
  list(APPEND _configure_args
      "-DCMAKE_EXE_LINKER_FLAGS=${PADDLEFISH_EXE_LINKER_FLAGS}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" ${_configure_args}
  RESULT_VARIABLE _result)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "consumer configure failed: ${_result}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" --build "${_test_root}/build"
      --config "${CMAKE_BUILD_TYPE}" --parallel 2
  RESULT_VARIABLE _result)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "consumer build failed: ${_result}")
endif()

set(_consumer_exe "${_test_root}/build/consumer${PADDLEFISH_EXE_SUFFIX}")
if(PADDLEFISH_MULTI_CONFIG)
  # Multi-config generators put the executable in a config subdirectory.
  set(_consumer_exe
      "${_test_root}/build/${CMAKE_BUILD_TYPE}/consumer${PADDLEFISH_EXE_SUFFIX}")
endif()
get_filename_component(_consumer_dir "${_consumer_exe}" DIRECTORY)

set(_runtime_env)
if(WIN32)
  # DLLs are not found through LD_LIBRARY_PATH; place them next to the exe.
  file(GLOB _dlls "${_test_root}/prefix/bin/*.dll")
  foreach(_dll IN LISTS _dlls)
    execute_process(
      COMMAND "${CMAKE_COMMAND}" -E copy_if_different
          "${_dll}" "${_consumer_dir}")
  endforeach()
elseif(APPLE)
  list(APPEND _runtime_env "DYLD_LIBRARY_PATH=${_test_root}/prefix/lib")
else()
  list(APPEND _runtime_env
      "LD_LIBRARY_PATH=${_test_root}/prefix/lib:${_test_root}/prefix/lib64")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env ${_runtime_env} "${_consumer_exe}"
  RESULT_VARIABLE _result)
if(NOT _result EQUAL 0)
  message(FATAL_ERROR "consumer run failed: ${_result}")
endif()
