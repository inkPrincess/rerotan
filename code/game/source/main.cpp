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

#include <glad/gl.h>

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

    glClear(GL_COLOR_BUFFER_BIT);
    glClearColor(1.0f, 0.0f, 1.0f, 1.0f);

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