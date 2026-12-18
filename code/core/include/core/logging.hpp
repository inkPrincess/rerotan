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

#include <core/os/utility.hpp>

#include <cstddef>
#include <cstdint>
#include <format>
#include <source_location>
#include <string_view>

namespace core {
  struct Source_Location {
    std::string_view file_name;
    std::uint32_t    column;
    std::uint32_t    line;

    explicit constexpr Source_Location(std::source_location source_location) noexcept
      : file_name{source_location.file_name()}
      , column{source_location.column()}
      , line{source_location.line()}
    {
      if (const auto last_slash_position = file_name.find_last_of("/\\"); last_slash_position != std::string_view::npos) {
        file_name = file_name.substr(last_slash_position + 1zu);
      }
    }

    [[nodiscard]] static auto consteval current(std::source_location source_location = std::source_location::current()) noexcept -> Source_Location {
      return Source_Location{source_location};
    }
  };

  template <typename... Arg_Types>
  struct Log_Data {
    std::format_string<Arg_Types...> format_string;
    Source_Location                  source_location;

    template <std::size_t N>
    consteval Log_Data(const char (&raw_format_string)[N], Source_Location source = Source_Location::current()) noexcept
      : format_string{raw_format_string}
      , source_location{source}
    {

    }
  };

  template <typename... Arg_Types>
  Log_Data(std::format_string<Arg_Types...>) -> Log_Data<Arg_Types...>;

  enum class Log_Level {
    DEBUG,
    INFO,
    WARN,
    ERROR,
    FATAL
  };

  namespace log {
    static constexpr auto MAX_LOG_OUTPUT_LENGTH = 1024zu;

    template <typename... Arg_Types>
    auto print(Log_Level log_level, std::format_string<Arg_Types...> format_string, Source_Location source_location, Arg_Types &&...arguments) noexcept -> void {
      char prefix = '?';
      switch (log_level) {
        case Log_Level::DEBUG: prefix = 'D'; break;
        case Log_Level::INFO:  prefix = 'I'; break;
        case Log_Level::WARN:  prefix = 'W'; break;
        case Log_Level::ERROR: prefix = 'E'; break;
        case Log_Level::FATAL: prefix = 'F'; break;
      }

      char user_message_buffer[MAX_LOG_OUTPUT_LENGTH];
      const auto user_result  = std::format_to_n(user_message_buffer, sizeof(user_message_buffer) - 1, format_string, std::forward<Arg_Types>(arguments)...);
      const auto user_message = std::string_view{user_message_buffer, std::min(sizeof(user_message_buffer), static_cast<std::size_t>(user_result.size))};

      user_message_buffer[user_message.size()] = '\0';

      char full_message_buffer[MAX_LOG_OUTPUT_LENGTH];
      const auto full_result  = std::format_to_n(full_message_buffer, sizeof(full_message_buffer) - 1, "[{}] {}({}:{}) >> {}\n", prefix, source_location.file_name, source_location.line, source_location.column, user_message);
      const auto full_message = std::string_view{full_message_buffer, std::min(sizeof(full_message_buffer), static_cast<std::size_t>(full_result.size))};

      full_message_buffer[full_message.size()] = '\0';

      os::write_to_console(full_message);
      // TODO: write to file[?]
    }

    template <typename... Arg_Types>
    auto debug(Log_Data<std::type_identity_t<Arg_Types>...> log_data, Arg_Types &&...arguments) noexcept -> void {
      print(Log_Level::DEBUG, log_data.format_string, log_data.source_location, std::forward<Arg_Types>(arguments)...);
    }

    template <typename... Arg_Types>
    auto info(Log_Data<std::type_identity_t<Arg_Types>...> log_data, Arg_Types &&...arguments) noexcept -> void {
      print(Log_Level::INFO, log_data.format_string, log_data.source_location, std::forward<Arg_Types>(arguments)...);
    }

    template <typename... Arg_Types>
    auto warn(Log_Data<std::type_identity_t<Arg_Types>...> log_data, Arg_Types &&...arguments) noexcept -> void {
      print(Log_Level::WARN, log_data.format_string, log_data.source_location, std::forward<Arg_Types>(arguments)...);
    }

    template <typename... Arg_Types>
    auto error(Log_Data<std::type_identity_t<Arg_Types>...> log_data, Arg_Types &&...arguments) noexcept -> void {
      print(Log_Level::ERROR, log_data.format_string, log_data.source_location, std::forward<Arg_Types>(arguments)...);
    }

    template <typename... Arg_Types>
    auto fatal(Log_Data<std::type_identity_t<Arg_Types>...> log_data, Arg_Types &&...arguments) noexcept -> void {
      print(Log_Level::FATAL, log_data.format_string, log_data.source_location, std::forward<Arg_Types>(arguments)...);
    }
  } // namespace log
} // namespace core