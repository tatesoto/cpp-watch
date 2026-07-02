#include "cpp_watch.hpp"

int main() {
  cpp_watch::set_color(false);

  {
    watch("setup");
    wlap("init");
    watch_end();
    wlap("after-end");
  }

  cpp_watch::flush();
  wreport("setup");
}
