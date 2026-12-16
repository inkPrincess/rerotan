/**
- Source code for the 2D platformer Rero-tan's Big Day Out
- Copyright (C) 2026 Selina H.

- This program is free software: you can redistribute it and/or modify
- it under the terms of the GNU General Public License as published by
- the Free Software Foundation, either version 3 of the License, or
- (at your option) any later version.

- This program is distributed in the hope that it will be useful,
- but WITHOUT ANY WARRANTY; without even the implied warranty of
- MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
- GNU General Public License for more details.

- You should have received a copy of the GNU General Public License
- along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <core/os/memory.hpp>
#include <core/arena_allocator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <new>
#include <span>
#include <utility>
#include <vector>

namespace {
  struct Dtor_Tracker {
    int               id;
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
    std::uint64_t data[8]{};
    int           value;

    explicit Over_Aligned(int v) noexcept
      : value{v}
    {

    }
  };

  struct Array_Item {
    static inline int live_count = 0;

    int value{42};

    Array_Item() noexcept { ++live_count; }
    ~Array_Item() noexcept { --live_count; }
  };
} // namespace

TEST(ArenaAllocatorTest, ConstructionReservesAtLeastOnePage) {
  core::Arena_Allocator arena{1zu};

  EXPECT_EQ(arena.bytes_used(), 0zu);
  EXPECT_GE(arena.bytes_reserved(), core::os::page_size());
}

TEST(ArenaAllocatorTest, AllocateSizeRespectsAlignment) {
  core::Arena_Allocator arena{64zu * 1024zu};

  void *p1  = arena.allocate_size(1zu, 1zu);
  void *p8  = arena.allocate_size(4zu, 8zu);
  void *p64 = arena.allocate_size(16zu, 64zu);

  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p8) % 8zu, 0zu);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(p64) % 64zu, 0zu);
  EXPECT_GT(reinterpret_cast<std::uintptr_t>(p8), reinterpret_cast<std::uintptr_t>(p1));
  EXPECT_GT(reinterpret_cast<std::uintptr_t>(p64), reinterpret_cast<std::uintptr_t>(p8));
}

TEST(ArenaAllocatorTest, CommitsAcrossMultiplePagesCleanly) {
  const std::size_t     page = core::os::page_size();
  core::Arena_Allocator arena{page * 8zu};

  const std::size_t total_bytes = page * 4zu;
  auto             *buffer      = static_cast<std::byte *>(arena.allocate_size(total_bytes, 16zu));

  for (std::size_t i = 0zu; i < total_bytes; ++i) {
    buffer[i] = static_cast<std::byte>(i & 0xFFu);
  }

  EXPECT_EQ(buffer[0zu], std::byte{0x00});
  EXPECT_EQ(buffer[page * 3zu + 17zu], static_cast<std::byte>((page * 3zu + 17zu) & 0xFFu));
  EXPECT_GE(arena.bytes_used(), total_bytes);
}

TEST(ArenaAllocatorTest, ThrowsBadAllocWhenReservationExceeded) {
  const std::size_t     page = core::os::page_size();
  core::Arena_Allocator arena{page};

  [[maybe_unused]] void *ok = arena.allocate_size(page / 2zu, 16zu);

  EXPECT_THROW(
    { [[maybe_unused]] void *fail = arena.allocate_size(page, 16zu); },
    std::bad_alloc
  );

  EXPECT_EQ(arena.bytes_used(), page / 2zu);
}

TEST(ArenaAllocatorTest, CreateTrivialAndOverAlignedObjects) {
  core::Arena_Allocator arena{64zu * 1024zu};

  int          *a = arena.create<int>(123);
  Over_Aligned *b = arena.create<Over_Aligned>(999);

  ASSERT_NE(a, nullptr);
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(*a, 123);
  EXPECT_EQ(b->value, 999);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(b) % alignof(Over_Aligned), 0zu);
}

TEST(ArenaAllocatorTest, DestructorsRunInLifoOrderOnDestruction) {
  std::vector<int> dtor_order;

  {
    core::Arena_Allocator arena{64zu * 1024zu};
    [[maybe_unused]] auto *first  = arena.create<Dtor_Tracker>(1, &dtor_order);
    [[maybe_unused]] auto *second = arena.create<Dtor_Tracker>(2, &dtor_order);
    [[maybe_unused]] auto *third  = arena.create<Dtor_Tracker>(3, &dtor_order);

    EXPECT_TRUE(dtor_order.empty());
  }

  const std::vector<int> expected{3, 2, 1};
  EXPECT_EQ(dtor_order, expected);
}

TEST(ArenaAllocatorTest, CreateNReturnsSpanAndDestroysAllElements) {
  Array_Item::live_count = 0;

  {
    core::Arena_Allocator arena{64zu * 1024zu};

    std::span<int> trivial_items = arena.create_n<int>(8zu);
    ASSERT_EQ(trivial_items.size(), 8zu);
    for (std::size_t i = 0zu; i < trivial_items.size(); ++i) {
      trivial_items[i] = static_cast<int>(i + 1zu);
    }
    EXPECT_EQ(trivial_items[7zu], 8);

    std::span<Array_Item> items = arena.create_n<Array_Item>(5zu);
    ASSERT_EQ(items.size(), 5zu);
    EXPECT_EQ(Array_Item::live_count, 5);

    for (std::size_t i = 0zu; i < items.size(); ++i) {
      EXPECT_EQ(items[i].value, 42);
      items[i].value = static_cast<int>(i * 10zu);
    }

    EXPECT_EQ(items[3zu].value, 30);
  }

  EXPECT_EQ(Array_Item::live_count, 0);
}

TEST(ArenaAllocatorTest, MarkAndRollbackRewindsMemoryAndDestructors) {
  std::vector<int>      dtor_order;
  core::Arena_Allocator arena{64zu * 1024zu};

  [[maybe_unused]] auto *persistent = arena.create<Dtor_Tracker>(1, &dtor_order);
  const auto             mark_a     = arena.save_mark();
  const std::size_t      used_at_a  = arena.bytes_used();

  [[maybe_unused]] auto *temp_1 = arena.create<Dtor_Tracker>(2, &dtor_order);
  const auto             mark_b = arena.save_mark();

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
  EXPECT_EQ(arena.bytes_used(), 0zu);
}

TEST(ArenaAllocatorTest, RollbackWithDecommitAllowsReallocation) {
  const std::size_t     page = core::os::page_size();
  core::Arena_Allocator arena{page * 8zu};

  const auto mark = arena.save_mark();

  auto *first_pass        = static_cast<std::byte *>(arena.allocate_size(page * 4zu, 16zu));
  first_pass[page * 3zu] = std::byte{0xAB};

  arena.rollback_to(mark, /*decommit_pages=*/true);
  EXPECT_EQ(arena.bytes_used(), 0zu);

  // Re-allocating over previously decommitted pages must re-commit them cleanly
  auto *second_pass        = static_cast<std::byte *>(arena.allocate_size(page * 4zu, 16zu));
  second_pass[page * 3zu] = std::byte{0xCD};
  EXPECT_EQ(second_pass[page * 3zu], std::byte{0xCD});
}

