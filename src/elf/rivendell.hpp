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

  // non-copyable
  Image(const Image &) = delete;
  Image operator=(const Image &) = delete;

  Image(Image &&other) noexcept
    : _ptr(std::exchange(other._ptr, nullptr)), _file_len(std::exchange(other._file_len, 0)),
      _data(std::exchange(other._data, {})), _order(std::exchange(other._order, std::endian::native)) {};

  Image &operator=(Image &&other) noexcept
  {
    if (this != &other) {
      if (this->_ptr != nullptr) { munmap(this->_ptr, this->_file_len); }
      _ptr = std::exchange(other._ptr, nullptr);
      _file_len = std::exchange(other._file_len, 0);
      _data = std::exchange(other._data, {});
      _order = std::exchange(other._order, std::endian::native);
    }

    return *this;
  };

  ~Image()
  {
    if (_ptr != nullptr) { munmap(_ptr, _file_len); }
  }

private:
  Image(usize file_len, void *ptr, std::span<const u8> view, std::endian order = std::endian::little) noexcept
    : _ptr(ptr), _file_len(file_len), _data(view), _order(order) {};

  static Result<> validate(std::span<const u8> data) noexcept;

  void *_ptr{ nullptr };
  usize _file_len{};
  std::span<const u8> _data;
  std::endian _order{ std::endian::native };

  friend struct ImageTestAccess;
};

};// namespace rvm
