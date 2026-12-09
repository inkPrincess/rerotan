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

#include <core/arena_allocator.hpp>

#include <cstdint>
#include <utility>

namespace core {
  auto Arena_Allocator::destroy_until(Destructor *target_tail) noexcept -> void {
    Destructor *current = destructor_tail_;
    while (current != target_tail) {
      Destructor *previous = current->previous;
      current->destructor(current->array, current->array_length);
      current = previous;
    }
    destructor_tail_ = target_tail;
  }

  Arena_Allocator::Arena_Allocator(std::size_t memory_to_reserve_in_bytes)
    : memory_reserved_{align_up(memory_to_reserve_in_bytes, os::page_size())}
    , memory_committed_{0zu}
    , memory_{os::reserve_memory(memory_reserved_)}
    , destructor_tail_{0zu}
  {
    if (memory_ == nullptr) {
      throw std::bad_alloc{};
    }
  }

  Arena_Allocator::~Arena_Allocator() {
    destroy_until(nullptr);
    os::release_memory(memory_, memory_reserved_);
  }

  Arena_Allocator::Arena_Allocator(Arena_Allocator &&other) noexcept
    : memory_reserved_{std::exchange(other.memory_reserved_, 0zu)}
    , memory_committed_{std::exchange(other.memory_committed_, 0zu)}
    , memory_{std::exchange(other.memory_, nullptr)}
    , destructor_tail_{std::exchange(other.destructor_tail_, nullptr)}
  {

  }

  auto Arena_Allocator::operator=(Arena_Allocator &&other) noexcept -> Arena_Allocator & {
    if (this != &other) {
      destroy_until(nullptr);
      os::release_memory(memory_, memory_reserved_);

      memory_reserved_  = std::exchange(other.memory_reserved_, 0zu);
      memory_committed_ = std::exchange(other.memory_committed_, 0zu);
      memory_           = std::exchange(other.memory_, nullptr);
      destructor_tail_  = std::exchange(other.destructor_tail_, nullptr);
    }
    return *this;
  }

  auto Arena_Allocator::allocate_size(std::size_t size_in_bytes, std::size_t alignment_in_bytes) -> void * {
    const std::uintptr_t base    = reinterpret_cast<std::uintptr_t>(memory_);
    const std::uintptr_t current = base + memory_committed_;
    const std::uintptr_t aligned = align_up(current, alignment_in_bytes);

    const std::size_t padding   = aligned - current;
    const std::size_t new_total = memory_committed_ + padding + size_in_bytes;

    if (new_total > memory_reserved_) {
      throw std::bad_alloc{};
    }

    const std::size_t page_size = os::page_size();
    const std::size_t current_limit = align_up(memory_committed_, page_size);
    const std::size_t target_limit  = align_up(new_total, page_size);

    if (target_limit > current_limit) {
      const std::size_t bytes_to_commit = target_limit - current_limit;
      if (not os::commit_memory(memory_ + current_limit, bytes_to_commit)) {
        throw std::bad_alloc{};
      }
    }

    memory_committed_ = new_total;
    return reinterpret_cast<void *>(aligned);
  }

  auto Arena_Allocator::save_mark() const noexcept -> Mark {
    return Mark{this, memory_committed_, destructor_tail_};
  }

  auto Arena_Allocator::rollback_to(Mark mark, bool decommit_pages) noexcept -> void {
    destroy_until(mark.saved_destructor_tail_);

    if (decommit_pages && memory_committed_ > mark.saved_commit_point_) {
      const std::size_t page_size = os::page_size();
      const std::size_t old_limit = align_up(memory_committed_, page_size);
      const std::size_t new_limit = align_up(mark.saved_commit_point_, page_size);

      if (old_limit > new_limit) {
        os::decommit_memory(memory_ + new_limit, old_limit - new_limit);
      }
    }

    memory_committed_ = mark.saved_commit_point_;
  }

  auto Arena_Allocator::reset(bool decommit_pages) noexcept -> void {
    rollback_to(Mark{this, 0zu, nullptr}, decommit_pages);
  }

  auto Arena_Allocator::bytes_reserved() const noexcept -> std::size_t {
    return memory_reserved_;
  }

  auto Arena_Allocator::bytes_used() const noexcept -> std::size_t {
    return memory_committed_;
  }
} // namespace core