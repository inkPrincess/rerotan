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

#include <gtest/gtest.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <new>
#include <span>
#include <utility>
#include <vector>

namespace {
  struct Dtor_Tracker {
    int id;
    std::vector<int> *log;

    Dtor_Tracker(int id_val, std::vector<int> *log_ptr) noexcept
      : id{id_val}
      , log{log_ptr} 
    {

    }

    ~Dtor_Tracker() noexcept {
      if (log != nullptr) {
        log->push_back(id);
      }
    }
  };

  struct alignas(64) Over_Aligned {
    std::uint64_t data[8];
    int value;

    explicit Over_Aligned(int v) noexcept
      : value{v} 
    {

    }
  };

  struct Array_Item {
    static inline int live_count = 0;
    int value = 42;

    Array_Item() noexcept { 
      ++live_count; 
    }
    
    ~Array_Item() noexcept { 
      --live_count; 
    }
  };
} // namespace

TEST(ArenaAllocatorTest, ConstructionReservesAtLeastOnePage) {
  auto arena = core::Arena_Allocator{1};

  EXPECT_EQ(arena.bytes_used(), 0zu);
  EXPECT_GE(arena.bytes_reserved(), core::os::page_size());
}

TEST(ArenaAllocatorTest, AllocateSizeRespectsAlignment) {
  auto arena = core::Arena_Allocator{64 * 1024};

  void  *p1 = arena.allocate_size(1zu, 1zu);
  void  *p8 = arena.allocate_size(4zu, 8zu);
  void *p64 = arena.allocate_size(16zu, 64zu);

  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p8) % 8, 0uz);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p64) % 64, 0uz);
  EXPECT_GT(reinterpret_cast<std::uintptr_t>(p8), reinterpret_cast<std::uintptr_t>(p1));
  EXPECT_GT(reinterpret_cast<std::uintptr_t>(p64), reinterpret_cast<std::uintptr_t>(p8));
}

TEST(ArenaAllocatorTest, CommitsAcrossMultiplePagesCleanly) {
  const std::size_t page_size = core::os::page_size();
  auto arena = core::Arena_Allocator{page_size * 8};

  const std::size_t total_bytes = page_size * 4;
  auto *buffer = static_cast<std::byte *>(arena.allocate_size(total_bytes, 16));

  for (std::size_t i = 0; i < total_bytes; ++i) {
    buffer[i] = static_cast<std::byte>(i & 0xFF);
  }

  EXPECT_EQ(buffer[0], std::byte{0x00});
  EXPECT_EQ(buffer[page_size * 3 + 17], static_cast<std::byte>((page_size * 3 + 17) & 0xFF));
  EXPECT_GE(arena.bytes_used(), total_bytes);
}

TEST(ArenaAllocatorTest, ThrowsBadAllocWhenReservationExceeded) {
  const std::size_t page_size = core::os::page_size();
  auto arena = core::Arena_Allocator{page_size};

  [[maybe_unused]] void *ok = arena.allocate_size(page_size / 2, 16);

  EXPECT_THROW({ [[maybe_unused]] void *fail = arena.allocate_size(page_size, 16); }, std::bad_alloc);
  EXPECT_EQ(arena.bytes_used(), page_size / 2);
}

TEST(ArenaAllocatorTest, CreateTrivialAndOverAlignedObjects) {
  auto arena = core::Arena_Allocator{64 * 1024};

  int *a = arena.create<int>(123);
  ASSERT_NE(a, nullptr);
  EXPECT_EQ(*a, 123);

  Over_Aligned *b = arena.create<Over_Aligned>(999);
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(b->value, 999);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(b) % alignof(Over_Aligned), 0uz);
}

TEST(ArenaAllocatorTest, DestructorsRunInLifoOrderOnDestruction) {
  auto dtor_order = std::vector<int>{};

  {
    auto arena = core::Arena_Allocator{64 * 1024};
    [[maybe_unused]] auto *first  = arena.create<Dtor_Tracker>(1, &dtor_order);
    [[maybe_unused]] auto *second = arena.create<Dtor_Tracker>(2, &dtor_order);
    [[maybe_unused]] auto *third  = arena.create<Dtor_Tracker>(3, &dtor_order);

    EXPECT_TRUE(dtor_order.empty());
  }

  const auto expected = std::vector<int>{3, 2, 1};
  EXPECT_EQ(dtor_order, expected);
}

