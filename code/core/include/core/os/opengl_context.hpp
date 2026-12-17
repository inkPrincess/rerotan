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

#include <core/os/window.hpp>

#include <cstddef>
#include <expected>

namespace core::os {
  class OpenGL_Context {
  private:
    struct Impl;
    Impl *impl_;

    explicit OpenGL_Context(Impl* impl) noexcept;

  public:
    struct Config {
      int version_major = 4;
      int version_minor = 6;
      bool enable_vsync = true;
      bool enable_debug = false;
    };

    struct Error {
      std::uint32_t error_code;
    };

    OpenGL_Context() = delete;
    ~OpenGL_Context();

    OpenGL_Context(const OpenGL_Context &) = delete;
    auto operator=(const OpenGL_Context &) -> OpenGL_Context & = delete;

    OpenGL_Context(OpenGL_Context &&other) noexcept;
    auto operator=(OpenGL_Context &&other) noexcept -> OpenGL_Context &;

    [[nodiscard]] static auto create(const Window &window, const OpenGL_Context::Config &config) noexcept -> std::expected<OpenGL_Context, OpenGL_Context::Error>;

    auto swap_buffers() noexcept -> void;
    auto set_vsync(bool enabled) noexcept -> void;

    [[nodiscard]] static auto load_proc_address(const char *name) noexcept -> void *;
  };
} // namespace core::os