#include "rivendell.hpp"
#include "elf/reader.hpp"
#include "error.hpp"
#include "types.hpp"
#include <array>
#include <bit>
#include <expected>
#include <experimental/scope>
#include <span>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>

namespace rvm {

using std::experimental::scope_exit;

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
  };
}

Result<Image> Image::load(const std::string &file_name) noexcept
{
  // NOLINTNEXTLINE(readability-identifier-length,cppcoreguidelines-pro-type-vararg)
  i32 fd = open(file_name.c_str(), O_RDONLY);

  if (fd == -1) [[unlikely]] { return fail(ErrorCode::FileOpenFailed); }

  auto close_guard = scope_exit([fd] -> void { close(fd); });

  struct stat stat{};

  if (fstat(fd, &stat) != 0) [[unlikely]] { return fail(ErrorCode::InternalError, "stat() error"); }

  auto file_len = static_cast<usize>(stat.st_size);
  void *ptr = mmap(nullptr, file_len, PROT_READ, MAP_PRIVATE, fd, 0);

  if (ptr == MAP_FAILED) [[unlikely]] {
    /* "mmap failed" is < 15 bytes so no heap allocation less chance to throw :) */
    return fail(ErrorCode::AllocationFailed, "mmap failed");
  }

  auto mmap_guard = scope_exit([ptr, file_len] -> void { munmap(ptr, file_len); });

  std::span<const u8> view{ static_cast<const u8 *>(ptr), file_len };

  auto metadata = validate(view);
  if (!metadata) { return std::unexpected(metadata.error()); }

  mmap_guard.release();
  return Image(view, *metadata);
}

};// namespace rvm
