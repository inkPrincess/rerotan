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

#include <algorithm>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <functional>
#include <memory>
#include <new>
#include <ranges>
#include <span>
#include <type_traits>
#include <utility>

namespace core {
  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  class Array {
  private:
    Arena_Allocator *allocator_;
    Value_Type      *data_;
    std::size_t      size_;
    std::size_t      capacity_;

    auto grow(std::size_t minimum_capacity) -> void
      pre(minimum_capacity >= 16zu);

  public:
    Array() = default;
    explicit Array(Arena_Allocator &allocator, std::size_t initial_capacity = 0zu);

    template <std::ranges::input_range Range_Type>
      requires std::convertible_to<std::ranges::range_reference_t<Range_Type>, Value_Type>
    Array(std::from_range_t, Arena_Allocator &allocator, Range_Type &&range);

    ~Array() = default;

    Array(const Array &) = delete;
    auto operator=(const Array &) -> Array & = delete;

    Array(Array &&other) noexcept;
    auto operator=(Array &&) noexcept -> Array;

    auto reserve(std::size_t new_capacity) -> void
      pre(allocator_ != nullptr);

    template <typename... Arg_Types>
      requires std::is_nothrow_constructible_v<Value_Type, Arg_Types...>
    auto emplace_back(Arg_Types &&...arguments) -> Value_Type &
      pre(allocator_ != nullptr);

    auto push_back(const Value_Type &value) -> Value_Type &;

    auto pop_back() noexcept -> void
      pre(size() > 0zu);

    auto clear() noexcept -> void;

    template <typename Self>
    [[nodiscard]] auto operator[](this Self &&self, std::size_t index) noexcept -> auto &&;

    template <typename Self>
    [[nodiscard]] auto front(this Self &&self) noexcept -> auto &&;

    template <typename Self>
    [[nodiscard]] auto back(this Self &&self) noexcept -> auto &&;

    template <typename Self>
    [[nodiscard]] auto data(this Self &&self) noexcept;

    template <typename Self>
    [[nodiscard]] auto begin(this Self &&self) noexcept;

    template <typename Self>
    [[nodiscard]] auto end(this Self &&self) noexcept;

    template <typename Self>
    [[nodiscard]] auto span(this Self &&self) noexcept;

    [[nodiscard]] auto size() const noexcept -> std::size_t;

    [[nodiscard]] auto capacity() const noexcept -> std::size_t;

    [[nodiscard]] auto is_empty() const noexcept -> bool;

    [[nodiscard]] operator std::span<Value_Type>() noexcept;

    [[nodiscard]] operator std::span<const Value_Type>() const noexcept;
  };
} // namespace core

