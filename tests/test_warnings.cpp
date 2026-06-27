#include "cpp_watch.hpp"

int main() {
  cpp_watch::set_color(false);

  wlap();
  wlap("x");

  {
    watch("active");
    wreset();
    wlap("kept");
  }

  cpp_watch::flush();
  wreport("active");
  wreport("x");
}
