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
#include <cstdint>
#include <optional>
#include <span>
#include <utility>

namespace core {
  enum class Vertex_Attribute_Slot : std::uint32_t {
    SLOT_0 = 0u,
    SLOT_1,
    SLOT_2,
    SLOT_3,
    SLOT_4,
    SLOT_5,
    SLOT_6,
    SLOT_7,
    SLOT_8,
    SLOT_9
  };

  enum class Vertex_Attribute_Type {
    BYTE,
    SHORT,
    INT,
    UNSIGNED_BYTE,
    UNSIGNED_SHORT,
    UNSIGNED_INT,
    FLOAT
  };

  struct Vertex_Attribute_Description {
    Vertex_Attribute_Slot slot;
    Vertex_Attribute_Type type;
    std::uint16_t size;
    std::uint32_t offset;
    bool is_normalised;
  };

  template <typename Vertex_Type, typename Element_Type = std::uint16_t>
  class Buffer_Writer;

  class Vertex_Buffer {
  private:
    enum class State {
      READY_TO_WRITE,
      WRITING,
      READY_TO_DRAW,
    };

    Vertex_Buffer::State state_;

    std::uint32_t vao_;
    std::uint32_t vbo_;
    std::uint32_t ebo_;

    std::size_t vertex_size_;

    std::size_t buffer_size_;
    std::size_t buffer_count_;
    std::size_t active_buffer_;

    std::size_t vertex_count_;
    std::size_t element_count_;

    std::span<std::byte> vbo_ring_;
    std::span<std::byte> ebo_ring_;

    template <typename Vertex_Type, typename Element_Type>
    friend class Buffer_Writer;

    auto commit(std::size_t vertex_count, std::size_t element_count) noexcept -> void;

  public:
    Vertex_Buffer() = delete;
    explicit Vertex_Buffer(std::size_t vertex_size, std::size_t buffer_size, std::size_t buffer_count, std::span<const Vertex_Attribute_Description> descriptions) noexcept;

    ~Vertex_Buffer();

    Vertex_Buffer(const Vertex_Buffer &) = delete;
    auto operator=(const Vertex_Buffer &) -> Vertex_Buffer & = delete;

    Vertex_Buffer(Vertex_Buffer &&other) noexcept;
    auto operator=(Vertex_Buffer &&other) noexcept -> Vertex_Buffer &;

    template <typename Vertex_Type, typename Element_Type = std::uint16_t>
    auto begin() noexcept -> std::optional<Buffer_Writer<Vertex_Type, Element_Type>>
      pre(state_ == State::READY_TO_WRITE);

    auto draw() noexcept -> void
      pre(state_ == State::READY_TO_DRAW);
  };

  template <typename Vertex_Type, typename Element_Type>
  class Buffer_Writer {
  private:
    Vertex_Buffer *parent_;
    
    std::span<Vertex_Type> vertices_;
    std::size_t vertices_cursor_;

    std::span<Element_Type> elements_;
    std::size_t elements_cursor_;

    friend class Vertex_Buffer;

    Buffer_Writer(Vertex_Buffer &buffer, std::span<std::byte> vbo_slice, std::span<std::byte> ebo_slice) noexcept;

  public:
    ~Buffer_Writer();

    Buffer_Writer(const Buffer_Writer &) = delete;
    auto operator=(const Buffer_Writer &) -> Buffer_Writer & = delete;

    Buffer_Writer(Buffer_Writer &&other) noexcept;
    auto operator=(Buffer_Writer &&other) noexcept -> Buffer_Writer &;

    auto push_vertex(const Vertex_Type &vertex) noexcept -> std::optional<Element_Type>;
    auto push_vertices(std::span<const Vertex_Type> vertices) noexcept -> std::optional<Element_Type>;

    auto push_element(Element_Type element) noexcept -> bool;
    auto push_elements(std::span<const Element_Type> elements) noexcept -> bool;

    auto commit() noexcept -> void;

    [[nodiscard]] auto remaining_vertices() const noexcept -> std::size_t;
    [[nodiscard]] auto remaining_elements() const noexcept -> std::size_t;

    [[nodiscard]] auto vertices_count() const noexcept -> std::size_t;
    [[nodiscard]] auto elements_count() const noexcept -> std::size_t;

    [[nodiscard]] auto current_base() const noexcept -> Element_Type;
  };
} // namespace core

