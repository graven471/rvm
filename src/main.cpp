#include "common.hpp"
#include "core.hpp"
#include "elf/rivendell.hpp"
#include <print>

i32 main()
{
  auto image = rvm::Image::load("build/debug/rvm");

  if (!image) {
    std::println(stderr, "{}", image.error());
    return 1;
  }

  auto header = image->header();

  std::println("machine = {}, version = {}", header.e_machine, header.elf_version());

  image->sections();
}
