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

#include <core/os/window.hpp>
#include <core/debug.hpp>
#include <core/frame_allocator.hpp>
#include <core/logging.hpp>

#include <vector> // @temp

auto main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) -> int {
  core::log::debug("Hello world!");
  core::log::info("Hello world!");
  core::log::warn("Hello world!");
  core::log::error("Hello world!");
  core::log::fatal("Hello world!");

  // @temp: just making sure the metrics work properly
  auto ints = std::vector<int>{1, 2, 3, 4};
  for (auto i = 0; i < 30; i++) {
    ints.push_back(i);
  }

  auto window_result = core::os::Window::create({
    .title     = "Rero-tan's Big Day Out",
    .width     = 1920u,
    .height    = 1080u,
    .resizable = true
  });

  if (not window_result) {
    core::log::fatal("Failed to create window: {}", window_result.error().error_code);
    return EXIT_FAILURE;
  }

  auto window  = std::move(*window_result);
  auto running = true;

  while (running) {
    for (const auto &event : window.poll_events()) {
      std::visit([&](const auto &e) {
        using Event_Type = std::decay_t<decltype(e)>;

        if constexpr (std::is_same_v<Event_Type, core::os::Window_Quit_Event>) {
          running = false;
        } 
        else if constexpr (std::is_same_v<Event_Type, core::os::Window_Resize_Event>) {
          // ...
        }
      }, event);
    }

    core::frame_allocator().reset();
  }

  const auto memory_metrics_snapshot = core::generate_memory_metrics_snapshot();
  core::log::info("Memory metrics snapshot:");
  core::log::info("  total_allocation_count: {}", memory_metrics_snapshot.total_allocation_count);
  core::log::info("  live_allocation_count: {}", memory_metrics_snapshot.live_allocation_count);
  core::log::info("  total_allocated_bytes: {}", memory_metrics_snapshot.total_allocated_bytes);
  core::log::info("  live_allocated_bytes: {}", memory_metrics_snapshot.live_allocated_bytes);
  
  return 0;
}