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

#include <core/os/window.hpp>
#include <core/container.hpp>
#include <core/frame_allocator.hpp>

#include "win32.hpp"

#include <memory>
#include <utility>

namespace core::os {
  struct Window::Impl {
    ::HWND               handle = nullptr;
    ::HINSTANCE          instance = nullptr;
    Array<Window_Event> *event_queue = nullptr;

    static CALLBACK auto win32_callback(::HWND handle, ::UINT message, ::WPARAM wparam, ::LPARAM lparam) noexcept -> ::LRESULT {
      Impl *self = nullptr;

      if (message == WM_CREATE) {
        auto *create = reinterpret_cast<::CREATESTRUCTW *>(lparam);
        self = static_cast<Impl *>(create->lpCreateParams);
        ::SetWindowLongPtrW(handle, GWLP_USERDATA, reinterpret_cast<::LONG_PTR>(self));
      } else {
        self = reinterpret_cast<Impl *>(::GetWindowLongPtrW(handle, GWLP_USERDATA));
      }

      if (not self || not self->event_queue) {
        return ::DefWindowProcW(handle, message, wparam, lparam);
      }

      switch (message) {
        case WM_SIZE:
          self->event_queue->emplace_back(Window_Resize_Event{
            .width  = LOWORD(lparam),
            .height = HIWORD(lparam)
          });
          return 0;

        case WM_CLOSE:
          self->event_queue->emplace_back(Window_Quit_Event{});
          return 0;

        default:
          return ::DefWindowProcW(handle, message, wparam, lparam);
      }
    } 
  };

  Window::Window(Impl *impl)
    : impl_{impl}
  {

  }

  Window::~Window() {
    if (impl_) {
      if (impl_->handle) {
        ::DestroyWindow(impl_->handle);
      }
      delete impl_;
    }
  }

  Window::Window(Window &&other) noexcept
    : impl_{std::exchange(other.impl_, nullptr)}
  {

  }

  auto Window::operator=(Window &&other) noexcept -> Window & {
    if (this != &other) {
      if (impl_) {
        if (impl_->handle) {
          ::DestroyWindow(impl_->handle);
        }
        delete impl_;
      }

      impl_ = std::exchange(other.impl_, nullptr);
    }

    return *this;
  }

  auto Window::create(const Window::Config &config) noexcept -> std::expected<Window, Window::Error> {
    ::HINSTANCE instance = ::GetModuleHandleW(nullptr);
    constexpr wchar_t class_name[] = L"inx_game_window_class";
    
    static bool class_registered = false;
    if (not class_registered) {
      const auto window_class = ::WNDCLASSEXW{
        .cbSize        = sizeof(::WNDCLASSEXW),
        .style         = CS_HREDRAW | CS_VREDRAW,
        .lpfnWndProc   = Impl::win32_callback,
        .hInstance     = instance,
        .hCursor       = ::LoadCursorW(nullptr, IDC_ARROW),
        .hbrBackground = reinterpret_cast<::HBRUSH>(::GetStockObject(WHITE_BRUSH)),
        .lpszClassName = class_name
      };

      class_registered = ::RegisterClassExW(&window_class) != 0;
    }

    if (not class_registered) {
      return std::unexpected{Error{.error_code = ::GetLastError()}};
    }

    auto impl = std::make_unique<Window::Impl>();
    impl->instance = instance;

    auto style = static_cast<::DWORD>(WS_OVERLAPPEDWINDOW | WS_VISIBLE);
    if (not config.resizable) {
        style &= ~static_cast<::DWORD>(WS_THICKFRAME | WS_MAXIMIZEBOX);
    }

    auto rect = ::RECT{0, 0, static_cast<int>(config.width), static_cast<int>(config.height)};
    ::AdjustWindowRect(&rect, style, FALSE);

    ::HWND handle = ::CreateWindowExW(
      0,
      class_name, 
      L"Test Title", 
      style,
      CW_USEDEFAULT, 
      CW_USEDEFAULT,
      rect.right - rect.left, 
      rect.bottom - rect.top,
      nullptr, 
      nullptr, 
      instance, 
      impl.get()
    );

    if (not handle) {
      return std::unexpected{Error{.error_code = ::GetLastError()}};
    }

    impl->handle = handle;
    ::ShowWindow(impl->handle, SW_SHOW);

    return Window{impl.release()};
  }

  auto Window::native_handle() const noexcept -> void * {
    if (impl_) {
      return impl_->handle;
    }
    return nullptr;
  }

  auto Window::poll_events() -> std::span<Window_Event> {
    auto events = make_frame_array<Window_Event>(64zu);
    if (impl_ == nullptr) {
      return events;
    }

    impl_->event_queue = &events;

    auto message = ::MSG{};
    while (::PeekMessageW(&message, impl_->handle, 0u, 0u, PM_REMOVE)) {
      ::TranslateMessage(&message);
      ::DispatchMessageW(&message);
    }

    impl_->event_queue = nullptr;
    return events;
  }
} // namespace core::os