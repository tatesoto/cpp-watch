#include "cpp_watch.hpp"

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <vector>

volatile std::uint64_t sink = 0;

void solve() {
  watch();

  static std::uint64_t case_seed = 1;
  std::vector<std::uint64_t> values(50000);
  for (std::size_t i = 0; i < values.size(); ++i) {
    values[i] = (i * 1103515245ULL + case_seed * 12345ULL) % 1000003ULL;
  }
  ++case_seed;
  wlap("generate");

  std::sort(values.begin(), values.end());
  sink = std::accumulate(values.begin(), values.end(), std::uint64_t{0});
  wlap("compute");
}

int main() {
  watch("setup");
  std::vector<std::uint64_t> seeds(10000);
  std::iota(seeds.begin(), seeds.end(), std::uint64_t{1});
  sink = std::accumulate(seeds.begin(), seeds.end(), std::uint64_t{0});
  wlap("precompute");
  watch_end();

  int T = 5;
  while (T--) solve();

  wreport("solve");
}
