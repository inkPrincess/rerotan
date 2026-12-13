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

#pragma once

#include <atomic>
#include <cstddef>

namespace core {
  /** These metrics are primarily here to measure memory allocations that occur from the standard library. This works in tandem with `new` overrides (defined in debug.cpp)
   *  to automatically track any allocations that weren't a result of direct memory requests from the game. The metrics here do not account for e.g. the Arena_Allocator API,
   *  which utilises reserved/committed memory; these allocations are internally tracking more generic heap allocations. (See debug.cpp and memory.hpp for reference.)
   */
  struct Memory_Metrics {
    std::atomic<std::size_t> total_allocation_count;
    std::atomic<std::size_t> live_allocation_count;
    std::atomic<std::size_t> total_allocated_bytes;
    std::atomic<std::size_t> live_allocated_bytes;
  };

  struct Memory_Metrics_Snapshot {
    std::size_t total_allocation_count;
    std::size_t live_allocation_count;
    std::size_t total_allocated_bytes;
    std::size_t live_allocated_bytes;
  };

  constinit inline auto memory_metrics = Memory_Metrics{};

  inline auto generate_memory_metrics_snapshot() noexcept -> Memory_Metrics_Snapshot {
    return Memory_Metrics_Snapshot{
      .total_allocation_count = memory_metrics.total_allocation_count.load(),
      .live_allocation_count  = memory_metrics.live_allocation_count.load(),
      .total_allocated_bytes  = memory_metrics.total_allocated_bytes.load(),
      .live_allocated_bytes   = memory_metrics.live_allocated_bytes.load()
    };
  }
} // namespace core