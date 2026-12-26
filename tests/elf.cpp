#include "elf/rivendell.hpp"
#include "elf/types.hpp"

#include <catch2/catch_get_random_seed.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

#include <bit>
#include <cstdlib>
#include <cstring>
#include <elf.h>
#include <random>
#include <span>
#include <string>
#include <unistd.h>
#include <vector>

namespace rvm {

struct ImageTestAccess
{
  static Result<> validate(std::span<const u8> data) noexcept { return Image::validate(data); }
};

}// namespace rvm

namespace {

using Bytes = std::vector<u8>;

enum class Table { none, program, section };

Bytes elf64(bool big, Table table = Table::none)
{
  const auto order = big ? std::endian::big : std::endian::little;

  const auto encode = [order](auto value) { return order == std::endian::native ? value : std::byteswap(value); };

  Elf64_Ehdr h{};

  std::memcpy(h.e_ident, ELFMAG, SELFMAG);

  h.e_ident[EI_CLASS] = ELFCLASS64;
  h.e_ident[EI_DATA] = big ? ELFDATA2MSB : ELFDATA2LSB;
  h.e_ident[EI_VERSION] = EV_CURRENT;

  h.e_type = encode(Elf64_Half{ ET_DYN });
  h.e_machine = encode(Elf64_Half{ EM_PPC64 });
  h.e_version = encode(Elf64_Word{ EV_CURRENT });
  h.e_ehsize = encode(Elf64_Half{ sizeof h });

  usize size = sizeof h;

  if (table == Table::program) {
    h.e_phoff = encode(Elf64_Off{ sizeof h });
    h.e_phentsize = encode(Elf64_Half{ sizeof(Elf64_Phdr) });
    h.e_phnum = encode(Elf64_Half{ 1 });

    size += sizeof(Elf64_Phdr);
  } else if (table == Table::section) {
    h.e_shoff = encode(Elf64_Off{ sizeof h });
    h.e_shentsize = encode(Elf64_Half{ sizeof(Elf64_Shdr) });
    h.e_shnum = encode(Elf64_Half{ 1 });

    size += sizeof(Elf64_Shdr);
  }

  Bytes bytes(size);

  std::memcpy(bytes.data(), &h, sizeof h);

  return bytes;
}

bool valid(std::span<const u8> data) { return static_cast<bool>(rvm::ImageTestAccess::validate(data)); }

// File-backed integration tests only.
bool loads(const Bytes &bytes)
{
  char path[] = "/tmp/rvm-elf-XXXXXX";

  const int fd = ::mkstemp(path);
  REQUIRE(fd >= 0);

  struct Cleanup
  {
    const char *path;

    ~Cleanup() { ::unlink(path); }
  } cleanup{ path };

  const auto written = ::write(fd, bytes.data(), bytes.size());
  const int status = ::close(fd);

  REQUIRE(written == static_cast<ssize_t>(bytes.size()));
  REQUIRE(status == 0);

  return static_cast<bool>(rvm::Image::load(std::string{ path }));
}

}// namespace

// -----------------------------------------------------------------------------
// Header validation
// -----------------------------------------------------------------------------

TEST_CASE("ELF64 accepts valid headers", "[image][validate]")
{
  const bool big = GENERATE(false, true);

  const auto table = GENERATE(Table::none, Table::program, Table::section);

  CAPTURE(big, static_cast<int>(table));

  REQUIRE(valid(elf64(big, table)));
}

TEST_CASE("ELF64 rejects invalid headers", "[image][validate]")
{
  const bool big = GENERATE(false, true);

  CAPTURE(big);

  auto bytes = elf64(big);

  SECTION("bad magic") { bytes[EI_MAG3] = 'X'; }

  SECTION("ELF32 class") { bytes[EI_CLASS] = ELFCLASS32; }

  SECTION("unspecified byte order") { bytes[EI_DATA] = ELFDATANONE; }

  SECTION("invalid ident version") { bytes[EI_VERSION] = EV_NONE; }

  REQUIRE_FALSE(valid(bytes));
}

TEST_CASE("ELF64 rejects truncated headers", "[image][validate]")
{
  const bool big = GENERATE(false, true);

  const auto len = GENERATE(range(usize{ 0 }, usize{ sizeof(Elf64_Ehdr) }));

  CAPTURE(big, len);

  const auto bytes = elf64(big);
  const std::span<const u8> data{ bytes };

  REQUIRE_FALSE(valid(data.first(len)));
}

// -----------------------------------------------------------------------------
// Program and section header tables
// -----------------------------------------------------------------------------

TEST_CASE("ELF64 validates table bounds", "[image][validate][tables]")
{
  const bool big = GENERATE(false, true);

  const auto table = GENERATE(Table::program, Table::section);

  CAPTURE(big, static_cast<int>(table));

  const auto bytes = elf64(big, table);
  const std::span<const u8> data{ bytes };

  SECTION("table ends exactly at EOF") { REQUIRE(valid(data)); }

  SECTION("table is one byte short") { REQUIRE_FALSE(valid(data.first(data.size() - 1))); }
}

// -----------------------------------------------------------------------------
// Endianness
// -----------------------------------------------------------------------------

TEST_CASE("ELF64 accepts equivalent byte orders", "[image][validate][endian]")
{
  const auto table = GENERATE(Table::none, Table::program, Table::section);

  CAPTURE(static_cast<int>(table));

  const auto little = elf64(false, table);
  const auto big = elf64(true, table);

  REQUIRE(little.size() == big.size());
  REQUIRE(little != big);

  REQUIRE(valid(little));
  REQUIRE(valid(big));
}

// -----------------------------------------------------------------------------
// Randomized valid input properties
// -----------------------------------------------------------------------------

TEST_CASE("ELF64 accepts valid headers with trailing data", "[image][validate][random]")
{
  const auto seed = Catch::getSeed();

  std::mt19937 rng{ seed };

  std::uniform_int_distribution<int> table_dist{ 0, 2 };
  std::uniform_int_distribution<usize> size_dist{ 0, 4096 };
  std::bernoulli_distribution endian_dist{ 0.5 };

  for (int i = 0; i < 1000; ++i) {
    const bool big = endian_dist(rng);
    const auto table = static_cast<Table>(table_dist(rng));
    const auto extra = size_dist(rng);

    CAPTURE(seed, i, big, static_cast<int>(table), extra);

    auto bytes = elf64(big, table);

    bytes.resize(bytes.size() + extra);

    REQUIRE(valid(bytes));
  }
}

// -----------------------------------------------------------------------------
// File-backed integration tests
// -----------------------------------------------------------------------------

TEST_CASE("Image loads valid ELF64 files", "[image][load]")
{
  const bool big = GENERATE(false, true);

  const auto table = GENERATE(Table::none, Table::program, Table::section);

  CAPTURE(big, static_cast<int>(table));

  REQUIRE(loads(elf64(big, table)));
}

TEST_CASE("Image rejects invalid ELF64 files", "[image][load]")
{
  auto bytes = elf64(false);

  SECTION("empty file") { bytes.clear(); }

  SECTION("invalid magic") { bytes[EI_MAG0] = 0; }

  SECTION("incomplete header") { bytes.pop_back(); }

  REQUIRE_FALSE(loads(bytes));
}

TEST_CASE("Image loading agrees with validation", "[image][load]")
{
  const bool big = GENERATE(false, true);

  const auto table = GENERATE(Table::none, Table::program, Table::section);

  CAPTURE(big, static_cast<int>(table));

  const auto bytes = elf64(big, table);

  REQUIRE(loads(bytes) == valid(bytes));
}
