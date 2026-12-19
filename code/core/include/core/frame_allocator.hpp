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

#include <core/arena_allocator.hpp>
#include <core/container/array.hpp>

#include <cstddef>
#include <type_traits>

namespace core {
  [[nodiscard]] auto frame_allocator() noexcept -> Arena_Allocator &;

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  [[nodiscard]] auto make_frame_array(std::size_t initial_capacity = 0zu) -> Array<Value_Type> {
    return Array<Value_Type>{frame_allocator(), initial_capacity};
  }
} // namespace core