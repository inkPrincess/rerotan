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

#include <core/os/memory.hpp>
#include <core/debug.hpp>
#include <core/logging.hpp>

#include <contracts>
#include <memory>
#include <new>
#include <stdexcept>

auto handle_contract_violation(const std::contracts::contract_violation &violation) -> void {
  core::log::print(core::Log_Level::FATAL, "Contract violation: {}", core::Source_Location{violation.location()}, violation.comment());
}

auto operator new(std::size_t count) -> void * {
    auto *pointer = core::os::heap_alloc(count);
    if (pointer == nullptr) {
      throw std::bad_alloc{};
    }

    const auto real_allocation_size = core::os::heap_size(pointer);

    core::memory_metrics.total_allocation_count.fetch_add(1, std::memory_order_relaxed);
    core::memory_metrics.live_allocation_count.fetch_add(1, std::memory_order_relaxed);
    core::memory_metrics.total_allocated_bytes.fetch_add(real_allocation_size, std::memory_order_relaxed);
    core::memory_metrics.live_allocated_bytes.fetch_add(real_allocation_size, std::memory_order_relaxed);

    return pointer;
}

auto operator new[](std::size_t count) -> void * {
  return ::operator new(count);
}

auto operator new(std::size_t count, std::align_val_t al) -> void * {
  const auto alignment = static_cast<std::size_t>(al);
  if (alignment <= core::os::default_heap_alignment()) {
    return ::operator new(count);
  }

  const auto new_size = alignment - 1 + sizeof(void *);

  auto *pointer        = ::operator new(new_size);
  auto *offset_pointer = reinterpret_cast<void *>(reinterpret_cast<char *>(pointer) + sizeof(void *));
  auto size_remaining  = new_size - sizeof(void *);

  auto *aligned_pointer = std::align(alignment, count, offset_pointer, size_remaining);
  if (aligned_pointer == nullptr) {
    ::operator delete(pointer);
    throw std::bad_alloc{};
  }

  *(reinterpret_cast<void **>(aligned_pointer) - 1) = pointer;
  return aligned_pointer;
}

auto operator new[](std::size_t count, std::align_val_t al) -> void * {
  return ::operator new(count, al);
}

auto operator delete(void *pointer) noexcept -> void {
  if (pointer == nullptr) {
    return;
  }

  const auto real_allocation_size = core::os::heap_size(pointer);

  core::memory_metrics.live_allocation_count.fetch_sub(1, std::memory_order_relaxed);
  core::memory_metrics.live_allocated_bytes.fetch_sub(real_allocation_size, std::memory_order_relaxed);

  core::os::heap_free(pointer);
}

auto operator delete[](void *pointer) noexcept -> void {
  ::operator delete(pointer);
}

auto operator delete(void *pointer, [[maybe_unused]] std::size_t) noexcept -> void {
  ::operator delete(pointer);
}

auto operator delete[](void *pointer, [[maybe_unused]] std::size_t) noexcept -> void {
  ::operator delete(pointer);
}

auto operator delete(void *pointer, std::align_val_t al) noexcept -> void {
  if (pointer == nullptr) {
    return;
  }

  const auto alignment = static_cast<std::size_t>(al);
  if (alignment <= core::os::default_heap_alignment()) {
    ::operator delete(pointer);
    return;
  }

  auto *original_pointer = *(reinterpret_cast<void **>(pointer) - 1);
  ::operator delete(original_pointer);
}

auto operator delete(void *pointer, [[maybe_unused]] std::size_t, std::align_val_t al) noexcept -> void {
  ::operator delete(pointer, al);
}

auto operator delete[](void *pointer, std::align_val_t al) noexcept -> void {
  ::operator delete(pointer, al);
}

auto operator delete[](void *pointer, [[maybe_unused]] std::size_t, std::align_val_t al) noexcept -> void {
  ::operator delete(pointer, al);
}