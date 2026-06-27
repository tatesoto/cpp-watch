#include "cpp_watch.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

volatile std::uint64_t sink = 0;

void measured_work() {
  watch("options");

  std::vector<std::uint64_t> values(100000);
  for (std::size_t i = 0; i < values.size(); ++i) {
    values[i] = (i * 2654435761ULL) % 1000003ULL;
  }
  wlap("generate");

  std::sort(values.begin(), values.end());
  sink = values[values.size() / 2];
  wlap("sort");
}

int main() {
  cpp_watch::set_unit(cpp_watch::US);
  cpp_watch::set_precision(1);
  cpp_watch::set_color(false);
  cpp_watch::set_show_percent(false);
  cpp_watch::set_path_style(cpp_watch::FILENAME);

  measured_work();
  wreport("options");
}
