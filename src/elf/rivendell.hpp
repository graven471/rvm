#pragma once

#include "common.hpp"
#include "core/mapping.hpp"
#include "elf/types.hpp"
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

struct Section
{
  usize index{};
  std::string_view name;
  Elf64_Shdr header{};
  std::span<const u8> data;
};

class Image
{
public:
  [[nodiscard]] static Result<Image> load(const std::string &file_name) noexcept;
  [[nodiscard]] Elf64_Ehdr header() const noexcept;
  void sections() const noexcept;

private:
  struct Metadata
  {
    std::endian order{ std::endian::native };
    u64 ph_off{};
    u64 sh_off{};
    u16 ph_num{};
    u16 sh_num{};
    u16 e_shstrndx{};
  };

  Image(Mapping mapping, Metadata metadata) noexcept : _mapping(std::move(mapping)), _metadata(metadata) {}
  static Result<Metadata> validate(std::span<const u8> data) noexcept;

  [[nodiscard]] Elf64_Shdr read_section_header(usize index) const noexcept;
  [[nodiscard]] std::string_view read_string_table(const Elf64_Shdr &string_hdr) const noexcept;

  Mapping _mapping;
  Metadata _metadata{};

  friend struct ImageTestAccess;
};

};// namespace rvm
