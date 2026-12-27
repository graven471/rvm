#pragma once

/*
    provides mmaped file mapping open(s) the file get the stats mmap it and manages the
    ownership of it non-copyable one owner
*/

#include "common.hpp"
#include "error.hpp"
#include <experimental/scope>
#include <fcntl.h>
#include <span>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

namespace rvm {

using std::experimental::scope_exit;

class Mapping
{
public:
  Mapping(const Mapping &) = delete;
  Mapping &operator=(const Mapping &) = delete;

  Mapping(Mapping &&other) noexcept : _ptr(std::exchange(other._ptr, nullptr)), _len(std::exchange(other._len, 0)) {}

  Mapping &operator=(Mapping &&other) noexcept
  {
    if (this != &other) {
      if (this->_ptr != nullptr) { munmap(this->_ptr, this->_len); }

      this->_ptr = std::exchange(other._ptr, nullptr);
      this->_len = std::exchange(other._len, 0);
    }

    return *this;
  }

  [[nodiscard]] static Result<Mapping> create(const std::string &file_name) noexcept
  {
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
    i32 descriptor = open(file_name.c_str(), O_RDONLY);
    if (descriptor == -1) { return fail(ErrorCode::FileOpenFailed); }

    auto close_guard = scope_exit([descriptor] { close(descriptor); });

    struct stat stat{};
    if (fstat(descriptor, &stat) != 0) { return fail(ErrorCode::InternalError, "stat() error"); }

    const auto file_size = static_cast<usize>(stat.st_size);
    if (file_size == 0) { return fail(ErrorCode::FileTooSmall); }

    void *ptr = mmap(nullptr, file_size, PROT_READ, MAP_PRIVATE, descriptor, 0);

    if (ptr == MAP_FAILED) { return fail(ErrorCode::MemoryMappingFailed); }

    return Mapping(ptr, file_size);
  }

  [[nodiscard]] constexpr usize len() const noexcept { return _len; }

  [[nodiscard]] std::span<const u8> view() const & noexcept { return { static_cast<const u8 *>(_ptr), _len }; }
  [[nodiscard]] std::span<const u8> view() const && = delete;

  ~Mapping()
  {
    if (_ptr != nullptr) { munmap(_ptr, _len); }
  }

private:
  Mapping(void *ptr, usize len) noexcept : _ptr(ptr), _len(len) {}

  void *_ptr{ nullptr };
  usize _len{};
};

}// namespace rvm
