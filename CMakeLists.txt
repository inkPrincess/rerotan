cmake_minimum_required(VERSION 4.4)
project(rero VERSION 0.1.0 DESCRIPTION "Rerotan Game" LANGUAGES C CXX)

option(RERO_BUILD_APP           "Build application (exe)"   ${PROJECT_IS_TOP_LEVEL})
option(RERO_BUILD_TESTS         "Build tests"               ${PROJECT_IS_TOP_LEVEL})
option(RERO_WARNINGS_AS_ERRORS  "Treat warnings as errors"  ON)

if(PROJECT_IS_TOP_LEVEL)
  if(RERO_BUILD_TESTS)
    include(CTest)
  endif()
  
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

  foreach(CONFIG_TYPE ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER "${CONFIG_TYPE}" CONFIG_TYPE_UPPER)

    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CONFIG_TYPE_UPPER} "${CMAKE_BINARY_DIR}/bin")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${CONFIG_TYPE_UPPER} "${CMAKE_BINARY_DIR}/bin")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${CONFIG_TYPE_UPPER} "${CMAKE_BINARY_DIR}/bin")
  endforeach()
endif()

include(cmake/dependencies.cmake)
include(cmake/warnings.cmake)

add_library(rero_options INTERFACE)
add_library(rero::options ALIAS rero_options)

target_compile_features(rero_options INTERFACE cxx_std_26)
set_target_properties(rero_options PROPERTIES CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(rero_options 
    INTERFACE 
      -fcontract-evaluation-semantic=enforce 
      -freflection
  )
else()
  message(FATAL_ERROR "This project requires C++26, which is only currently supported by GCC.")
endif()

if(MINGW)
  target_link_libraries(rero_options 
    INTERFACE 
      stdc++exp
  )
endif()

target_link_libraries(rero_options INTERFACE rero_warnings)

add_subdirectory(vendor)
add_subdirectory(code)