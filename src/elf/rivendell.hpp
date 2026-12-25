#pragma once

#include "common.hpp"
#include "elf/reader.hpp"
#include "error.hpp"
#include <array>
#include <fcntl.h>
#include <optional>
#include <span>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <type_traits>
#include <unistd.h>

namespace rvm {
constexpr usize ELF64_HDR_SIZE = 64;
constexpr usize EI_NIDENT      = 16;

struct Elf64_Ehdr {
    std::array<u8, EI_NIDENT> e_ident{};   /* ELF identification */
    u16                       e_type;      /* Object file type */
    u16                       e_machine;   /* Machine type */
    u32                       e_version;   /* Object file version */
    u64                       e_entry;     /* Entry point address */
    u64                       e_phoff;     /* program header offset */
    u64                       e_shoff;     /* section header offset */
    u32                       e_flags;     /* Processor-specific flags */
    u16                       e_ehsize;    /* ELF header size */
    u16                       e_phentsize; /* Size of program header entry */
    u16                       e_phnum;     /* Number of program header entries */
    u16                       e_shentsize; /* Size of section header entries */
    u16                       e_shnum;     /* Number of section header entries */
    u16                       e_shstrndx;  /* Section name string table index */
};

static_assert(sizeof(Elf64_Ehdr) == ELF64_HDR_SIZE);
static_assert(std::is_trivially_copyable_v<Elf64_Ehdr> && std::is_standard_layout_v<Elf64_Ehdr>);

class Image {
public:
    [[nodiscard]] static Result<Image> load(const std::string& file_name) noexcept;

    ~Image() noexcept {
        if (_ptr != nullptr)
            munmap(_ptr, _file_len);
    }

private:
    Image(usize file_len, void* ptr, std::span<const u8> view, Reader reader) noexcept
        : _ptr(ptr),
          _file_len(file_len),
          _data(view),
          _reader(reader) {};

    void*                 _ptr{nullptr};
    usize                 _file_len{};
    std::span<const u8>   _data{};
    std::optional<Reader> _reader;
};

}; // namespace rvm
