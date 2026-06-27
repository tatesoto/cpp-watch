#include "cpp_watch.hpp"

int main() {
  cpp_watch::set_color(false);
  cpp_watch::set_mode(cpp_watch::IMMEDIATE);
  cpp_watch::set_show_watch_events(false);

  {
    watch("events-off");
    wlap("still-visible");
  }
}
