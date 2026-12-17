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

#include <cstdint>
#include <expected>
#include <span>
#include <string_view>
#include <variant>

namespace core::os {
  struct Window_Resize_Event {
    std::uint32_t width;
    std::uint32_t height;
  };

  struct Window_Quit_Event {
    // no payload
  };

  using Window_Event = std::variant<Window_Resize_Event, Window_Quit_Event>;

  class Window {
  private:
    struct Impl;
    Impl *impl_;

    Window(Impl *impl);

  public:
    struct Config {
      std::string_view title = "Game Window";

      std::uint32_t width  = 1920u;
      std::uint32_t height = 1080u;

      bool resizable = true;
    };

    struct Error {
      std::uint32_t error_code;
    };

    Window() = delete;
    ~Window();

    Window(const Window &) = delete("Cannot have duplicate handle to OS resource; use std::move instead.");
    auto operator=(const Window &) -> Window & = delete("Cannot have duplicate handle to OS resource; use std::move instead.");

    Window(Window &&other) noexcept;
    auto operator=(Window &&other) noexcept -> Window &;

    [[nodiscard]] static auto create(const Window::Config &config) noexcept -> std::expected<Window, Window::Error>;

    [[nodiscard]] auto native_handle() const noexcept -> void *;

    [[nodiscard]] auto poll_events() -> std::span<Window_Event>;
  };
} // namespace core::os