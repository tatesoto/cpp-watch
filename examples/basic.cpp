#include "cpp_watch.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

volatile std::uint64_t sink = 0;

void solve() {
  watch();

  std::vector<std::uint64_t> values(2000000);
  for (std::size_t i = 0; i < values.size(); ++i) {
    values[i] = (i * 48271ULL + 12345ULL) % 1000003ULL;
  }
  wlap("i");

  std::sort(values.begin(), values.end());
  wlap("sort");

  std::uint64_t best = 0;
  for (const auto value : values) {
    best = std::max(best, value + best / 2);
  }
  sink = best;
  wlap("a b c");
}

int main() {
  solve();
}
