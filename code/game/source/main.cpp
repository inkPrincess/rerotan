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

static constexpr char shader_vert_source[] = { 
  #embed "shaders/basic.vert" suffix(, '\0') 
};

static constexpr char shader_frag_source[] = { 
  #embed "shaders/basic.frag" suffix(, '\0') 
};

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
  
  auto asset_arena    = core::Arena_Allocator{16zu * 1024zu * 1024zu};
  auto shader_manager = core::Shader_Manager{asset_arena};

  const auto program = shader_manager.load(core::Shader_Stage::from_embed("shaders/basic.vert", shader_vert_source), core::Shader_Stage::from_embed("shaders/basic.frag", shader_frag_source));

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

    if (auto shader_api = shader_manager.bind(program)) {
      buffer.draw();  
    }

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