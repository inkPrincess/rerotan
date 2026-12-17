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

#include <core/os/memory.hpp>

#include <bit>
#include <cstddef>
#include <memory>
#include <span>
#include <type_traits>

namespace core {
  [[nodiscard]] static constexpr auto align_up(std::size_t offset, std::size_t alignment) -> std::size_t 
    pre(std::has_single_bit(alignment))
  {
    return (offset + (alignment - 1)) & ~(alignment - 1);
  }

  class Arena_Allocator {
  private:
    struct Destructor {
      using DtorFn = void (*)(void *ptr, std::size_t n) noexcept;

      DtorFn      destructor;
      void       *array;
      std::size_t array_length;

      Destructor *previous;
    };

    std::size_t memory_reserved_;
    std::size_t memory_committed_;
    std::byte  *memory_;

    Destructor *destructor_tail_;

    auto destroy_until(Destructor *target_tail) noexcept -> void;

  public:
    class Mark {
    private:
      friend class Arena_Allocator;

      const Arena_Allocator *parent_;

      std::size_t saved_commit_point_;
      Destructor *saved_destructor_tail_;

      explicit Mark(const Arena_Allocator *parent, std::size_t commit_point, Destructor *destructor_tail) noexcept;

    public:
      Mark() = delete;

      ~Mark() = default;

      Mark(const Mark &) = delete;
      auto operator=(const Mark &) -> Mark & = delete;

      Mark(Mark &&) = delete;
      auto operator=(Mark &&) -> Mark & = delete;
    };

    Arena_Allocator() = delete;
    explicit Arena_Allocator(std::size_t memory_to_reserve_in_bytes);

    ~Arena_Allocator();

    Arena_Allocator(const Arena_Allocator &) = delete;
    auto operator=(const Arena_Allocator &) -> Arena_Allocator & = delete;

    Arena_Allocator(Arena_Allocator &&other) noexcept;
    auto operator=(Arena_Allocator &&other) noexcept -> Arena_Allocator &;

    [[nodiscard]] auto allocate_size(std::size_t size_in_bytes, std::size_t alignment_in_bytes = alignof(std::max_align_t)) -> void *
      pre(std::has_single_bit(alignment_in_bytes));

    template <typename Allocated_Type, typename... Arg_Types>
      requires std::is_nothrow_constructible_v<Allocated_Type, Arg_Types...> && std::is_nothrow_destructible_v<Allocated_Type>
    [[nodiscard]] auto create(Arg_Types &&...arguments) -> Allocated_Type *;

    template <typename Allocated_Type>
      requires std::is_nothrow_default_constructible_v<Allocated_Type> && std::is_nothrow_destructible_v<Allocated_Type>
    [[nodiscard]] auto create_n(std::size_t count) -> std::span<Allocated_Type>
      pre(count > 0zu);

    [[nodiscard]] auto save_mark() const noexcept -> Mark;

    auto rollback_to(const Mark &mark, bool decommit_pages = false) noexcept -> void
      pre(mark.parent_ == this);

    auto reset(bool decommit_pages = false) noexcept -> void;

    [[nodiscard]] auto bytes_reserved() const noexcept -> std::size_t;

    [[nodiscard]] auto bytes_used() const noexcept -> std::size_t;
  };
} // namespace core

namespace core {
  template <typename Allocated_Type, typename... Arg_Types>
    requires std::is_nothrow_constructible_v<Allocated_Type, Arg_Types...> && std::is_nothrow_destructible_v<Allocated_Type>
  auto Arena_Allocator::create(Arg_Types &&...arguments) -> Allocated_Type * {
    if constexpr (std::is_trivially_destructible_v<Allocated_Type>) {
      auto *raw = static_cast<Allocated_Type *>(allocate_size(sizeof(Allocated_Type), alignof(Allocated_Type)));
      return std::construct_at(raw, std::forward<Arg_Types>(arguments)...);
    } 
    else {
      constexpr auto alignment   = std::max(alignof(Allocated_Type), alignof(Destructor));
      constexpr auto dtor_offset = align_up(sizeof(Allocated_Type), alignof(Destructor));
      constexpr auto total_size  = dtor_offset + sizeof(Destructor);

      auto *base   = static_cast<std::byte *>(allocate_size(total_size, alignment));
      auto *object = std::construct_at(reinterpret_cast<Allocated_Type *>(base), std::forward<Arg_Types>(arguments)...);

      destructor_tail_ = std::construct_at(
        reinterpret_cast<Destructor *>(base + dtor_offset), 
        [](void *ptr, [[maybe_unused]] std::size_t n) noexcept { 
          std::destroy_at(static_cast<Allocated_Type *>(ptr));
        }, 
        object, 
        1zu, 
        destructor_tail_
      );

      return object;
    }
  }

  template <typename Allocated_Type>
    requires std::is_nothrow_default_constructible_v<Allocated_Type> && std::is_nothrow_destructible_v<Allocated_Type>
  auto Arena_Allocator::create_n(std::size_t count) -> std::span<Allocated_Type> {
    if constexpr (std::is_trivially_destructible_v<Allocated_Type>) {
      auto *raw = static_cast<Allocated_Type*>(allocate_size(sizeof(Allocated_Type) * count, alignof(Allocated_Type)));
      std::uninitialized_default_construct_n(raw, count);

      return {std::launder(raw), count};
    } 
    else {
      constexpr auto alignment = std::max(alignof(Allocated_Type), alignof(Destructor));

      const auto payload_size = sizeof(Allocated_Type) * count;
      const auto dtor_offset  = align_up(payload_size, alignof(Destructor));
      const auto total_size   = dtor_offset + sizeof(Destructor);

      auto *base = static_cast<std::byte *>(allocate_size(total_size, alignment));
      
      auto *array = reinterpret_cast<Allocated_Type*>(base);
      std::uninitialized_default_construct_n(array, count);
      array = std::launder(array);

      destructor_tail_ = std::construct_at(
        reinterpret_cast<Destructor *>(base + dtor_offset), 
        [](void *ptr, std::size_t n) noexcept { 
          std::destroy_n(static_cast<Allocated_Type *>(ptr), n);
        }, 
        array, 
        count, 
        destructor_tail_
      );

      return {array, count};
    }
  }
} // namespace core