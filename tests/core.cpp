#include <catch2/catch_test_macros.hpp>
#include <core.hpp>

TEST_CASE("Core library is linked")
{
  REQUIRE(rvm::banner() == "rvm starter");
}
