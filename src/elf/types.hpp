#pragma once

#include "common.hpp"
#include <array>

namespace rvm {
using Elf32_Half = u16;
using Elf64_Half = u16;

/* Types for signed and unsigned 32-bit quantities.  */
using Elf32_Word = u32;
using Elf32_Sword = i32;
using Elf64_Word = u32;
using Elf64_Sword = i32;

/* Types for signed and unsigned 64-bit quantities.  */
using Elf32_Xword = uint64_t;
using Elf32_Sxword = int64_t;
using Elf64_Xword = uint64_t;
using Elf64_Sxword = int64_t;

/* Type of addresses.  */
using Elf32_Addr = u32;
using Elf64_Addr = uint64_t;

/* Type of file offsets.  */
using Elf32_Off = u32;
using Elf64_Off = uint64_t;

/* Type for section indices, which are 16-bit quantities.  */
using Elf32_Section = u16;
using Elf64_Section = u16;

/* Type for version symbol information.  */
using Elf32_Versym = Elf32_Half;
using Elf64_Versym = Elf64_Half;

constexpr usize ELF64_HDR_SIZE = 64;

constexpr std::array<u8, 4> ELF_MAGIC = { '\x7f', 'E', 'L', 'F' };

constexpr usize EI_MAG0 = 0;
constexpr usize EI_MAG1 = 1;
constexpr usize EI_MAG2 = 2;
constexpr usize EI_MAG3 = 3;

constexpr usize EI_CLASS = 4;
constexpr usize EI_DATA = 5;
constexpr usize EI_VERSION = 6;
constexpr usize EI_OSABI = 7;
constexpr usize EI_ABIVERSION = 8;
constexpr usize EI_PAD = 9;
constexpr usize EI_NIDENT = 16;

constexpr u8 EV_CURRENT = 1;

enum class ElfClass : u8 {
  NONE = 0,
  ELF32 = 1,
  ELF64 = 2,
};

enum class ElfData : u8 {
  NONE = 0,
  LSB = 1,
  MSB = 2,
};

enum class ElfOsAbi : u8 {
  NONE = 0,
  SYSV = 0,
  HPUX = 1,
  STANDALONE = 255,
};

enum class ElfType : Elf64_Half {
  NONE = 0,
  REL = 1,
  EXEC = 2,
  DYN = 3,
  CORE = 4,
  LOOS = 0xFE00,
  HIOS = 0xFEFF,
  LOPROC = 0xFF00,
  HIPROC = 0xFFFF,
};

enum class Elf64Machine : Elf64_Half {
  NONE = 0x0000,// No machine
  MIPS = 0x0008,// MIPS64
  PARISC = 0x000F,// HP PA-RISC 2.0
  PPC64 = 0x0015,// PowerPC64
  S390 = 0x0016,// IBM s390x
  ALPHA = 0x0029,// DEC Alpha (official)
  SPARCV9 = 0x002B,// SPARC64
  IA64 = 0x0032,// Intel Itanium
  X86_64 = 0x003E,// AMD64 / Intel 64
  MMIX = 0x0050,// Donald Knuth's MMIX
  AARCH64 = 0x00B7,// ARM64
  CUDA = 0x00BE,// NVIDIA CUDA
  TILEGX = 0x00BF,// Tilera TILE-Gx
  AMDGPU = 0x00E0,// AMD GPU
  RISCV = 0x00F3,// RISC-V 64
  BPF = 0x00F7,// eBPF
  VE = 0x00FB,// NEC Vector Engine
  LOONGARCH = 0x0102,// LoongArch64
  ALPHALEGACY = 0x9026,// DEC Alpha (Linux/GNU)
};

static_assert(sizeof(Elf64Machine) == sizeof(Elf64_Half));

struct Elf64_Ehdr
{
  std::array<u8, EI_NIDENT> e_ident{}; /* ELF identification */
  ElfType e_type{}; /* Object file type */
  Elf64Machine e_machine{}; /* Machine type */
  Elf64_Word e_version{}; /* Object file version */
  Elf64_Addr e_entry{}; /* Entry point address */
  Elf64_Off e_phoff{}; /* program header offset */
  Elf64_Off e_shoff{}; /* section header offset */
  Elf64_Word e_flags{}; /* Processor-specific flags */
  Elf64_Half e_ehsize{}; /* ELF header size */
  Elf64_Half e_phentsize{}; /* Size of program header entry */
  Elf64_Half e_phnum{}; /* Number of program header entries */
  Elf64_Half e_shentsize{}; /* Size of section header entries */
  Elf64_Half e_shnum{}; /* Number of section header entries */
  Elf64_Half e_shstrndx{}; /* Section name string table index */

