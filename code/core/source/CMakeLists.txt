target_sources(rero_core
  PRIVATE
    arena_allocator.cpp
    debug.cpp
    frame_allocator.cpp
    renderer.cpp
)

add_subdirectory(os)