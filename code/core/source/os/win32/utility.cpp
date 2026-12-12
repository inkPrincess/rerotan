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

#include <core/os/utility.hpp>

#include "win32.hpp"

namespace core::os {
  auto write_to_console(std::string_view message) noexcept -> void {
    ::HANDLE console_handle = ::GetStdHandle(STD_OUTPUT_HANDLE);

    ::DWORD characters_written = 0;
    ::WriteConsoleA(console_handle, message.data(), static_cast<::DWORD>(message.size()), &characters_written, NULL);
  }
} // namespace core::os