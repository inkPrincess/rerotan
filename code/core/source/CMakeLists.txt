target_sources(rero_core
  PRIVATE
    arena_allocator.cpp
    frame_allocator.cpp
    debug.cpp
)

add_subdirectory(os)