TEST(ArenaAllocatorTest, MoveConstructionAndMoveAssignmentTransferOwnership) {
  std::vector<int> dtor_order;

  {
    core::Arena_Allocator source{64zu * 1024zu};
    [[maybe_unused]] auto *obj1 = source.create<Dtor_Tracker>(10, &dtor_order);
    const std::size_t      used = source.bytes_used();

    core::Arena_Allocator moved_constructed{std::move(source)};
    EXPECT_EQ(source.bytes_used(), 0zu);
    EXPECT_EQ(source.bytes_reserved(), 0zu);
    EXPECT_EQ(moved_constructed.bytes_used(), used);
    EXPECT_TRUE(dtor_order.empty());

    core::Arena_Allocator move_assigned{64zu * 1024zu};
    [[maybe_unused]] auto *obj2 = move_assigned.create<Dtor_Tracker>(99, &dtor_order);

    // Move assignment must destroy existing objects in target (#99) before taking ownership
    move_assigned = std::move(moved_constructed);
    EXPECT_EQ(dtor_order, (std::vector<int>{99}));
    EXPECT_EQ(moved_constructed.bytes_used(), 0zu);
    EXPECT_EQ(move_assigned.bytes_used(), used);
  }

  // Remaining object (#10) destroyed when move_assigned goes out of scope
  EXPECT_EQ(dtor_order, (std::vector<int>{99, 10}));
}