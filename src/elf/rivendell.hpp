#pragma once

#include "common.hpp"
#include "error.hpp"
#include <bit>
#include <fcntl.h>
#include <span>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

namespace rvm {

class Image
{
public:
  [[nodiscard]] static Result<Image> load(const std::string &file_name) noexcept;

  // I hate c++ copy semantics passionately
  Image(const Image &) = delete;
  Image &operator=(const Image &) = delete;

  Image(Image &&other) noexcept : _data(std::exchange(other._data, {})), _metadata(std::exchange(other._metadata, {}))
  {}

  Image &operator=(Image &&other) noexcept
  {
    if (this != &other) {

      if (!_data.empty()) {
        // munmap takes void*; we own this mapping
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
        munmap(const_cast<u8 *>(_data.data()), _data.size());
      }

      _data = std::exchange(other._data, {});
      _metadata = std::exchange(other._metadata, {});
    }

    return *this;
  }

  ~Image()
  {
    if (!_data.empty()) {
      // munmap takes void*; we own this mapping
      // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
      munmap(const_cast<u8 *>(_data.data()), _data.size());
    }
  }

private:
  struct Metadata
  {
    std::endian order{ std::endian::native };
    u64 ph_off{};
    u64 sh_off{};
    u64 ph_num{};
    u64 sh_num{};
  };

  Image(std::span<const u8> view, Metadata metadata) noexcept : _data(view), _metadata(metadata) {}

  static Result<Metadata> validate(std::span<const u8> data) noexcept;

  std::span<const u8> _data;
  Metadata _metadata{};

  friend struct ImageTestAccess;
};

};// namespace rvm
