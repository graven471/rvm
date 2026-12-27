#include "common.hpp"
#include "elf/rivendell.hpp"
#include "elf/types.hpp"
#include <print>
#include <ranges>

i32 main(int argc, const char **argv)
{
  if (argc < 2) { return -1; }

  auto elf = rvm::Image::load(argv[1]);

  if (!elf) {
    std::println(stderr, "{}", elf.error());
    return 1;
  }

  auto header = elf->header();
  std::println("{}", header);

  for (const auto &section : elf->sections()) {
    //
    std::println("{}", section);
  }

  auto loadable = elf->segments() | std::views::filter([](const rvm::Segment &segment) {
    return segment.header.p_type == rvm::ElfSegmentType::PT_LOAD;
  });

  for (const auto &seg : loadable) {
    //
    std::println("{}", seg);
  }
}
