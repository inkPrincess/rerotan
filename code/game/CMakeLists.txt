add_executable(rero)

add_subdirectory(source)

target_link_libraries(rero
  PRIVATE
    rero::options
    rero::core
)