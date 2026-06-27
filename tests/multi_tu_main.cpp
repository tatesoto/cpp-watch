#include "cpp_watch.hpp"
#include "multi_tu.hpp"

int main() {
  cpp_watch::set_color(false);
  multi_tu_run();
  cpp_watch::flush();
  wreport("multi-tu");
}
