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

#include <core/arena_allocator.hpp>

#include <contracts>
#include <print>

auto handle_contract_violation(const std::contracts::contract_violation &violation) -> void {
  std::println(stderr, "Contract violation: {}", violation.comment());
}

auto main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) -> int {
  std::println("Hello world");

  auto allocator = core::Arena_Allocator{100zu};
  int *a = allocator.create<int>(3);
  std::println("a = {}", *a);
  
  return 0;
}