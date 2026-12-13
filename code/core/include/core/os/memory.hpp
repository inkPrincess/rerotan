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

#include <cstddef>

namespace core::os {
  [[nodiscard]] auto page_size() noexcept -> std::size_t;

  [[nodiscard]] auto reserve_memory(std::size_t bytes) noexcept -> std::byte *;
  [[nodiscard]] auto commit_memory(void *address, std::size_t bytes) noexcept -> bool;

  auto release_memory(void *address, std::size_t bytes) noexcept -> void;
  auto decommit_memory(void *address, std::size_t bytes) noexcept -> void;

  [[nodiscard]] auto heap_alloc(std::size_t bytes) noexcept -> void *;
  [[nodiscard]] auto heap_realloc(void *pointer, std::size_t bytes) noexcept -> void *;
  [[nodiscard]] auto heap_size(const void *pointer) noexcept -> std::size_t;
  auto heap_free(void *pointer) noexcept -> void;

  [[nodiscard]] auto default_heap_alignment() noexcept -> std::size_t;
} // namespace core::os