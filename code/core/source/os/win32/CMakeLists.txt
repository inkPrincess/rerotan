target_sources(rero_core
  PRIVATE
    memory.cpp
    opengl_context.cpp
    utility.cpp
    window.cpp
)

target_link_libraries(rero_core PRIVATE user32 gdi32 opengl32)