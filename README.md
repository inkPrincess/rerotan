# Rero-tan's Big Day Out

Rero-tan's Big Day Out is a WIP 2D platformer for Windows. This is a C++26 OpenGL project primarily being developed as a learning exercise for structuring simple games.

## Building

This project is built via CMake and provides a Makefile as a driver to  run the presets. 
```make
> make help
Available make targets:
  make debug         - Build project (debug)
  make run-debug     - Run project (debug)
  make test-debug    - Build and run tests (debug)
  make release       - Build project (release)
  make run-release   - Run project (release)
  make test-release  - Build and run tests (release)
  make clean         - Clean build directory 

> make release
> make run-release
```
Currently, **this project only supports GCC 16**, as it is, at the  time of writing, [the only compiler to support the required C++26 functionality](https://cppreference.com/cpp/26) utilised by this project. This project will be updated with support for MSVC and Clang as they are updated.

## License

Copyright (C) 2026 Selina H.

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.