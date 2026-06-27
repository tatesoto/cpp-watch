#include "cpp_watch.hpp"

int main() {
  cpp_watch::set_color(false);

  {
    watch("solve");
    wlap("input");
  }

  cpp_watch::flush();
  cpp_watch::flush();
}
