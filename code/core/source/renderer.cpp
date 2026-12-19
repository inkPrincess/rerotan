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

#include <core/logging.hpp>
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
      GLenum type = 0;
      switch (description.type) {
        case Vertex_Attribute_Type::BYTE:           type = GL_BYTE; break;
        case Vertex_Attribute_Type::SHORT:          type = GL_SHORT; break;
        case Vertex_Attribute_Type::INT:            type = GL_INT; break;
        case Vertex_Attribute_Type::UNSIGNED_BYTE:  type = GL_UNSIGNED_BYTE; break;
        case Vertex_Attribute_Type::UNSIGNED_SHORT: type = GL_UNSIGNED_SHORT; break;
        case Vertex_Attribute_Type::UNSIGNED_INT:   type = GL_UNSIGNED_INT; break;
        case Vertex_Attribute_Type::FLOAT:          type = GL_FLOAT;break;
      }

      const auto attribute_slot = static_cast<GLuint>(description.slot);
      glEnableVertexArrayAttrib(vao_, attribute_slot);

      if (description.is_normalised or (type == GL_FLOAT)) {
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
    , vertex_size_{other.vertex_size_}
    , buffer_size_{other.buffer_size_}
    , buffer_count_{other.buffer_count_}
    , active_buffer_{other.active_buffer_}
    , vertex_count_{other.vertex_count_}
    , element_count_{other.element_count_}
    , vbo_ring_{other.vbo_ring_}
    , ebo_ring_{other.ebo_ring_}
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
      
      vertex_size_   = other.vertex_size_;
      buffer_size_   = other.buffer_size_;
      buffer_count_  = other.buffer_count_;
      active_buffer_ = other.active_buffer_;
      vertex_count_  = other.vertex_count_;
      element_count_ = other.element_count_;
      
      vbo_ring_ = other.vbo_ring_;
      ebo_ring_ = other.ebo_ring_;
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

  Shader_Manager::Shader_API::Shader_API(Shader_Manager *parent, Program_Entry *program) noexcept
    : parent_{parent}
    , program_{program}
  {
    glUseProgram(program->program_id);
  }

  Shader_Manager::Shader_API::~Shader_API() {
    glUseProgram(0);
    parent_->api_active_ = false;
  }

  auto Shader_Manager::get_or_compile_shader(const Shader_Stage &stage, Shader_Kind kind) noexcept -> Shader_ID {
    for (auto index = 0zu; index < shaders_.size(); ++index) {
      if (shaders_[index].name == stage.name) {
        return shaders_[index].handle;
      }
    }

    GLenum shader_type = 0;
    switch (kind) {
      case Shader_Kind::VERTEX:   shader_type = GL_VERTEX_SHADER; break;
      case Shader_Kind::FRAGMENT: shader_type = GL_FRAGMENT_SHADER; break;
    }

    auto shader_id = glCreateShader(shader_type);
    auto *source = stage.source.data();
    glShaderSource(shader_id, 1, &source, nullptr);
    glCompileShader(shader_id);

    GLint ok = 0;
    glGetShaderiv(shader_id, GL_COMPILE_STATUS, &ok);

    if (not ok) {
      char error_log[512];
      glGetShaderInfoLog(shader_id, sizeof(error_log), nullptr, error_log);
      log::error("Failed to load shader '{}': {}", stage.name, error_log);

      return 0;
    }

    shaders_.emplace_back(stage.name, shader_id);
    return shader_id;
  }
  
  auto Shader_Manager::get_or_link_program(Shader_ID vertex_shader_id, Shader_ID fragment_shader_id) noexcept -> Program_ID {
    for (auto index = 0u; index < programs_.size(); ++index) {
      if ((programs_[index].vertex_shader_id == vertex_shader_id) and (programs_[index].fragment_shader_id == fragment_shader_id)) {
        return Program_ID{index};
      }
    }

    GLuint program_id = glCreateProgram();
    glAttachShader(program_id, vertex_shader_id);
    glAttachShader(program_id, fragment_shader_id);
    glLinkProgram(program_id);

    GLint ok = 0;
    glGetProgramiv(program_id, GL_LINK_STATUS, &ok);

    if (not ok) {
      char error_log[512];
      glGetProgramInfoLog(program_id, sizeof(error_log), nullptr, error_log);
      log::error("Failed to compile program: {}", error_log);

      return Program_ID{};
    }

    const auto id = programs_.size();
    programs_.emplace_back(vertex_shader_id, fragment_shader_id, program_id, Array<Uniform_Entry>{*allocator_, 8zu});
    
    return Program_ID{static_cast<std::uint32_t>(id)};
  }

  Shader_Manager::Shader_Manager(Arena_Allocator &allocator) noexcept
    : allocator_{&allocator}
    , shaders_{allocator, 24zu}
    , programs_{allocator, 12zu}
  {

  }

  auto Shader_Manager::load(const Shader_Stage &vertex_stage, const Shader_Stage &fragment_stage) noexcept -> Program_ID {
    const auto vertex_shader_id   = get_or_compile_shader(vertex_stage, Shader_Kind::VERTEX);
    const auto fragment_shader_id = get_or_compile_shader(fragment_stage, Shader_Kind::FRAGMENT);

    return get_or_link_program(vertex_shader_id, fragment_shader_id);
  }

  auto Shader_Manager::load(std::string_view vertex_shader_path, std::string_view fragment_shader_path) noexcept -> Program_ID {
    return load(Shader_Stage::from_file(vertex_shader_path), Shader_Stage::from_file(fragment_shader_path));
  }

  auto Shader_Manager::bind(Program_ID program) noexcept -> Shader_API {
    auto *entry = &programs_[program.handle];
    if (entry->program_id == 0u) {
      return Shader_API{nullptr, nullptr};
    }

    api_active_ = true;
    return Shader_API{this, entry};
  }

  auto Shader_Manager::shader_active() const noexcept -> bool {
    return api_active_;
  }
} // namespace core