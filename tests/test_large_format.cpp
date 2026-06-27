#include "cpp_watch.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace {

cpp_watch::internal::duration milliseconds(std::int64_t value_times_1000) {
  return cpp_watch::internal::duration(value_times_1000 * 1000);
}

cpp_watch::internal::lap_record make_lap(
    const char* label,
    std::int64_t lap_times_1000,
    std::int64_t split_times_1000,
    int line) {
  cpp_watch::internal::lap_record rec;
  rec.parent_label = "solve";
  rec.parent_occurrence = 1;
  rec.label = label;
  rec.lap = milliseconds(lap_times_1000);
  rec.split = milliseconds(split_times_1000);
  rec.loc = cpp_watch::internal::location{"examples/basic.cpp", line};
  return rec;
}

}  // namespace

int main() {
  cpp_watch::set_color(false);
  cpp_watch::set_mode(cpp_watch::IMMEDIATE);

  std::vector<cpp_watch::internal::lap_record> laps;
  laps.push_back(make_lap("input", 191344, 191344, 16));
  laps.push_back(make_lap("sort", 12718289, 12909632, 19));
  laps.push_back(make_lap("dp", 315648, 13225280, 26));

  for (const auto& lap : laps) {
    cpp_watch::internal::print_immediate_lap(lap);
  }

  cpp_watch::internal::watch_record watch;
  watch.label = "solve";
  watch.occurrence = 1;
  watch.total = milliseconds(13243079);
  watch.loc = cpp_watch::internal::location{"examples/basic.cpp", 10};
  watch.laps = laps;

  cpp_watch::internal::print_immediate_watch_end(watch);
  cpp_watch::internal::print_watch_block(watch);
}
