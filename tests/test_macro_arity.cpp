#include "cpp_watch.hpp"

void no_argument_forms() {
  watch();
  wlap();
}

void labeled_forms() {
  watch("label");
  wlap("lap");
}

int main() {
  cpp_watch::set_color(false);
  cpp_watch::set_mode(cpp_watch::IMMEDIATE);

  no_argument_forms();
  labeled_forms();
  wreport();
  wreport("label");
  watch_end();
  wreset();
}
