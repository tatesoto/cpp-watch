#include "cpp_watch.hpp"

#include <string>

void make_records() {
  {
    watch("watch-only");
    wlap("child");
  }
  {
    watch("parent");
    wlap("lap-only");
    wlap("both");
  }
  {
    watch("both");
    wlap("both-child");
  }
}

int main(int argc, char** argv) {
  cpp_watch::set_color(false);
  cpp_watch::set_mode(cpp_watch::BUFFERED);
  make_records();
  cpp_watch::set_mode(cpp_watch::IMMEDIATE);

  const std::string label = argc > 1 ? argv[1] : "missing";
  wreport(label);
}