  [[nodiscard]] constexpr ElfClass elf_class() const noexcept { return static_cast<ElfClass>(e_ident[EI_CLASS]); }
  [[nodiscard]] constexpr ElfData elf_endianness() const noexcept { return static_cast<ElfData>(e_ident[EI_DATA]); }
  [[nodiscard]] constexpr ElfOsAbi elf_os_abi() const noexcept { return static_cast<ElfOsAbi>(e_ident[EI_OSABI]); }
  [[nodiscard]] constexpr u8 elf_version() const noexcept { return e_ident[EI_VERSION]; }
};

static_assert(sizeof(Elf64_Ehdr) == ELF64_HDR_SIZE);
static_assert(std::is_trivially_copyable_v<Elf64_Ehdr> && std::is_standard_layout_v<Elf64_Ehdr>);

constexpr usize ELF64_SECTION_HEADER_SIZE = 64;

enum class ElfSectionIndex : Elf64_Half {
  UNDEF = 0,
  LORESERVE = 0xFF00,
  LOPROC = 0xFF00,
  BEFORE = 0xFF00,
  AFTER = 0xFF01,
  HIPROC = 0xFF1F,
  LOOS = 0xFF20,
  HIOS = 0xFF3F,
  ABS = 0xFFF1,
  COMMON = 0xFFF2,
  XINDEX = 0xFFFF,
  HIRESERVE = 0xFFFF,
};

enum class ElfSectionType : Elf64_Word {
  NONE = 0,
  PROGBITS = 1,
  SYMTAB = 2,
  STRTAB = 3,
  RELA = 4,
  HASH = 5,
  DYNAMIC = 6,
  NOTE = 7,
  NOBITS = 8,
  REL = 9,
  SHLIB = 10,
  DYNSYM = 11,
  LOOS = 0x60000000,
  HIOS = 0x6FFFFFFF,
  LOPROC = 0x70000000,
  HIPROC = 0x7FFFFFFF,
};

constexpr u64 SHF_WRITE = 0x1;
constexpr u64 SHF_ALLOC = 0x2;
constexpr u64 SHF_EXECINSTR = 0x4;
constexpr u64 SHF_MASKOS = 0x0F000000;
constexpr u64 SHF_MASKPROC = 0xF0000000;

struct Elf64_Shdr
{
  Elf64_Word sh_name{}; /* Section name */
  ElfSectionType sh_type{}; /* Section type */
  Elf64_Xword sh_flags{}; /* Section attributes */
  Elf64_Addr sh_addr{}; /* Virtual address in memory */
  Elf64_Off sh_offset{}; /* Offset in file */
  Elf64_Xword sh_size{}; /* Size of the section */
  Elf64_Word sh_link{}; /* Link to other section */
  Elf64_Word sh_info{}; /* Miscellaneous information */
  Elf64_Xword sh_addralign{}; /* Address alignment boundary */
  Elf64_Xword sh_entsize{}; /* Size of entries, if section has table */
};

static_assert(sizeof(Elf64_Shdr) == ELF64_SECTION_HEADER_SIZE);

enum class ElfSymbolBinding : u8 {
  LOCAL = 0,
  GLOBAL = 1,
  WEAK = 2,
  LOOS = 10,
  HIOS = 12,
  LOPROC = 13,
  HIPROC = 15,
};

enum class ElfSymbolType : u8 {
  NOTYPE = 0,
  OBJECT = 1,
  FUNC = 2,
  SECTION = 3,
  FILE = 4,
  LOOS = 10,
  HIOS = 12,
  LOPROC = 13,
  HIPROC = 15,
};

constexpr usize ELF64_SYM_SIZE = 24;

struct Elf64_Sym
{
  Elf64_Word st_name{}; /* Symbol name */
  u8 st_info{}; /* Types and binding attributes */
  u8 st_other{}; /* Reserved */
  Elf64_Half st_shndx{}; /* Section table index */
  Elf64_Addr st_value{}; /* symbol value */
  Elf64_Xword st_size{}; /* Size of object (e.g., common) */
};

static_assert(sizeof(Elf64_Sym) == ELF64_SYM_SIZE);

enum class ElfSegmentType : Elf64_Word {
  PT_NULL = 0x00000000,
  PT_LOAD = 0x00000001,
  PT_DYNAMIC = 0x00000002,
  PT_INTERP = 0x00000003,
  PT_NOTE = 0x00000004,
  PT_SHLIB = 0x00000005,
  PT_PHDR = 0x00000006,
  PT_TLS = 0x00000007,

  // OS-specific
  PT_LOOS = 0x60000000,
  PT_GNU_EH_FRAME = 0x6474E550,
  PT_GNU_STACK = 0x6474E551,
  PT_GNU_RELRO = 0x6474E552,
  PT_GNU_PROPERTY = 0x6474E553,
  PT_GNU_SFRAME = 0x6474E554,

  // Solaris
  PT_LOSUNW = 0x6FFFFFFA,
  PT_SUNWBSS = 0x6FFFFFFA,
  PT_SUNWSTACK = 0x6FFFFFFB,
  PT_HISUNW = 0x6FFFFFFF,
  PT_HIOS = 0x6FFFFFFF,

  // Processor-specific
  PT_LOPROC = 0x70000000,
  PT_HIPROC = 0x7FFFFFFF,
};

static_assert(sizeof(ElfSegmentType) == 4);

constexpr usize ELF64_PHDR_SIZE = 56;

struct Elf64_Phdr
{
  ElfSegmentType p_type; /* Type of segment */
  Elf64_Word p_flags; /* Segment attributes */
  Elf64_Off p_offset; /* Offset in file */
  Elf64_Addr p_vaddr; /* Virtual address in memory */
  Elf64_Addr p_paddr; /* Reserved */
  Elf64_Xword p_filesz; /* Size of segment in file */
  Elf64_Xword p_memsz; /* Size of segment in memory */
  Elf64_Xword p_align; /* Alignment of segment */
};

static_assert(sizeof(Elf64_Phdr) == ELF64_PHDR_SIZE);

}// namespace rvm
