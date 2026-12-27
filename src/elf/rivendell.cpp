/*
ELF FILE ON DISK
+-------------------------+
| ELF Header              |
+-------------------------+
| Program Header Table    |
+-------------------------+
| .interp                 |
| .dynsym                 |
| .dynstr                 |
| .rela.dyn               |
+-------------------------+
| .init                   |
| .plt                    |
| .text        <- main()  |
| .fini                   |
+-------------------------+
| .rodata      <- msg     |
| .eh_frame               |
+-------------------------+
| .dynamic                |
| .got                    |
| .data        <- x       |
+-------------------------+
| .symtab                 |
| .strtab                 |
| .shstrtab               |
+-------------------------+
| Section Header Table    |
+-------------------------+
*/

#include "rivendell.hpp"
#include "core/mapping.hpp"
#include "core/reader.hpp"
#include "error.hpp"
#include "types.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <expected>
#include <optional>
#include <span>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>

namespace rvm {

[[nodiscard]] Result<> Image::validate_header(std::span<const u8> data, Elf64_Ehdr &header) noexcept
{
  if (data.size() < ELF64_HDR_SIZE) { return fail(ErrorCode::InvalidElf); }

  if (!std::ranges::equal(std::span{ header.e_ident }.first<ELF_MAGIC.size()>(), ELF_MAGIC)) {
    return fail(ErrorCode::InvalidElfMagic);
  }

  /* we need this before header validation to handle endianness */
  const u8 ei_data = data[EI_DATA];
  if (ei_data != std::to_underlying(ElfData::LSB)) { return fail(ErrorCode::InvalidElf); }

  if (data[EI_CLASS] != std::to_underlying(ElfClass::ELF64)) { return fail(ErrorCode::InvalidElfClass); }
  if (data[EI_VERSION] != EV_CURRENT) { return fail(ErrorCode::InvalidElfVersion); }

  if (header.e_type == ElfType::NONE) { return fail(ErrorCode::InvalidElfType); }
  if (header.e_version != EV_CURRENT) { return fail(ErrorCode::InvalidElfVersion); }
  if (header.e_ehsize != ELF64_HDR_SIZE) { return fail(ErrorCode::InvalidElfHeaderSize); }

  if (header.e_phoff == 0 && header.e_phnum != 0) { return fail(ErrorCode::InvalidProgramHeaderCount); }

  /* size of the each program header != 0 check because segments are optional */
  if (header.e_phentsize != 0 && header.e_phentsize != ELF64_PHDR_SIZE) {
    return fail(ErrorCode::InvalidProgramHeaderSize);
  }

  if (header.e_phoff > data.size() || u64{ header.e_phnum } * header.e_phentsize > data.size() - header.e_phoff) {
    return fail(ErrorCode::InvalidProgramHeaderOffset);
  }

  /* what? */
  if (header.e_shoff == 0 && header.e_shnum != 0) { return fail(ErrorCode::InvalidSectionHeaderCount); }

  /* size of the each section header != 0 because sections are optional */
  if (header.e_shoff != 0 && header.e_shentsize != ELF64_SECTION_HEADER_SIZE) {
    return fail(ErrorCode::InvalidSectionHeaderSize);
  }

  /* (todo): investigate about this */
  if (header.e_shoff != 0 && header.e_shnum == 0) { return fail(ErrorCode::InvalidSectionHeaderCount); }

  if (header.e_shoff > data.size() || u64{ header.e_shnum } * header.e_shentsize > data.size() - header.e_shoff) {
    return fail(ErrorCode::SectionHeaderTableOutOfBounds);
  }

  if (header.e_shstrndx != std::to_underlying(ElfSectionIndex::UNDEF) && header.e_shstrndx >= header.e_shnum) {
    return fail(ErrorCode::InvalidSectionNameIndex);
  }

  return {};
}

[[nodiscard]] Result<> Image::validate_sections(std::span<const u8> data, Elf64_Ehdr header) noexcept
{
  if (header.e_shnum == 0) { return {}; }

  Reader reader{ data.subspan(header.e_shoff, u64{ header.e_shnum } * header.e_shentsize) };

  for (usize idx = 1; idx < header.e_shnum; ++idx) {
    reader.seek(idx * header.e_shentsize);

    reader.skip(sizeof Elf64_Shdr::sh_name);
    auto sh_type = reader.read_unchecked<Elf64_Word>();

    if (sh_type == std::to_underlying(ElfSectionType::NONE)) { continue; }

    reader.skip(sizeof Elf64_Shdr::sh_flags);

    auto addr = reader.read_unchecked<Elf64_Addr>();
    auto offset = reader.read_unchecked<Elf64_Off>();
    auto size = reader.read_unchecked<Elf64_Xword>();

    if (sh_type != std::to_underlying(ElfSectionType::NOBITS)) {
      if (offset > data.size() || size > data.size() - offset) { return fail(ErrorCode::SectionOutOfBounds); }
    }

    reader.skip(sizeof Elf64_Shdr::sh_link + sizeof Elf64_Shdr::sh_info);

    auto addr_align = reader.read_unchecked<Elf64_Xword>();

    if (addr_align != 0 && (!std::has_single_bit(addr_align) || (addr & (addr_align - 1)) != 0)) {
      return fail(ErrorCode::InvalidSectionAlignment);
    }
  }

  return {};
}

[[nodiscard]] Result<> Image::validate_segments(std::span<const u8> data, Elf64_Ehdr header) noexcept
{
  if (header.e_phnum == 0) { return {}; }
  /*
    File offset
   0x0000  +-------------------------+
           | Elf64_Ehdr              |
           |                         |
   0x0040  +-------------------------+ <-- phdrs.data()
           | Elf64_Phdr[0]           |  ^
   0x0078  +-------------------------+  |
           | Elf64_Phdr[1]           |  |
   0x00B0  +-------------------------+  |
           | Elf64_Phdr[2]           |  | phdrs.size()
   0x00E8  +-------------------------+  |
           | ...                     |  |
           +-------------------------+  |
           | Elf64_Phdr[n - 1]       |  v
           +-------------------------+ <-- phdrs.data() + phdrs.size()
           |                         |
           | Other ELF contents      |
           |                         |
           +-------------------------+
   */
  auto phdrs = data.subspan(header.e_phoff, u64{ header.e_phnum } * header.e_phentsize);
  Reader reader{ phdrs };

  /* (todo): do more validation */
  for (usize idx = 0; idx < header.e_phnum; ++idx) {
    auto phdr = reader.read_raw_unchecked<Elf64_Phdr>();
    if (phdr.p_type == ElfSegmentType::PT_NULL) { continue; }

    if (phdr.p_filesz != 0) {
      if (phdr.p_offset > data.size()) { return fail(ErrorCode::InvalidProgramHeaderOffset); }
      if (phdr.p_filesz > data.size() - phdr.p_offset) { return fail(ErrorCode::InvalidProgramHeaderSize); }
    }

    if (phdr.p_align > 1 && !std::has_single_bit(phdr.p_align)) { return fail(ErrorCode::InvalidSegmentAlignment); }
  }

  return {};
}

Result<Image::Metadata> Image::validate(std::span<const u8> data) noexcept
{
  Reader reader{ data };

  auto header = reader.read_raw_unchecked<Elf64_Ehdr>();

  if (auto result = validate_header(data, header); !result) { return std::unexpected(result.error()); }
  if (auto result = validate_sections(data, header); !result) { return std::unexpected(result.error()); }
  if (auto result = validate_segments(data, header); !result) { return std::unexpected(result.error()); }

  std::optional<std::string_view> string_table = std::nullopt;

  if (header.e_shstrndx != std::to_underlying(ElfSectionIndex::UNDEF)) {
    // read and cache string table
    reader.seek(header.e_shoff + (u64{ header.e_shentsize } * header.e_shstrndx));
    auto shstrtab_header = reader.read_raw_unchecked<Elf64_Shdr>();

    if (shstrtab_header.sh_type != ElfSectionType::STRTAB) { return fail(ErrorCode::InvalidSectionType); }

    /* we already validated each section(s) size and offset */
    auto contents = data.subspan(shstrtab_header.sh_offset, shstrtab_header.sh_size);

    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    string_table.emplace(reinterpret_cast<const char *>(contents.data()), contents.size());
  }

  return Metadata{
    .header = header,
    .string_table = string_table,
  };
}


[[nodiscard]] Section Image::parse_section(usize index) const noexcept
{
  const auto &hdr = _metadata.header;
  assert(index < hdr.e_shnum);

  Reader reader{
    _mapping.view().subspan(hdr.e_shoff + (u64{ index } * hdr.e_shentsize), hdr.e_shentsize),
  };

  auto section_hdr = reader.read_raw_unchecked<Elf64_Shdr>();
  std::string_view name;

  if (_metadata.string_table) [[likely]] {
    name = _metadata.string_table->substr(section_hdr.sh_name);
    name = name.substr(0, name.find('\0'));
  }

  auto contents = section_hdr.sh_type == ElfSectionType::NOBITS
                    ? std::span<const u8>{}
                    : _mapping.view().subspan(section_hdr.sh_offset, section_hdr.sh_size);

  return Section{
    .index = index,
    .name = name,
    .header = section_hdr,
    .data = contents,
  };
}

[[nodiscard]] Segment Image::parse_segment(usize index) const noexcept
{
  const auto &hdr = _metadata.header;
  assert(index < hdr.e_phnum);

  Reader reader{ _mapping.view().subspan(hdr.e_phoff + (u64{ index } * hdr.e_phentsize), hdr.e_phentsize) };

  auto program_hdr = reader.read_raw_unchecked<Elf64_Phdr>();

  auto contents = program_hdr.p_type == ElfSegmentType::PT_NULL || program_hdr.p_filesz == 0
                    ? std::span<const u8>{}
                    : _mapping.view().subspan(program_hdr.p_offset, program_hdr.p_filesz);

  return Segment{ .index = index, .header = program_hdr, .data = contents };
}

Result<Image> Image::load(const std::string &file_name) noexcept
{
  auto mapping = Mapping::create(file_name);
  if (!mapping) { return std::unexpected(mapping.error()); }

  auto metadata = validate(mapping->view());
  if (!metadata) { return std::unexpected(metadata.error()); }

  return Image(std::move(*mapping), *metadata);
}

};// namespace rvm
