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

#include <core/arena_allocator.hpp>
#include <core/container.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <new>
#include <ranges>
#include <span>
#include <utility>

namespace {
  struct Trivially_Copyable_Event {
    std::uint32_t message;
    std::uint64_t wparam;
    std::int64_t  lparam;
  };

  struct Non_Trivial_Copy_Trivial_Dtor {
    int  value;
    bool was_moved{false};

    explicit Non_Trivial_Copy_Trivial_Dtor(int v) noexcept
      : value{v}
    {

    }

    Non_Trivial_Copy_Trivial_Dtor(const Non_Trivial_Copy_Trivial_Dtor &other) noexcept
      : value{other.value}
      , was_moved{false}
    {

    }

    Non_Trivial_Copy_Trivial_Dtor(Non_Trivial_Copy_Trivial_Dtor &&other) noexcept
      : value{other.value}
      , was_moved{true}
    {

    }

    ~Non_Trivial_Copy_Trivial_Dtor() = default;
  };

  struct alignas(64) Over_Aligned_Element {
    std::uint64_t lanes[8]{};
    int           id;

    explicit Over_Aligned_Element(int id_val) noexcept
      : id{id_val}
    {

    }
  };
} // namespace

TEST(ArrayTest, DefaultConstructedWithZeroCapacityDoesNotAllocate) {
  auto arena = core::Arena_Allocator{64zu * 1024zu};
  auto array = core::Array<int>{arena};

  EXPECT_EQ(array.size(), 0zu);
  EXPECT_EQ(array.capacity(), 0zu);
  EXPECT_TRUE(array.is_empty());
  EXPECT_EQ(array.data(), nullptr);
  EXPECT_EQ(arena.bytes_used(), 0zu);
}

TEST(ArrayTest, InitialCapacityPreallocatesInArena) {
  auto arena = core::Arena_Allocator{64zu * 1024zu};
  auto array = core::Array<int>{arena, 32zu};

  EXPECT_EQ(array.size(), 0zu);
  EXPECT_GE(array.capacity(), 32zu);
  EXPECT_TRUE(array.is_empty());
  EXPECT_NE(array.data(), nullptr);
  EXPECT_GE(arena.bytes_used(), sizeof(int) * 32zu);
}

TEST(ArrayTest, PushBackAndEmplaceBackGrowAndPreserveElements) {
  auto arena  = core::Arena_Allocator{64zu * 1024zu};
  auto events = core::Array<Trivially_Copyable_Event>{arena};

  for (std::uint32_t i = 0u; i < 100u; ++i) {
    auto &ref = events.emplace_back(i, static_cast<std::uint64_t>(i * 10u), static_cast<std::int64_t>(i) - 50);
    EXPECT_EQ(&ref, &events.back());
  }

  const auto extra = Trivially_Copyable_Event{.message = 999u, .wparam = 1234u, .lparam = -42};
  events.push_back(extra);

  ASSERT_EQ(events.size(), 101zu);
  EXPECT_FALSE(events.is_empty());
  EXPECT_GE(events.capacity(), 101zu);

  for (std::size_t i = 0zu; i < 100zu; ++i) {
    EXPECT_EQ(events[i].message, static_cast<std::uint32_t>(i));
    EXPECT_EQ(events[i].wparam, i * 10zu);
    EXPECT_EQ(events[i].lparam, static_cast<std::int64_t>(i) - 50);
  }

  EXPECT_EQ(events[100zu].message, 999u);
  EXPECT_EQ(events[100zu].wparam, 1234u);
  EXPECT_EQ(events[100zu].lparam, -42);
}

TEST(ArrayTest, NonTriviallyCopyableElementsUseMoveDuringGrowth) {
  auto arena = core::Arena_Allocator{64zu * 1024zu};
  auto items = core::Array<Non_Trivial_Copy_Trivial_Dtor>{arena, 16zu};

  for (int i = 0; i < 16; ++i) {
    items.emplace_back(i * 10);
    EXPECT_FALSE(items[static_cast<std::size_t>(i)].was_moved);
  }

  // 17th element exceeds initial 16-element capacity and triggers grow()
  items.emplace_back(160);

  ASSERT_EQ(items.size(), 17zu);
  for (std::size_t i = 0zu; i < 16zu; ++i) {
    EXPECT_EQ(items[i].value, static_cast<int>(i * 10zu));
    EXPECT_TRUE(items[i].was_moved);
  }
  EXPECT_EQ(items[16zu].value, 160);
  EXPECT_FALSE(items[16zu].was_moved);
}

TEST(ArrayTest, OverAlignedElementsMaintainAlignmentAcrossGrowth) {
  auto arena   = core::Arena_Allocator{64zu * 1024zu};
  auto aligned = core::Array<Over_Aligned_Element>{arena};

  for (int i = 0; i < 40; ++i) {
    aligned.emplace_back(i);
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(aligned.data()) % alignof(Over_Aligned_Element), 0zu);
  }

  ASSERT_EQ(aligned.size(), 40zu);
  for (int i = 0; i < 40; ++i) {
    EXPECT_EQ(aligned[static_cast<std::size_t>(i)].id, i);
  }
}

