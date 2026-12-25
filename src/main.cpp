#include "common.hpp"
#include "core.hpp"
#include "elf/rivendell.hpp"
#include <print>

i32 main() {
    auto result = rvm::Image::load("build/debug/rvm");

    if (!result) {
        std::println(stderr, "{}", result.error());
        return 1;
    }

    std::println("{}", rvm::banner());
}
