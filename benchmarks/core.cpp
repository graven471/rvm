#include "core.hpp"
#include <benchmark/benchmark.h>

// Replace this wiring check with the first real CPU benchmark.
static void BM_Smoke(benchmark::State &state) {
  for (auto _ : state) {
    auto value = rvm::banner();
    benchmark::DoNotOptimize(value);
  }
}
BENCHMARK(BM_Smoke);
