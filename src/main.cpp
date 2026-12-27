#include "common.hpp"
#include "elf/rivendell.hpp"
#include <print>

i32 main(int argc, const char **argv)
{
  if (argc < 2) { return -1; }

  auto image = rvm::Image::load(argv[1]);

  if (!image) {
    std::println(stderr, "{}", image.error());
    return 1;
  }
}
