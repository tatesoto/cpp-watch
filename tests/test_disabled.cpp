#define CPP_WATCH_DISABLE
#include "cpp_watch.hpp"

#include <cassert>
#include <string>

int calls = 0;

std::string make_label() {
  ++calls;
  return "label";
}

void test_disabled() {
  watch();
  watch(make_label());

  wlap();
  wlap(make_label());

  wreport();
  wreport(make_label());

  watch_end();
  wreset();

  assert(calls == 0);
}

int main() {
  test_disabled();
}
