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

#include <core/os/memory.hpp>

#include "win32.hpp"

namespace core::os {
  auto page_size() noexcept -> std::size_t {
    ::SYSTEM_INFO info;
    ::GetSystemInfo(&info);

    return static_cast<std::size_t>(info.dwPageSize);
  }

  auto reserve_memory(std::size_t bytes) noexcept -> std::byte * {
    void *ptr = ::VirtualAlloc(nullptr, bytes, MEM_RESERVE, PAGE_NOACCESS);
    return static_cast<std::byte *>(ptr);
  }

  auto commit_memory(void *address, std::size_t bytes) noexcept -> bool {
    return ::VirtualAlloc(address, bytes, MEM_COMMIT, PAGE_READWRITE) != nullptr;
  }

  auto release_memory(void *address, [[maybe_unused]] std::size_t bytes) noexcept -> void {
    ::VirtualFree(address, 0, MEM_RELEASE);
  }

  auto decommit_memory(void *address, std::size_t bytes) noexcept -> void {
    ::VirtualFree(address, bytes, MEM_DECOMMIT);
  }
} // namespace core::os