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

#include <core/os/opengl_context.hpp>

#include "win32.hpp"

#include <gl/GL.h>
#include <memory>
#include <utility>

namespace core::os {
  // Minimal WGL extension constants (avoids needing wglext.h)
  constexpr int WGL_DRAW_TO_WINDOW_ARB    = 0x2001;
  constexpr int WGL_SUPPORT_OPENGL_ARB    = 0x2010;
  constexpr int WGL_DOUBLE_BUFFER_ARB     = 0x2011;
  constexpr int WGL_PIXEL_TYPE_ARB        = 0x2013;
  constexpr int WGL_TYPE_RGBA_ARB         = 0x202B;
  constexpr int WGL_COLOR_BITS_ARB        = 0x2014;
  constexpr int WGL_DEPTH_BITS_ARB        = 0x2022;
  constexpr int WGL_STENCIL_BITS_ARB      = 0x2023;
  constexpr int WGL_ACCELERATION_ARB      = 0x2003;
  constexpr int WGL_FULL_ACCELERATION_ARB = 0x2027;

  constexpr int WGL_CONTEXT_MAJOR_VERSION_ARB    = 0x2091;
  constexpr int WGL_CONTEXT_MINOR_VERSION_ARB    = 0x2092;
  constexpr int WGL_CONTEXT_FLAGS_ARB            = 0x2094;
  constexpr int WGL_CONTEXT_PROFILE_MASK_ARB     = 0x9126;
  constexpr int WGL_CONTEXT_CORE_PROFILE_BIT_ARB = 0x00000001;
  constexpr int WGL_CONTEXT_DEBUG_BIT_ARB        = 0x00000001;

  using PFNWGLCHOOSEPIXELFORMATARBPROC    = ::BOOL(WINAPI *)(::HDC, const int *, const ::FLOAT *, ::UINT, int *, ::UINT *);
  using PFNWGLCREATECONTEXTATTRIBSARBPROC = ::HGLRC(WINAPI *)(::HDC, ::HGLRC, const int *);
  using PFNWGLSWAPINTERVALEXTPROC         = ::BOOL(WINAPI *)(int);

  struct WGL_Extensions {
    PFNWGLCHOOSEPIXELFORMATARBPROC    choose_pixel_format    = nullptr;
    PFNWGLCREATECONTEXTATTRIBSARBPROC create_context_attribs = nullptr;
    PFNWGLSWAPINTERVALEXTPROC         swap_interval          = nullptr;
  };

  template <typename Function_Type>
  [[nodiscard]] auto load_wgl_proc(const char *name) noexcept -> Function_Type {
    return reinterpret_cast<Function_Type>(reinterpret_cast<void *>(::wglGetProcAddress(name)));
  }

  auto load_wgl_extensions(::HINSTANCE instance) noexcept -> std::expected<WGL_Extensions, OpenGL_Context::Error> {
    constexpr auto dummy_class_name = L"rero_gl_dummy_window_class";
    static bool class_registered = false;

    if (not class_registered) {
      const auto wc = ::WNDCLASSEXW{
        .cbSize        = sizeof(::WNDCLASSEXW),
        .style         = CS_OWNDC,
        .lpfnWndProc   = ::DefWindowProcW,
        .hInstance     = instance,
        .lpszClassName = dummy_class_name
      };

      class_registered = ::RegisterClassExW(&wc) != 0;
    }

    if (not class_registered) {
      return std::unexpected{OpenGL_Context::Error{.error_code = ::GetLastError()}};
    }

    auto dummy_handle = ::CreateWindowExW(0, dummy_class_name, L"", WS_OVERLAPPEDWINDOW, 0, 0, 1, 1, nullptr, nullptr, instance, nullptr);
    if (not dummy_handle) {
      return std::unexpected{OpenGL_Context::Error{.error_code = ::GetLastError()}};
    }

    auto dummy_device_context = ::GetDC(dummy_handle);
    auto pfd = ::PIXELFORMATDESCRIPTOR{
      .nSize        = sizeof(::PIXELFORMATDESCRIPTOR),
      .nVersion     = 1,
      .dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
      .iPixelType   = PFD_TYPE_RGBA,
      .cColorBits   = 32,
      .cDepthBits   = 24,
      .cStencilBits = 8,
      .iLayerType   = PFD_MAIN_PLANE
    };

    const auto format = ::ChoosePixelFormat(dummy_device_context, &pfd);
    ::SetPixelFormat(dummy_device_context, format, &pfd);

    auto dummy_context = ::wglCreateContext(dummy_device_context);
    ::wglMakeCurrent(dummy_device_context, dummy_context);

    auto extensions = WGL_Extensions{
      .choose_pixel_format    = load_wgl_proc<PFNWGLCHOOSEPIXELFORMATARBPROC>("wglChoosePixelFormatARB"),
      .create_context_attribs = load_wgl_proc<PFNWGLCREATECONTEXTATTRIBSARBPROC>("wglCreateContextAttribsARB"),
      .swap_interval          = load_wgl_proc<PFNWGLSWAPINTERVALEXTPROC>("wglSwapIntervalEXT")
    };

    ::wglMakeCurrent(nullptr, nullptr);
    ::wglDeleteContext(dummy_context);
    ::ReleaseDC(dummy_handle, dummy_device_context);
    ::DestroyWindow(dummy_handle);

    if (not (extensions.choose_pixel_format and extensions.create_context_attribs and extensions.swap_interval)) {
      return std::unexpected{OpenGL_Context::Error{.error_code = ::GetLastError()}};
    }

    return extensions;
  }

