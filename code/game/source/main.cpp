/**
 * Source code for the 2D platformer Rero-tan's Big Day Out
 * Copyright (C) 2026 Selina H.

 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <core/os/opengl_context.hpp>
#include <core/os/window.hpp>

#include <core/debug.hpp>
#include <core/frame_allocator.hpp>
#include <core/logging.hpp>
#include <core/renderer.hpp>

#include <glad/gl.h>

struct Triangle_Vertex {
  float x, y, z;
  float r, g, b;
};

class Triangle_Writer {
private:
  core::Buffer_Writer<Triangle_Vertex, std::uint16_t> writer_;

  explicit Triangle_Writer(core::Buffer_Writer<Triangle_Vertex, std::uint16_t> &&writer) noexcept
    : writer_{std::move(writer)}
  {

  }

public:
  static auto begin(core::Vertex_Buffer &buffer) noexcept -> std::optional<Triangle_Writer> {
    if (auto writer = buffer.begin<Triangle_Vertex, std::uint16_t>()) {
      return Triangle_Writer{std::move(*writer)};
    }

    return std::nullopt;
  }

  auto push_quad(float x, float y, float w, float h, float z, float r, float g, float b) noexcept -> bool {
    if (writer_.remaining_vertices() < 4zu or writer_.remaining_elements() < 6zu) {
      return false;
    }

    const auto base = writer_.current_base();

    const Triangle_Vertex vertices[] = {
      {x,     y,     z, r, g, b},
      {x + w, y,     z, r, g, b},
      {x + w, y + h, z, r, g, b},
      {x,     y + h, z, r, g, b},
    };
    writer_.push_vertices(vertices);

    const std::uint16_t elements[] = {
      static_cast<std::uint16_t>(base + 0u),
      static_cast<std::uint16_t>(base + 1u),
      static_cast<std::uint16_t>(base + 2u),
      static_cast<std::uint16_t>(base + 2u),
      static_cast<std::uint16_t>(base + 3u),
      static_cast<std::uint16_t>(base + 0u),
    };
    writer_.push_elements(elements);

    return true;
  }
};

static auto create_test_shader() -> GLuint {
  const char *vertex_src = R"(
    #version 460 core

    layout (location = 0) in vec3 a_pos;
    layout (location = 1) in vec3 a_colour;

    out vec3 v_colour;

    void main() {
      gl_Position = vec4(a_pos, 1.0);
      v_colour = a_colour;
    }
  )";

  const char *fragment_src = R"(
    #version 460 core

    in vec3 v_colour;
    out vec4 frag_colour;

    void main() {
      frag_colour = vec4(v_colour, 1.0);
    }
  )";

  auto compile = [](GLenum type, const char *src) -> GLuint {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);

    if (not ok) {
      char log[512];
      glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
      core::log::error("Shader compilation error: {}", log);
    }

    return shader;
  };

  GLuint vs = compile(GL_VERTEX_SHADER, vertex_src);
  GLuint fs = compile(GL_FRAGMENT_SHADER, fragment_src);

  GLuint program = glCreateProgram();
  glAttachShader(program, vs);
  glAttachShader(program, fs);
  glLinkProgram(program);

  GLint ok = 0;
  glGetProgramiv(program, GL_LINK_STATUS, &ok);
  
  if (not ok) {
    char log[512];
    glGetProgramInfoLog(program, sizeof(log), nullptr, log);
    core::log::error("Shader linking error: {}", log);
  }

  glDeleteShader(vs);
  glDeleteShader(fs);

  return program;
}

auto run() -> bool {
  auto window_result = core::os::Window::create({
    .title     = "Rero-tan's Big Day Out",
    .width     = 1920u,
    .height    = 1080u,
    .resizable = true
  });

  if (not window_result) {
    core::log::fatal("Failed to create window: {}", window_result.error().error_code);
    return false;
  }

  auto &window = *window_result;

  auto gl_context_result = core::os::OpenGL_Context::create(window, {
    .version_major = 4,
    .version_minor = 6,
    .enable_vsync  = true,
    .enable_debug  = false
  });

  if (not gl_context_result) {
    core::log::fatal("Failed to create OpenGL context: {}", gl_context_result.error().error_code);
    return false;
  }

  auto &gl_context = *gl_context_result;

  if (not ::gladLoadGL(reinterpret_cast<::GLADloadfunc>(core::os::OpenGL_Context::load_proc_address))) {
    core::log::fatal("Failed to load GLAD");
    return false;
  }

  const core::Vertex_Attribute_Description description[] = {
    {
      .slot = core::Vertex_Attribute_Slot::SLOT_0,
      .type = core::Vertex_Attribute_Type::FLOAT,
      .size = 3,
      .offset = offsetof(Triangle_Vertex, x),
      .is_normalised = false
    },
    {
      .slot = core::Vertex_Attribute_Slot::SLOT_1,
      .type = core::Vertex_Attribute_Type::FLOAT,
      .size = 3,
      .offset = offsetof(Triangle_Vertex, r),
      .is_normalised = false
    }
  };

  auto buffer  = core::Vertex_Buffer{sizeof(Triangle_Vertex), 1024 * 1024, 3, description};
  auto program = create_test_shader();

  auto running = true;
  while (running) {
    for (const core::os::Window_Event &event : window.poll_events()) {
      std::visit([&](const auto &e) {
        using Event_Type = std::decay_t<decltype(e)>;

        if constexpr (std::is_same_v<Event_Type, core::os::Window_Quit_Event>) {
          running = false;
        }
      }, event);
    }

    glClearColor(1.0f, 0.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (auto writer = Triangle_Writer::begin(buffer)) {
      writer->push_quad(-0.5f, -0.5f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f); // centered red square
      writer->push_quad( 0.0f,  0.0f, 0.4f, 0.4f, 0.0f, 0.0f, 1.0f, 0.0f); // smaller green square
    }

    glUseProgram(program);

    buffer.draw();

    gl_context.swap_buffers();

    core::frame_allocator().reset();
  }

  const auto memory_metrics_snapshot = core::generate_memory_metrics_snapshot();
  core::log::info("Memory metrics snapshot:");
  core::log::info("  total_allocation_count: {}", memory_metrics_snapshot.total_allocation_count);
  core::log::info("  live_allocation_count: {}", memory_metrics_snapshot.live_allocation_count);
  core::log::info("  total_allocated_bytes: {}", memory_metrics_snapshot.total_allocated_bytes);
  core::log::info("  live_allocated_bytes: {}", memory_metrics_snapshot.live_allocated_bytes);

  return true;
}

auto main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) -> int {
  bool success = run();
  return success ? EXIT_SUCCESS : EXIT_FAILURE;
}