namespace core {
  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  auto Array<Value_Type>::grow(std::size_t minimum_capacity) -> void {
    const std::size_t new_capacity = std::max(capacity_ * 2zu, minimum_capacity);
    auto *new_data = static_cast<Value_Type *>(allocator_->allocate_size(sizeof(Value_Type) * new_capacity, alignof(Value_Type)));

    if (size_ > 0zu) {
      if constexpr (std::is_trivially_copyable_v<Value_Type> && std::is_implicit_lifetime_v<Value_Type>) {
        std::memcpy(new_data, data_, sizeof(Value_Type) * size_);
        new_data = std::start_lifetime_as_array<Value_Type>(new_data, size_);
      } 
      else {
        std::uninitialized_move_n(data_, size_, new_data);
      }
    }

    data_     = new_data;
    capacity_ = new_capacity;
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  Array<Value_Type>::Array(Arena_Allocator &allocator, std::size_t initial_capacity)
    : allocator_{&allocator}
    , data_{nullptr}
    , size_{0zu}
    , capacity_{0zu}
  {
    if (initial_capacity > 0zu) {
      reserve(initial_capacity);
    }
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  template <std::ranges::input_range Range_Type>
    requires std::convertible_to<std::ranges::range_reference_t<Range_Type>, Value_Type>
  Array<Value_Type>::Array(std::from_range_t, Arena_Allocator &allocator, Range_Type &&range)
    : Array{allocator}
  {
    if constexpr (std::ranges::sized_range<Range_Type>) {
      reserve(std::ranges::size(range));
    }

    for (auto &&element : std::forward<Range_Type>(range)) {
      emplace_back(std::forward<decltype(element)>(element));
    }
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  Array<Value_Type>::Array(Array &&other) noexcept
    : allocator_{std::exchange(other.allocator_, nullptr)}
    , data_{std::exchange(other.data_, nullptr)}
    , size_{std::exchange(other.size_, 0zu)}
    , capacity_{std::exchange(other.capacity_, 0zu)}
  {

  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  auto Array<Value_Type>::reserve(std::size_t new_capacity) -> void {
    if (new_capacity > capacity_) {
      grow(std::max(new_capacity, 16zu));
    }
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  template <typename... Arg_Types>
    requires std::is_nothrow_constructible_v<Value_Type, Arg_Types...>
  auto Array<Value_Type>::emplace_back(Arg_Types &&...arguments) -> Value_Type & {
    if (size_ == capacity_) {
      grow(std::max(size_ + 1zu, 16zu));
    }

    Value_Type *slot = std::construct_at(data_ + size_, std::forward<Arg_Types>(arguments)...);
    ++size_;

    return *slot;
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  auto Array<Value_Type>::push_back(const Value_Type &value) -> Value_Type & {
    return emplace_back(value);
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  auto Array<Value_Type>::pop_back() noexcept -> void {
    --size_;
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  auto Array<Value_Type>::clear() noexcept -> void {
    size_ = 0zu;
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  template <typename Self>
  auto Array<Value_Type>::operator[](this Self &&self, std::size_t index) noexcept -> auto && {
    contract_assert(index < self.size()); // @gcc: GCC 16.2 cannot handle deducing this + preconditions, so this is here
    return std::forward_like<Self>(self.data_[index]);
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  template <typename Self>
  auto Array<Value_Type>::front(this Self &&self) noexcept -> auto && {
    contract_assert(self.size() > 0zu); // @gcc: GCC 16.2 cannot handle deducing this + preconditions, so this is here
    return std::forward_like<Self>(self.data_[0zu]);
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  template <typename Self>
  auto Array<Value_Type>::back(this Self &&self) noexcept -> auto && {
    contract_assert(self.size() > 0zu); // @gcc: GCC 16.2 cannot handle deducing this + preconditions, so this is here
    return std::forward_like<Self>(self.data_[self.size_ - 1zu]);
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  template <typename Self>
  auto Array<Value_Type>::data(this Self &&self) noexcept {
    if constexpr (std::is_const_v<std::remove_reference_t<Self>>) {
      return static_cast<const Value_Type *>(self.data_);
    } 
    else {
      return self.data_;
    }
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  template <typename Self>
  auto Array<Value_Type>::begin(this Self &&self) noexcept {
    return self.data();
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  template <typename Self>
  auto Array<Value_Type>::end(this Self &&self) noexcept {
    return self.data() + self.size_;
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  template <typename Self>
  auto Array<Value_Type>::span(this Self &&self) noexcept {
    return std::span{self.data(), self.size_};
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  auto Array<Value_Type>::size() const noexcept -> std::size_t {
    return size_;
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  auto Array<Value_Type>::capacity() const noexcept -> std::size_t {
    return capacity_;
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  auto Array<Value_Type>::is_empty() const noexcept -> bool {
    return size_ == 0zu;
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  Array<Value_Type>::operator std::span<Value_Type>() noexcept {
    return {data_, size_};
  }

  template <typename Value_Type>
    requires std::is_trivially_destructible_v<Value_Type>
  Array<Value_Type>::operator std::span<const Value_Type>() const noexcept {
    return {data_, size_};
  }
} // namespace core