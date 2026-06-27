#include "cpp_watch.hpp"

#include <cstdint>

volatile std::uint64_t sink = 0;

void do_work() {
  std::uint64_t value = 1;
  for (std::uint64_t i = 1; i <= 300000; ++i) {
    value = value * 1664525ULL + i;
  }
  sink = value;
}

void run_immediate() {
  wreset();
  cpp_watch::set_mode(cpp_watch::IMMEDIATE);

  watch("immediate");
  do_work();
  wlap("work");
}

void run_buffered() {
  wreset();
  cpp_watch::set_mode(cpp_watch::BUFFERED);

  {
    watch("buffered");
    do_work();
    wlap("work");
  }

  cpp_watch::flush();
}

void run_both() {
  wreset();
  cpp_watch::set_mode(cpp_watch::BOTH);

  {
    watch("both");
    do_work();
    wlap("work");
  }

  cpp_watch::flush();
}

int main() {
  run_immediate();
  run_buffered();
  run_both();
}
