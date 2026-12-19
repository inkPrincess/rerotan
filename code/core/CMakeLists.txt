add_library(rero_core STATIC)
add_library(rero::core ALIAS rero_core)

add_subdirectory(source)

target_include_directories(rero_core 
  PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(rero_core 
  PRIVATE 
    rero::options
  PUBLIC
    glad
)

target_compile_options(rero_core PUBLIC "--embed-dir=${CMAKE_SOURCE_DIR}/assets")