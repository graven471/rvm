#include "rivendell.hpp"
#include "core/mapping.hpp"
#include "core/reader.hpp"
#include "error.hpp"
#include "types.hpp"
#include <array>
#include <bit>
#include <cassert>
#include <exception>
#include <expected>
#include <print>
#include <span>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>

namespace rvm {

Result<Image::Metadata> Image::validate(std::span<const u8> data) noexcept
{
  if (data.size() < ELF64_HDR_SIZE) { return fail(ErrorCode::InvalidElf); }

  Reader reader{ data };

  const auto ident = reader.read_raw_unchecked<std::array<u8, EI_NIDENT>>();

  if (!std::ranges::equal(std::span{ ident }.first<ELF_MAGIC.size()>(), ELF_MAGIC)) {
    return fail(ErrorCode::InvalidElfMagic);
  }

  if (std::get<EI_CLASS>(ident) != std::to_underlying(ElfClass::ELF64)) { return fail(ErrorCode::InvalidElfClass); }

  if (std::get<EI_VERSION>(ident) != EV_CURRENT) { return fail(ErrorCode::InvalidElfVersion); }

  const u8 ei_data = std::get<EI_DATA>(ident);

  if (ei_data != std::to_underlying(ElfData::LSB) && ei_data != std::to_underlying(ElfData::MSB)) {
    return fail(ErrorCode::InvalidElf);
  }

  const auto order = ei_data == std::to_underlying(ElfData::LSB) ? std::endian::little : std::endian::big;

  /* skip e_type and e_machine */
  reader.skip(sizeof(Elf64_Half) + sizeof(Elf64_Half));

  const auto version = reader.read_unchecked<Elf64_Word>(order);
  if (version != EV_CURRENT) { return fail(ErrorCode::InvalidElfVersion); }

  /* skip e_entry */
  reader.skip(sizeof(Elf64_Addr));

  const auto ph_off = reader.read_unchecked<Elf64_Off>(order);
  const auto sh_off = reader.read_unchecked<Elf64_Off>(order);

  /* skip flags */
  reader.skip(sizeof(Elf64_Word));

  if (reader.read_unchecked<Elf64_Half>(order) != ELF64_HDR_SIZE) { return fail(ErrorCode::InvalidElfHeaderSize); }

  /* size of the each program header */
  const auto phent_size = reader.read_unchecked<Elf64_Half>(order);
  if (phent_size != 0 && phent_size != ELF64_PHDR_SIZE) { return fail(ErrorCode::InvalidProgramHeaderSize); }

  /* number of program header entries */
  const auto ph_num = reader.read_unchecked<Elf64_Half>(order);

  if (ph_off > data.size() || u64{ ph_num } * ELF64_PHDR_SIZE > data.size() - ph_off) {
    return fail(ErrorCode::InvalidProgramHeaderOffset);
  }

  /* size of the each section header */
  const auto sh_entsize = reader.read_unchecked<Elf64_Half>(order);
  if (sh_off != 0 && sh_entsize != ELF64_SECTION_HEADER_SIZE) { return fail(ErrorCode::InvalidSectionHeaderSize); }

  /* number of section header entries */
  const auto sh_num = reader.read_unchecked<Elf64_Half>(order);

  if (sh_off > data.size() || u64{ sh_num } * ELF64_SECTION_HEADER_SIZE > data.size() - sh_off) {
    return fail(ErrorCode::SectionHeaderTableOutOfBounds);
  }

  const auto shstrndx = reader.read_unchecked<Elf64_Half>(order);

  if (shstrndx != std::to_underlying(ElfSectionIndex::UNDEF) && shstrndx >= sh_num) {
    return fail(ErrorCode::InvalidSectionNameIndex);
  }

  return Metadata{
    .order = order,
    .ph_off = ph_off,
    .sh_off = sh_off,
    .ph_num = ph_num,
    .sh_num = sh_num,
    .e_shstrndx = shstrndx,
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

[[nodiscard]] Elf64_Ehdr Image::header() const noexcept
{
  const auto order = _metadata.order;
  Reader reader{ _mapping.view() };

  return Elf64_Ehdr{
    .e_ident = reader.read_raw_unchecked<std::array<u8, EI_NIDENT>>(),
    .e_type = static_cast<ElfType>(reader.read_unchecked<Elf64_Half>(order)),
    .e_machine = reader.read_unchecked<u16>(order),
    .e_version = reader.read_unchecked<Elf64_Word>(order),
    .e_entry = reader.read_unchecked<Elf64_Addr>(order),
    .e_phoff = reader.read_unchecked<Elf64_Off>(order),
    .e_shoff = reader.read_unchecked<Elf64_Off>(order),
    .e_flags = reader.read_unchecked<u32>(order),
    .e_ehsize = reader.read_unchecked<Elf64_Half>(order),
    .e_phentsize = reader.read_unchecked<Elf64_Half>(order),
    .e_phnum = reader.read_unchecked<Elf64_Half>(order),
    .e_shentsize = reader.read_unchecked<Elf64_Half>(order),
    .e_shnum = reader.read_unchecked<Elf64_Half>(order),
    .e_shstrndx = reader.read_unchecked<Elf64_Half>(order),
  };
}

[[nodiscard]] Elf64_Shdr Image::read_section_header(usize index) const noexcept
{
  assert(index < _metadata.sh_num);
  const auto order = _metadata.order;

  /* sh_off is the starting offset of section header in file view */
  auto view =
    _mapping.view().subspan(_metadata.sh_off + (index * ELF64_SECTION_HEADER_SIZE), ELF64_SECTION_HEADER_SIZE);

  Reader reader{ view };

  return Elf64_Shdr{
    .sh_name = reader.read_unchecked<Elf64_Word>(order),
    .sh_type = static_cast<ElfSectionType>(reader.read_unchecked<Elf64_Word>(order)),
    .sh_flags = reader.read_unchecked<Elf64_Xword>(order),
    .sh_addr = reader.read_unchecked<Elf64_Addr>(order),
    .sh_offset = reader.read_unchecked<Elf64_Off>(order),
    .sh_size = reader.read_unchecked<Elf64_Xword>(order),
    .sh_link = reader.read_unchecked<Elf64_Word>(order),
    .sh_info = reader.read_unchecked<Elf64_Word>(order),
    .sh_addralign = reader.read_unchecked<Elf64_Xword>(order),
    .sh_entsize = reader.read_unchecked<Elf64_Xword>(order),
  };
}

/* (todo): parse and cache this in validate() */
[[nodiscard]] std::string_view Image::read_string_table(const Elf64_Shdr &string_hdr) const noexcept
{
  assert(string_hdr.sh_type == ElfSectionType::STRTAB);
  if (_metadata.e_shstrndx == 0) { return "CAFEBABE"; }

  if (string_hdr.sh_offset > _mapping.len() || string_hdr.sh_size > _mapping.len() - string_hdr.sh_offset) {
    return "CAFEBABE";
  }

  auto data = _mapping.view().subspan(string_hdr.sh_offset, string_hdr.sh_size);

  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
  return std::string_view{ reinterpret_cast<const char *>(data.data()), data.size() };
}

void Image::sections() const noexcept
{
  auto view = _mapping.view();

  Elf64_Shdr string_header = read_section_header(_metadata.e_shstrndx);
  std::string_view string_table = read_string_table(string_header);

  if (string_table == "CAFEBABE") { std::terminate(); }

  for (usize i = 0; i < _metadata.sh_num; ++i) {
    auto header = read_section_header(i);

    if (header.sh_type != ElfSectionType::NOBITS
        && (header.sh_offset > view.size() || header.sh_size > view.size() - header.sh_offset)) {
      // return error
      std::terminate();
    }

    auto name = string_table.substr(header.sh_name);

    Section sec = {
      .index = i,
      .name = name.substr(0, name.find('\0')),
      .header = header,
      .data = header.sh_type == ElfSectionType::NOBITS ? std::span<const u8>{}
                                                       : view.subspan(header.sh_offset, header.sh_size),
    };

    std::println("name = {}, attrs = {}", sec.name, sec.header.sh_flags);
  }
}

};// namespace rvm
