#include "rivendell.hpp"
#include "core/mapping.hpp"
#include "core/reader.hpp"
#include "error.hpp"
#include "types.hpp"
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
  if (!std::ranges::equal(std::span{ data }.first<ELF_MAGIC.size()>(), ELF_MAGIC)) {
    return fail(ErrorCode::InvalidElfMagic);
  }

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

[[nodiscard]] Result<> Image::validate_sections(std::span<const u8> data, Elf64_Ehdr header, std::endian order) noexcept
{
  if (header.e_shnum != 0 && header.e_shoff == 0) { return fail(ErrorCode::InvalidSectionHeaderCount); }
  if (header.e_shnum == 0 && header.e_shoff != 0) { return fail(ErrorCode::InvalidSectionHeaderCount); }

  if (header.e_shnum == 0) { return {}; }

  Reader reader{ data.subspan(header.e_shoff, u64{ header.e_shnum } * header.e_shentsize) };

  /* skip SHT_NULL */
  reader.skip(header.e_shentsize);

  for (usize idx = 1; idx < header.e_shnum; ++idx) {
    auto sh_type = reader.read_unchecked<Elf64_Word>(order);
    if (sh_type == std::to_underlying(ElfSectionType::NOBITS)) {
      reader.seek((idx + 1) * header.e_shentsize);
      continue;
    }

    reader.skip(sizeof Elf64_Shdr::sh_flags + sizeof Elf64_Shdr::sh_addr);

    auto offset = reader.read_unchecked<Elf64_Off>(order);
    auto size = reader.read_unchecked<Elf64_Xword>(order);

    if (offset > data.size() || size > data.size() - offset) { return fail(ErrorCode::SectionOutOfBounds); }

    reader.skip(sizeof Elf64_Shdr::sh_link + sizeof Elf64_Shdr::sh_info);

    /* must needs to be power of two */
    auto addr_align = reader.read_unchecked<Elf64_Xword>(order);
    if (addr_align != 0 && !std::has_single_bit(addr_align)) { return fail(ErrorCode::InvalidSectionAlignment); }

    reader.skip(sizeof Elf64_Shdr::sh_entsize);
  }

  return {};
}

Result<Image::Metadata> Image::validate(std::span<const u8> data) noexcept
{
  Reader reader{ data };

  if (data.size() < ELF64_HDR_SIZE) { return fail(ErrorCode::InvalidElf); }

  /* we need this before header validation to handle endianness */
  const u8 ei_data = data[EI_DATA];

  if (ei_data != std::to_underlying(ElfData::LSB) && ei_data != std::to_underlying(ElfData::MSB)) {
    return fail(ErrorCode::InvalidElf);
  }

  const auto order = ei_data == std::to_underlying(ElfData::LSB) ? std::endian::little : std::endian::big;

  auto header = reader.deserialize<Elf64_Ehdr>(order);

  if (auto result = validate_header(data, header); !result) { return std::unexpected(result.error()); }
  if (auto result = validate_sections(data, header, order); !result) { return std::unexpected(result.error()); }

  std::optional<std::string_view> string_table = std::nullopt;

  if (header.e_shstrndx != std::to_underlying(ElfSectionIndex::UNDEF)) {
    // read and cache string table
    reader.seek(header.e_shoff + (u64{ header.e_shentsize } * header.e_shstrndx));
    auto shstrtab_header = reader.deserialize<Elf64_Shdr>(order);

    if (shstrtab_header.sh_type != ElfSectionType::STRTAB) { return fail(ErrorCode::InvalidSectionType); }

    /* we already validated each section(s) size and offset */
    auto contents = data.subspan(shstrtab_header.sh_offset, shstrtab_header.sh_size);

    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    string_table.emplace(reinterpret_cast<const char *>(contents.data()), contents.size());
  }

  return Metadata{
    .order = order,
    .string_table = string_table,
  };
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