TEST(ArenaAllocatorTest, CreateArrayReturnsSpanAndDestroysAllElements) {
  Array_Item::live_count = 0zu;

  {
    auto arena = core::Arena_Allocator{64 * 1024};

    std::span<Array_Item> items = arena.create_n<Array_Item>(5);
    ASSERT_EQ(items.size(), 5zu);
    EXPECT_EQ(Array_Item::live_count, 5);

    for (std::size_t i = 0zu; i < items.size(); ++i) {
      EXPECT_EQ(items[i].value, 42);
      items[i].value = static_cast<int>(i * 10);
    }

    EXPECT_EQ(items[3].value, 30);
  }

  EXPECT_EQ(Array_Item::live_count, 0);
}

TEST(ArenaAllocatorTest, MarkAndRollbackRewindsMemoryAndDestructors) {
  auto dtor_order = std::vector<int>{};
  auto arena = core::Arena_Allocator{64 * 1024};

  [[maybe_unused]] auto *persistent = arena.create<Dtor_Tracker>(1, &dtor_order);
  const auto mark_a = arena.save_mark();
  const std::size_t used_at_a  = arena.bytes_used();

  [[maybe_unused]] auto *temp_1 = arena.create<Dtor_Tracker>(2, &dtor_order);
  const auto mark_b = arena.save_mark();

  [[maybe_unused]] auto *temp_2 = arena.create<Dtor_Tracker>(3, &dtor_order);
  [[maybe_unused]] auto *temp_3 = arena.create<Dtor_Tracker>(4, &dtor_order);

  // Roll back inner scratch scope (mark_b)
  arena.rollback_to(mark_b);
  EXPECT_EQ(dtor_order, (std::vector<int>{4, 3}));

  // Allocate again after partial rollback
  [[maybe_unused]] auto *temp_4 = arena.create<Dtor_Tracker>(5, &dtor_order);

  // Roll back outer scratch scope (mark_a)
  arena.rollback_to(mark_a);
  EXPECT_EQ(dtor_order, (std::vector<int>{4, 3, 5, 2}));
  EXPECT_EQ(arena.bytes_used(), used_at_a);

  // Persistent object (#1) is still alive until reset/destruction
  arena.reset();
  EXPECT_EQ(dtor_order, (std::vector<int>{4, 3, 5, 2, 1}));
  EXPECT_EQ(arena.bytes_used(), 0uz);
}

TEST(ArenaAllocatorTest, RollbackWithDecommitAllowsReallocation) {
  const std::size_t page = core::os::page_size();
  auto arena = core::Arena_Allocator{page * 8};

  const auto mark = arena.save_mark();

  auto *first_pass = static_cast<std::byte *>(arena.allocate_size(page * 4, 16));
  first_pass[page * 3] = std::byte{0xAB};

  arena.rollback_to(mark, /*decommit_pages=*/true);
  EXPECT_EQ(arena.bytes_used(), 0uz);

  // Re-allocating over previously decommitted pages must re-commit them cleanly
  auto *second_pass = static_cast<std::byte *>(arena.allocate_size(page * 4, 16));
  second_pass[page * 3] = std::byte{0xCD};
  EXPECT_EQ(second_pass[page * 3], std::byte{0xCD});
}

TEST(ArenaAllocatorTest, MoveConstructionAndMoveAssignmentTransferOwnership) {
  auto dtor_order = std::vector<int>{};

  {
    auto source = core::Arena_Allocator{64 * 1024};
    [[maybe_unused]] auto *obj1 = source.create<Dtor_Tracker>(10, &dtor_order);
    const std::size_t used = source.bytes_used();

    auto moved_constructed = std::move(source);
    EXPECT_EQ(source.bytes_used(), 0uz);
    EXPECT_EQ(source.bytes_reserved(), 0uz);
    EXPECT_EQ(moved_constructed.bytes_used(), used);
    EXPECT_TRUE(dtor_order.empty());

    auto move_assigned = core::Arena_Allocator{64 * 1024};
    [[maybe_unused]] auto *obj2 = move_assigned.create<Dtor_Tracker>(99, &dtor_order);

    // Move assignment must destroy existing objects in target (#99) before taking ownership
    move_assigned = std::move(moved_constructed);
    EXPECT_EQ(dtor_order, (std::vector<int>{99}));
    EXPECT_EQ(moved_constructed.bytes_used(), 0uz);
    EXPECT_EQ(move_assigned.bytes_used(), used);
  }

  // Remaining object (#10) destroyed when move_assigned goes out of scope
  EXPECT_EQ(dtor_order, (std::vector<int>{99, 10}));
}