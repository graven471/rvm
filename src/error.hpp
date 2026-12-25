#pragma once

#include "common.hpp"
#include <expected>
#include <format>
#include <source_location>
#include <string>
#include <string_view>
#include <utility>

namespace rvm {

enum class ErrorCode : u16
{
  // Filesystem
  FileNotFound,
  FileOpenFailed,
  FileReadFailed,

  // Loader
  InvalidElf,
  InvalidArchitecture,
  UnsupportedFormat,
  InvalidSegment,

  // Memory
  AllocationFailed,
  InvalidMemoryRegion,
  OverlappingMemoryRegion,

  // Machine
  InvalidConfiguration,
  DeviceInitializationFailed,
  UnsupportedFeature,

  // Internal
  InternalError,
};

[[nodiscard]] constexpr std::string_view to_string(ErrorCode code) noexcept
{
  using enum ErrorCode;

  switch(code)
  {
    case FileNotFound:
      return "File not found";
    case FileOpenFailed:
      return "Failed to open file";
    case FileReadFailed:
      return "Failed to read file";
    case InvalidElf:
      return "Invalid ELF";
    case InvalidArchitecture:
      return "Invalid architecture";
    case UnsupportedFormat:
      return "Unsupported format";
    case InvalidSegment:
      return "Invalid segment";
    case AllocationFailed:
      return "Memory allocation failed";
    case InvalidMemoryRegion:
      return "Invalid memory region";
    case OverlappingMemoryRegion:
      return "Overlapping memory region";
    case InvalidConfiguration:
      return "Invalid configuration";
    case DeviceInitializationFailed:
      return "Device initialization failed";
    case UnsupportedFeature:
      return "Unsupported feature";
    case InternalError:
      return "Internal error";
  }

  return "Unknown error";
}

struct Error
{
  ErrorCode            code;
  std::string          message;
  std::source_location location;

  explicit Error(ErrorCode code, std::string message = {}, std::source_location location = std::source_location::current()) noexcept
      : code{code}
      , message{std::move(message)}
      , location{location}
  {
  }
};

template <typename T = void>
using Result = std::expected<T, Error>;

[[nodiscard]]
inline std::unexpected<Error> fail(ErrorCode code,
    std::string                              message  = {},
    std::source_location                     location = std::source_location::current()) noexcept
{
  return std::unexpected{Error{code, std::move(message), location}};
}

}  // namespace rvm

template <>
struct std::formatter<rvm::Error>
{
  constexpr auto parse(std::format_parse_context& ctx) { return ctx.begin(); }

  auto format(const rvm::Error& error, std::format_context& ctx) const
  {
    const auto& loc = error.location;

    return std::format_to(ctx.out(),
        "[error] {}{}{}\n"
        "  at {}:{}:{}\n"
        "  in {}",
        rvm::to_string(error.code), error.message.empty() ? "" : ": ", error.message, loc.file_name(), loc.line(),
        loc.column(), loc.function_name());
  }
};