TEST(ArrayTest, FromRangeConstructorWorksWithSizedAndUnsizedRanges) {
  auto arena = core::Arena_Allocator{64zu * 1024zu};

  // Sized range (std::array)
  constexpr auto source     = std::array<int, 5>{1, 2, 3, 4, 5};
  auto           from_sized = core::Array<int>{std::from_range, arena, source};

  ASSERT_EQ(from_sized.size(), 5zu);
  for (std::size_t i = 0zu; i < source.size(); ++i) {
    EXPECT_EQ(from_sized[i], source[i]);
  }

  // Unsized range (std::views::filter)
  auto evens_view    = source | std::views::filter([](int n) noexcept { return (n % 2) == 0; });
  auto from_filtered = core::Array<int>{std::from_range, arena, evens_view};

  ASSERT_EQ(from_filtered.size(), 2zu);
  EXPECT_EQ(from_filtered[0zu], 2);
  EXPECT_EQ(from_filtered[1zu], 4);
}

TEST(ArrayTest, FrontBackPopBackAndClearBehaveAsExpected) {
  auto arena = core::Arena_Allocator{64zu * 1024zu};
  auto array = core::Array<int>{arena, 8zu};

  array.push_back(100);
  array.push_back(200);
  array.push_back(300);

  EXPECT_EQ(array.front(), 100);
  EXPECT_EQ(array.back(), 300);

  array.front() = 111;
  array.back()  = 333;
  EXPECT_EQ(array[0zu], 111);
  EXPECT_EQ(array[2zu], 333);

  array.pop_back();
  EXPECT_EQ(array.size(), 2zu);
  EXPECT_EQ(array.back(), 200);

  const std::size_t capacity_before_clear = array.capacity();
  array.clear();
  EXPECT_EQ(array.size(), 0zu);
  EXPECT_TRUE(array.is_empty());
  EXPECT_EQ(array.capacity(), capacity_before_clear);
}

TEST(ArrayTest, ConstOverloadsAndDeducingThisPreserveConstness) {
  auto arena         = core::Arena_Allocator{64zu * 1024zu};
  auto mutable_array = core::Array<int>{arena, 4zu};
  mutable_array.push_back(7);
  mutable_array.push_back(14);

  const core::Array<int> &const_array = mutable_array;

  EXPECT_EQ(const_array[0zu], 7);
  EXPECT_EQ(const_array.front(), 7);
  EXPECT_EQ(const_array.back(), 14);
  EXPECT_EQ(const_array.data(), mutable_array.data());

  int sum = 0;
  for (const int value : const_array) {
    sum += value;
  }
  EXPECT_EQ(sum, 21);

  std::span<const int> const_span = const_array.span();
  ASSERT_EQ(const_span.size(), 2zu);
  EXPECT_EQ(const_span[1zu], 14);
}

TEST(ArrayTest, ImplicitAndExplicitSpanConversionsWork) {
  auto arena = core::Arena_Allocator{64zu * 1024zu};
  auto array = core::Array<int>{arena, 4zu};
  array.push_back(10);
  array.push_back(20);
  array.push_back(30);

  std::span<int> mutable_span = array;
  ASSERT_EQ(mutable_span.size(), 3zu);
  mutable_span[1zu] = 25;
  EXPECT_EQ(array[1zu], 25);

  const core::Array<int> &const_ref  = array;
  std::span<const int>    const_span = const_ref;
  ASSERT_EQ(const_span.size(), 3zu);
  EXPECT_EQ(const_span[1zu], 25);
}

TEST(ArrayTest, MoveConstructorTransfersOwnershipAndNullsSource) {
  auto arena  = core::Arena_Allocator{64zu * 1024zu};
  auto source = core::Array<int>{arena, 8zu};
  source.push_back(42);
  source.push_back(84);

  const int        *original_data     = source.data();
  const std::size_t original_capacity = source.capacity();

  auto destination = core::Array<int>{std::move(source)};

  EXPECT_EQ(source.data(), nullptr);
  EXPECT_EQ(source.size(), 0zu);
  EXPECT_EQ(source.capacity(), 0zu);
  EXPECT_TRUE(source.is_empty());

  EXPECT_EQ(destination.data(), original_data);
  EXPECT_EQ(destination.size(), 2zu);
  EXPECT_EQ(destination.capacity(), original_capacity);
  EXPECT_EQ(destination[0zu], 42);
  EXPECT_EQ(destination[1zu], 84);
}

TEST(ArrayTest, ThrowsBadAllocWhenArenaCapacityExceeded) {
  auto arena = core::Arena_Allocator{4096zu};
  auto array = core::Array<int>{arena};

  EXPECT_THROW({ array.reserve(100000zu); }, std::bad_alloc);

  // Failed reserve must leave array in a valid empty state
  EXPECT_EQ(array.size(), 0zu);
  EXPECT_EQ(array.capacity(), 0zu);
  EXPECT_EQ(array.data(), nullptr);
}