  struct OpenGL_Context::Impl {
    ::HWND handle = nullptr;
    ::HDC device_context = nullptr;
    ::HGLRC gl_context = nullptr;
    PFNWGLSWAPINTERVALEXTPROC swap_interval = nullptr;
  };

  OpenGL_Context::OpenGL_Context(Impl *impl) noexcept
    : impl_{impl}
  {

  }

  OpenGL_Context::~OpenGL_Context() {
    if (impl_) {
      ::wglMakeCurrent(nullptr, nullptr);
      ::wglDeleteContext(impl_->gl_context);
      ::ReleaseDC(impl_->handle, impl_->device_context);
      
      delete impl_;
    }
  }

  OpenGL_Context::OpenGL_Context(OpenGL_Context &&other) noexcept
    : impl_{std::exchange(other.impl_, nullptr)}
  {

  }

  auto OpenGL_Context::operator=(OpenGL_Context &&other) noexcept -> OpenGL_Context & {
    if (this != &other) {
      if (impl_) {
        ::wglMakeCurrent(nullptr, nullptr);
        ::wglDeleteContext(impl_->gl_context);
        ::ReleaseDC(impl_->handle, impl_->device_context);
        
        delete impl_;
      }

      impl_ = std::exchange(other.impl_, nullptr);
    }
    return *this;
  }

  auto OpenGL_Context::create(const Window &window, const OpenGL_Context::Config &config) noexcept -> std::expected<OpenGL_Context, OpenGL_Context::Error> {
    // See: "Handmade Hero Day 235 - Initializing OpenGL on Windows"
    //      https://www.youtube.com/watch?v=5Klc9RZPG7M

    auto instance = ::GetModuleHandleW(nullptr);
    auto extensions_result = load_wgl_extensions(instance);
    if (not extensions_result) {
      return std::unexpected{extensions_result.error()};
    }

    const auto &extensions = *extensions_result;

    auto impl = std::make_unique<Impl>();
    impl->handle         = static_cast<::HWND>(window.native_handle());
    impl->device_context = ::GetDC(impl->handle);
    impl->swap_interval  = extensions.swap_interval;

    const int pixel_attributes[] = {
      WGL_DRAW_TO_WINDOW_ARB, GL_TRUE,
      WGL_SUPPORT_OPENGL_ARB, GL_TRUE,
      WGL_DOUBLE_BUFFER_ARB,  GL_TRUE,
      WGL_ACCELERATION_ARB,   WGL_FULL_ACCELERATION_ARB,
      WGL_PIXEL_TYPE_ARB,     WGL_TYPE_RGBA_ARB,
      WGL_COLOR_BITS_ARB,     32,
      WGL_DEPTH_BITS_ARB,     24,
      WGL_STENCIL_BITS_ARB,   8,
      0
    };

    int pixel_format = 0;
    ::UINT num_formats = 0;
    if ((not extensions.choose_pixel_format(impl->device_context, pixel_attributes, nullptr, 1, &pixel_format, &num_formats)) or (num_formats == 0)) {
      ::ReleaseDC(impl->handle, impl->device_context);
      return std::unexpected{Error{.error_code = ::GetLastError()}};
    }

    auto pfd = ::PIXELFORMATDESCRIPTOR{};
    ::DescribePixelFormat(impl->device_context, pixel_format, sizeof(pfd), &pfd);

    if (not ::SetPixelFormat(impl->device_context, pixel_format, &pfd)) {
      ::ReleaseDC(impl->handle, impl->device_context);
      return std::unexpected{Error{.error_code = ::GetLastError()}};
    }

    int flags = 0;
    if (config.enable_debug) {
      flags |= WGL_CONTEXT_DEBUG_BIT_ARB;
    }

    const int context_attributes[] = {
      WGL_CONTEXT_MAJOR_VERSION_ARB, config.version_major,
      WGL_CONTEXT_MINOR_VERSION_ARB, config.version_minor,
      WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
      WGL_CONTEXT_FLAGS_ARB,         flags,
      0
    };

    impl->gl_context = extensions.create_context_attribs(impl->device_context, nullptr, context_attributes);
    if (not impl->gl_context) {
      ::ReleaseDC(impl->handle, impl->device_context);
      return std::unexpected{Error{.error_code = ::GetLastError()}};
    }

    ::wglMakeCurrent(impl->device_context, impl->gl_context);
    impl->swap_interval(config.enable_vsync ? 1 : 0);

    return OpenGL_Context{impl.release()};
  }

  auto OpenGL_Context::swap_buffers() noexcept -> void {
    ::SwapBuffers(impl_->device_context);
  }

  auto OpenGL_Context::set_vsync(bool enabled) noexcept -> void {
    impl_->swap_interval(enabled ? 1 : 0);
  }

  auto OpenGL_Context::load_proc_address(const char *name) noexcept -> void * {
    void *proc = reinterpret_cast<void *>(::wglGetProcAddress(name));

    // wglGetProcAddress returns nullptr (or sentinel values 1, 2, 3, -1) for OpenGL 1.1 core functions
    if ((proc == nullptr) or (proc == reinterpret_cast<void *>(0x1)) or (proc == reinterpret_cast<void *>(0x2)) or (proc == reinterpret_cast<void *>(0x3)) or (proc == reinterpret_cast<void *>(-1))) {
      static ::HMODULE opengl32 = ::LoadLibraryW(L"opengl32.dll");
      proc = reinterpret_cast<void *>(::GetProcAddress(opengl32, name));
    }

    return proc;
  }
} // namespace core::os