namespace core {
  template <typename Vertex_Type, typename Element_Type>
  auto Vertex_Buffer::begin() noexcept -> std::optional<Buffer_Writer<Vertex_Type, Element_Type>> {
    if (state_ != State::READY_TO_WRITE) {
      return std::nullopt;
    }

    contract_assert(sizeof(Vertex_Type) == vertex_size_);
    state_ = State::WRITING;

    const auto offset = active_buffer_ * buffer_size_;

    return Buffer_Writer<Vertex_Type, Element_Type>{*this, vbo_ring_.subspan(offset, buffer_size_), ebo_ring_.subspan(offset, buffer_size_)};
  }

  template <typename Vertex_Type, typename Element_Type>
  Buffer_Writer<Vertex_Type, Element_Type>::Buffer_Writer(Vertex_Buffer &buffer, std::span<std::byte> vbo_slice, std::span<std::byte> ebo_slice) noexcept
    : parent_{&buffer}
    , vertices_{reinterpret_cast<Vertex_Type *>(vbo_slice.data()), vbo_slice.size() / sizeof(Vertex_Type)}
    , vertices_cursor_{0zu}
    , elements_{reinterpret_cast<Element_Type *>(ebo_slice.data()), ebo_slice.size() / sizeof(Element_Type)}
    , elements_cursor_{0zu}
  {

  }

  template <typename Vertex_Type, typename Element_Type>
  Buffer_Writer<Vertex_Type, Element_Type>::~Buffer_Writer() {
    commit();
  }

  template <typename Vertex_Type, typename Element_Type>
  Buffer_Writer<Vertex_Type, Element_Type>::Buffer_Writer(Buffer_Writer &&other) noexcept
    : parent_{std::exchange(other.parent_, nullptr)}
    , vertices_{other.vertices_}
    , vertices_cursor_{other.vertices_cursor_}
    , elements_{other.elements_}
    , elements_cursor_{other.elements_cursor_}
  {

  }
  
  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::operator=(Buffer_Writer &&other) noexcept -> Buffer_Writer<Vertex_Type, Element_Type> & {
    if (this != &other) {
      parent_ = std::exchange(other.parent_, nullptr);

      vertices_        = other.vertices_;
      vertices_cursor_ = other.vertices_cursor_;

      elements_        = other.elements_;
      elements_cursor_ = other.elements_cursor_;
    }

    return *this;
  }

  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::push_vertex(const Vertex_Type &vertex) noexcept -> std::optional<Element_Type> {
    if (vertices_cursor_ >= vertices_.size()) {
      return std::nullopt;
    }

    vertices_[vertices_cursor_] = vertex;
    return static_cast<Element_Type>(vertices_cursor_++);
  }
  
  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::push_vertices(std::span<const Vertex_Type> vertices) noexcept -> std::optional<Element_Type> {
    if (vertices_cursor_ + vertices.size() > vertices_.size()) {
      return std::nullopt;
    }

    const auto base = static_cast<Element_Type>(vertices_cursor_);
    for (const auto &vertex : vertices) {
      vertices_[vertices_cursor_++] = vertex;
    }

    return base;
  }

  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::push_element(Element_Type element) noexcept -> bool {
    if (elements_cursor_ >= elements_.size()) {
      return false;
    }

    elements_[elements_cursor_++] = element;
    return true;
  }
  
  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::push_elements(std::span<const Element_Type> elements) noexcept -> bool {
    if (elements_cursor_ + elements.size() > elements_.size()) {
      return false;
    }

    for (const auto element : elements) {
      elements_[elements_cursor_++] = element;
    }

    return true;
  }

  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::commit() noexcept -> void {
    if (parent_ != nullptr) {
      parent_->commit(vertices_cursor_, elements_cursor_);

      parent_ = nullptr;

      vertices_ = {};
      vertices_cursor_ = 0zu;

      elements_ = {};
      elements_cursor_ = 0zu;
    }
  }

  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::remaining_vertices() const noexcept -> std::size_t {
    return vertices_.size() - vertices_cursor_;
  }
  
  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::remaining_elements() const noexcept -> std::size_t {
    return elements_.size() - elements_cursor_;
  }

  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::vertices_count() const noexcept -> std::size_t {
    return vertices_cursor_;
  }
  
  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::elements_count() const noexcept -> std::size_t {
    return elements_cursor_;
  } 

  template <typename Vertex_Type, typename Element_Type>
  auto Buffer_Writer<Vertex_Type, Element_Type>::current_base() const noexcept -> Element_Type {
    return static_cast<Element_Type>(vertices_cursor_);
  }
} // namespace core