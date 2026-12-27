#pragma once

#include "common.hpp"
#include "core/mapping.hpp"
#include "elf/types.hpp"
#include "error.hpp"
#include <fcntl.h>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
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

  [[nodiscard]] constexpr auto type() const noexcept { return static_cast<ElfSectionType>(header.sh_type); }

  [[nodiscard]] constexpr auto size() const noexcept { return header.sh_size; }

  [[nodiscard]] constexpr auto file_size() const noexcept { return data.size_bytes(); }

  [[nodiscard]] constexpr auto address() const noexcept { return header.sh_addr; }

  [[nodiscard]] constexpr auto alignment() const noexcept { return header.sh_addralign; }

  [[nodiscard]] constexpr bool is_nobits() const noexcept { return type() == ElfSectionType::NOBITS; }

  [[nodiscard]] constexpr bool is_allocated() const noexcept { return (header.sh_flags & SHF_ALLOC) != 0; }

  [[nodiscard]] constexpr bool is_writable() const noexcept { return (header.sh_flags & SHF_WRITE) != 0; }

  [[nodiscard]] constexpr bool is_executable() const noexcept { return (header.sh_flags & SHF_EXECINSTR) != 0; }
};

struct Segment
{
  usize index{};
  Elf64_Phdr header{};
  std::span<const u8> data;
};

class Image
{
public:
  [[nodiscard]] static Result<Image> load(const std::string &file_name) noexcept;
  [[nodiscard]] Elf64_Ehdr header() const noexcept { return _metadata.header; }

  [[nodiscard]] auto sections() const & noexcept
  {
    return std::views::iota(usize{ 0 }, usize{ _metadata.header.e_shnum }) | std::views::drop(1)
           | std::views::transform([this](usize index) noexcept { return parse_section(index); });
  }

  [[nodiscard]] auto sections() const && = delete;

  [[nodiscard]] auto segments() const & noexcept
  {
    return std::views::iota(usize{ 0 }, usize{ _metadata.header.e_phnum }) | std::views::drop(1)
           | std::views::transform([this](usize index) noexcept { return parse_segment(index); });
  }

  [[nodiscard]] auto segments() const && = delete;

private:
  struct Metadata
  {
    Elf64_Ehdr header{};
    std::optional<std::string_view> string_table;
  };

  Image(Mapping mapping, Metadata metadata) noexcept : _mapping(std::move(mapping)), _metadata(metadata) {}
  static Result<Metadata> validate(std::span<const u8> data) noexcept;

  [[nodiscard]] Elf64_Shdr read_section_header(usize index) const noexcept;
  [[nodiscard]] std::string_view read_string_table(const Elf64_Shdr &string_hdr) const noexcept;

  [[nodiscard]] Result<> static validate_header(std::span<const u8> data, Elf64_Ehdr &header) noexcept;
  [[nodiscard]] Result<> static validate_sections(std::span<const u8> data, Elf64_Ehdr header) noexcept;
  [[nodiscard]] Result<> static validate_segments(std::span<const u8> data, Elf64_Ehdr header) noexcept;

  [[nodiscard]] Section parse_section(usize index) const noexcept;
  [[nodiscard]] Segment parse_segment(usize index) const noexcept;

  Mapping _mapping;
  Metadata _metadata{};

  friend struct ImageTestAccess;
};

};// namespace rvm

template<> struct std::formatter<rvm::Section>
{
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const rvm::Section &section, std::format_context &ctx) const
  {
    const auto &hdr = section.header;

    return std::format_to(ctx.out(),
      "Section [{}]\n"
      "  Name:          {}\n"
      "  Type:          {:#010x}\n"
      "  Flags:         {:#018x}\n"
      "  Address:       {:#018x}\n"
      "  Offset:        {:#018x}\n"
      "  Size:          {:#018x}\n"
      "  Link:          {}\n"
      "  Info:          {}\n"
      "  Alignment:     {:#018x}\n"
      "  Entry size:    {:#018x}\n"
      "  Data size:     {} bytes",
      section.index,
      section.name,
      std::to_underlying(hdr.sh_type),
      hdr.sh_flags,
      hdr.sh_addr,
      hdr.sh_offset,
      hdr.sh_size,
      hdr.sh_link,
      hdr.sh_info,
      hdr.sh_addralign,
      hdr.sh_entsize,
      section.data.size());
  }
};

template<> struct std::formatter<rvm::Segment>
{
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const rvm::Segment &segment, std::format_context &ctx) const
  {
    const auto &hdr = segment.header;

    return std::format_to(ctx.out(),
      "Segment [{}]\n"
      "  Type:          {:#010x}\n"
      "  Flags:         {:#010x}\n"
      "  Offset:        {:#018x}\n"
      "  Virtual addr:  {:#018x}\n"
      "  Physical addr: {:#018x}\n"
      "  File size:     {:#018x}\n"
      "  Memory size:   {:#018x}\n"
      "  Alignment:     {:#018x}\n"
      "  Data size:     {} bytes",
      segment.index,
      std::to_underlying(hdr.p_type),
      hdr.p_flags,
      hdr.p_offset,
      hdr.p_vaddr,
      hdr.p_paddr,
      hdr.p_filesz,
      hdr.p_memsz,
      hdr.p_align,
      segment.data.size());
  }
};

template<> struct std::formatter<rvm::Elf64_Ehdr>
{
  constexpr auto parse(std::format_parse_context &ctx) { return ctx.begin(); }

  auto format(const rvm::Elf64_Ehdr &hdr, std::format_context &ctx) const
  {
    auto out = std::format_to(ctx.out(), "ELF Header:\n  Ident:             ");

    for (const auto byte : hdr.e_ident) { out = std::format_to(out, "{:02x} ", byte); }

    return std::format_to(out,
      "\n"
      "  Type:              {:#06x}\n"
      "  Machine:           {:#06x}\n"
      "  Version:           {:#010x}\n"
      "  Entry point:       {:#018x}\n"
      "  Program hdr off:   {:#018x}\n"
      "  Section hdr off:   {:#018x}\n"
      "  Flags:             {:#010x}\n"
      "  ELF header size:   {} bytes\n"
      "  Program hdr size:  {} bytes\n"
      "  Program hdr count: {}\n"
      "  Section hdr size:  {} bytes\n"
      "  Section hdr count: {}\n"
      "  String table idx:  {}",
      std::to_underlying(hdr.e_type),
      std::to_underlying(hdr.e_machine),
      hdr.e_version,
      hdr.e_entry,
      hdr.e_phoff,
      hdr.e_shoff,
      hdr.e_flags,
      hdr.e_ehsize,
      hdr.e_phentsize,
      hdr.e_phnum,
      hdr.e_shentsize,
      hdr.e_shnum,
      hdr.e_shstrndx);
  }
};
