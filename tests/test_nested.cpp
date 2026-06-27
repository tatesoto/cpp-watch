#include "cpp_watch.hpp"

void f() {
  watch("outer");
  wlap("outer-a");

  {
    watch("inner");
    wlap("inner-a");
    wlap();
  }

  wlap("outer-b");
}

int main() {
  cpp_watch::set_color(false);
  f();
  cpp_watch::flush();
  wreport("outer");
  wreport("inner");
}
