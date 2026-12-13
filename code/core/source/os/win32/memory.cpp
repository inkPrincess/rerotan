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
  auto process_heap() noexcept -> ::HANDLE {
    static const ::HANDLE heap = ::GetProcessHeap();
    return heap;
  }

  auto page_size() noexcept -> std::size_t {
    static std::size_t system_page_size = []() noexcept {
      ::SYSTEM_INFO system_info;
      ::GetSystemInfo(&system_info);

      return static_cast<std::size_t>(system_info.dwPageSize);
    }();

    return system_page_size;
  }

  auto reserve_memory(std::size_t bytes) noexcept -> std::byte * {
    void *ptr = ::VirtualAlloc(nullptr, bytes, MEM_RESERVE, PAGE_NOACCESS);
    return static_cast<std::byte *>(ptr);
  }

  auto commit_memory(void *address, std::size_t bytes) noexcept -> bool {
    return ::VirtualAlloc(address, bytes, MEM_COMMIT, PAGE_READWRITE) != nullptr;
  }

  auto release_memory(void *address, [[maybe_unused]] std::size_t bytes) noexcept -> void {
    if (address != nullptr) {
      ::VirtualFree(address, 0, MEM_RELEASE);
    }
  }

  auto decommit_memory(void *address, std::size_t bytes) noexcept -> void {
    ::VirtualFree(address, bytes, MEM_DECOMMIT);
  }

  auto heap_alloc(std::size_t bytes) noexcept -> void * {
    return ::HeapAlloc(process_heap(), 0, bytes);

  }
  
  auto heap_realloc(void *pointer, std::size_t bytes) noexcept -> void * {
    if (pointer == nullptr) {
      return heap_alloc(bytes);
    }
    return ::HeapReAlloc(process_heap(), 0, pointer, bytes);
  }
  
  auto heap_size(const void *pointer) noexcept -> std::size_t {
    if (pointer == nullptr) {
      return 0;
    }

    const ::SIZE_T size = ::HeapSize(process_heap(), 0, pointer);
    return size == static_cast<::SIZE_T>(-1) ? 0 : static_cast<std::size_t>(size);
  }

  auto heap_free(void *pointer) noexcept -> void {
    if (pointer != nullptr) {
      ::HeapFree(process_heap(), 0, pointer);
    }
  }

  auto default_heap_alignment() noexcept -> std::size_t {
    return MEMORY_ALLOCATION_ALIGNMENT;
  }
} // namespace core::os