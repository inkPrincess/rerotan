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

#include <core/renderer.hpp>

#include <glad/gl.h>

namespace core {
  auto Vertex_Buffer::commit(std::size_t vertex_count, std::size_t element_count) noexcept -> void {
    vertex_count_  = vertex_count;
    element_count_ = element_count;

    state_ = State::READY_TO_DRAW;
  }

  Vertex_Buffer::Vertex_Buffer(std::size_t vertex_size, std::size_t buffer_size, std::size_t buffer_count, std::span<const Vertex_Attribute_Description> descriptions) noexcept
    : state_{State::READY_TO_WRITE}
    , vao_{0u}
    , vbo_{0u}
    , ebo_{0u}
    , vertex_size_{vertex_size}
    , buffer_size_{buffer_size}
    , buffer_count_{buffer_count}
    , active_buffer_{0zu}
    , vertex_count_{0zu}
    , element_count_{0zu}
    , vbo_ring_{}
    , ebo_ring_{}
  {
    glCreateVertexArrays(1, &vao_);

    const auto total_size    = buffer_size_ * buffer_count_;
    const auto total_size_gl = static_cast<GLsizeiptr>(total_size);

    const GLbitfield buffer_flags = GL_MAP_COHERENT_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_WRITE_BIT;

    glCreateBuffers(1, &vbo_);
    glNamedBufferStorage(vbo_, total_size_gl, nullptr, buffer_flags);

    vbo_ring_ = {static_cast<std::byte *>(glMapNamedBufferRange(vbo_, 0, total_size_gl, buffer_flags)), total_size};

    glCreateBuffers(1, &ebo_);
    glNamedBufferStorage(ebo_, total_size_gl, nullptr, buffer_flags);

    ebo_ring_ = {static_cast<std::byte *>(glMapNamedBufferRange(ebo_, 0, total_size_gl, buffer_flags)), total_size};

    glVertexArrayElementBuffer(vao_, ebo_);

    for (const auto &description : descriptions) {
      auto is_float_type = false;
      GLenum type = 0;
      switch (description.type) {
        case Vertex_Attribute_Type::BYTE:           type = GL_BYTE; break;
        case Vertex_Attribute_Type::SHORT:          type = GL_SHORT; break;
        case Vertex_Attribute_Type::INT:            type = GL_INT; break;
        case Vertex_Attribute_Type::UNSIGNED_BYTE:  type = GL_UNSIGNED_BYTE; break;
        case Vertex_Attribute_Type::UNSIGNED_SHORT: type = GL_UNSIGNED_SHORT; break;
        case Vertex_Attribute_Type::UNSIGNED_INT:   type = GL_UNSIGNED_INT; break;
        case Vertex_Attribute_Type::FLOAT:          type = GL_FLOAT; is_float_type = true; break;
      }

      const auto attribute_slot = static_cast<GLuint>(description.slot);
      glEnableVertexArrayAttrib(vao_, attribute_slot);

      if (description.is_normalised or is_float_type) {
        glVertexArrayAttribFormat(vao_, attribute_slot, description.size, type, GL_TRUE, description.offset);
      }
      else {
        glVertexArrayAttribIFormat(vao_, attribute_slot, description.size, type, description.offset);
      }

      glVertexArrayAttribBinding(vao_, attribute_slot, 0);
    }
  }

  Vertex_Buffer::~Vertex_Buffer() {
    if (vao_ != 0u) {
      glDeleteVertexArrays(1, &vao_);
      glDeleteBuffers(1, &vbo_);
      glDeleteBuffers(1, &ebo_);
    }
  }

  Vertex_Buffer::Vertex_Buffer(Vertex_Buffer &&other) noexcept
    : state_{other.state_}
    , vao_{std::exchange(other.vao_, 0u)}
    , vbo_{std::exchange(other.vbo_, 0u)}
    , ebo_{std::exchange(other.ebo_, 0u)}
    , vertex_size_{std::exchange(other.vertex_size_, 0zu)}
    , buffer_size_{std::exchange(other.buffer_size_, 0zu)}
    , buffer_count_{std::exchange(other.buffer_count_, 0zu)}
    , active_buffer_{std::exchange(other.active_buffer_, 0zu)}
    , vertex_count_{std::exchange(other.vertex_count_, 0zu)}
    , element_count_{std::exchange(other.element_count_, 0zu)}
    , vbo_ring_{std::move(other.vbo_ring_)}
    , ebo_ring_{std::move(other.ebo_ring_)}
  {

  }

  auto Vertex_Buffer::operator=(Vertex_Buffer &&other) noexcept -> Vertex_Buffer & {
    if (this != &other) {
      if (vao_ != 0u) {
        glDeleteVertexArrays(1, &vao_);
        glDeleteBuffers(1, &vbo_);
        glDeleteBuffers(1, &ebo_);
      }

      state_ = other.state_;

      vao_ = std::exchange(other.vao_, 0u);
      vbo_ = std::exchange(other.vbo_, 0u);
      ebo_ = std::exchange(other.ebo_, 0u);
      
      vertex_size_   = std::exchange(other.vertex_size_, 0zu);
      buffer_size_   = std::exchange(other.buffer_size_, 0zu);
      buffer_count_  = std::exchange(other.buffer_count_, 0zu);
      active_buffer_ = std::exchange(other.active_buffer_, 0zu);
      vertex_count_  = std::exchange(other.vertex_count_, 0zu);
      element_count_ = std::exchange(other.element_count_, 0zu);
      
      vbo_ring_ = std::move(other.vbo_ring_);
      ebo_ring_ = std::move(other.ebo_ring_);
    }

    return *this;
  }

  auto Vertex_Buffer::draw() noexcept -> void {
    const auto buffer_offset = active_buffer_ * buffer_size_;

    glVertexArrayVertexBuffer(vao_, 0, vbo_, static_cast<GLintptr>(buffer_offset), static_cast<GLsizei>(vertex_size_));

    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(element_count_), GL_UNSIGNED_SHORT, reinterpret_cast<void *>(static_cast<uintptr_t>(buffer_offset)));
    glBindVertexArray(0);

    active_buffer_ = (active_buffer_ + 1zu) % buffer_count_;
    
    vertex_count_  = 0zu;
    element_count_ = 0zu;

    state_ = State::READY_TO_WRITE;
  }
} // namespace core