# cpp-watch

English | [日本語](README.ja.md)

`cpp-watch` is a C++17 header-only pretty timer for competitive programming and
local debugging. Put `watch()` at the start of a scope and `wlap()` at points you
care about; cpp-watch prints immediate lap output and a final timeline.

## Quick Start

Copy [`include/cpp_watch.hpp`](include/cpp_watch.hpp) into your project, include
it, and compile with C++17:

```sh
c++ -std=c++17 -Wall -Wextra -pedantic main.cpp -Iinclude
```

```cpp
#include "cpp_watch.hpp"

#include <algorithm>
#include <vector>

void solve() {
    watch();

    std::vector<int> values = {5, 3, 1, 4, 2};
    wlap("input");

    std::sort(values.begin(), values.end());
    wlap("sort");
}

int main() {
    solve();
}
```

Default mode is `cpp_watch::BOTH`, so you get both immediate output and a final
timeline:

```text
[watch] solve #1  examples/basic.cpp:10
  [lap] i          +10.602 ms  (at    10.602 ms)  examples/basic.cpp:16
  [lap] sort      +555.849 ms  (at   566.451 ms)  examples/basic.cpp:19
  [lap] a b c      +13.359 ms  (at   579.810 ms)  examples/basic.cpp:26
[watch-end] solve #1 end 581.338 ms
--- cpp-watch timeline ---
[watch] solve #1  581.338 ms  examples/basic.cpp:10
  label      lap                  split       location
  ├─ i        10.602 ms (  1.8%)   10.602 ms  examples/basic.cpp:16
  ├─ sort    555.849 ms ( 95.6%)  566.451 ms  examples/basic.cpp:19
  ├─ a b c    13.359 ms (  2.3%)  579.810 ms  examples/basic.cpp:26
  └─ (rest)    1.527 ms (  0.3%)  581.338 ms
```

Disable all instrumentation for submissions by defining `CPP_WATCH_DISABLE`
before including the header:

```cpp
#define CPP_WATCH_DISABLE
#include "cpp_watch.hpp"
```

Label expressions passed to `watch`, `wlap`, and `wreport` are not evaluated
when `CPP_WATCH_DISABLE` is defined.

## Run the Examples

Each example is self-contained and does not require standard input.

```sh
c++ -std=c++17 -Wall -Wextra -pedantic examples/basic.cpp -Iinclude -o /tmp/cpp_watch_basic
/tmp/cpp_watch_basic

c++ -std=c++17 -Wall -Wextra -pedantic examples/multi_case.cpp -Iinclude -o /tmp/cpp_watch_multi_case
/tmp/cpp_watch_multi_case

c++ -std=c++17 -Wall -Wextra -pedantic examples/modes.cpp -Iinclude -o /tmp/cpp_watch_modes
/tmp/cpp_watch_modes

c++ -std=c++17 -Wall -Wextra -pedantic examples/disable.cpp -Iinclude -o /tmp/cpp_watch_disable
/tmp/cpp_watch_disable

c++ -std=c++17 -Wall -Wextra -pedantic examples/options.cpp -Iinclude -o /tmp/cpp_watch_options
/tmp/cpp_watch_options
```

Examples:

- [`examples/basic.cpp`](examples/basic.cpp): minimal `watch()` / `wlap()` usage
  with the default `BOTH` mode.
- [`examples/multi_case.cpp`](examples/multi_case.cpp): setup timing with
  `watch_end()`, `while (T--) solve();`, occurrence numbers, and
  `wreport("solve")`.
- [`examples/modes.cpp`](examples/modes.cpp): differences between `IMMEDIATE`,
  `BUFFERED`, and `BOTH`.
- [`examples/disable.cpp`](examples/disable.cpp): removing all instrumentation
  and label evaluation with `CPP_WATCH_DISABLE`.
- [`examples/options.cpp`](examples/options.cpp): customizing units, precision,
  color, path style, and displayed columns.

## Installation

### Copy the Header

Copy [`include/cpp_watch.hpp`](include/cpp_watch.hpp) into your project and add
the include directory to your compiler flags:

```sh
c++ -std=c++17 -Wall -Wextra -pedantic main.cpp -Iinclude
```

### CMake

Use this repository as a subdirectory:

```cmake
add_subdirectory(cpp-watch)
target_link_libraries(your_target PRIVATE cpp_watch::cpp_watch)
```

Or install it and use the package config:

```sh
cmake -S . -B build
cmake --install build --prefix /path/to/prefix
```

```cmake
find_package(cpp-watch CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE cpp_watch::cpp_watch)
```

## Core API

```cpp
watch();
watch("label");

wlap();
wlap("label");

watch_end();

wreport();
wreport("label");

wreset();
```

- `watch()` starts timing the current C++ scope. Without an explicit label, it
  uses `__func__`.
- `wlap()` records a lap for the innermost active watch. Without an explicit
  label, it uses `(line N)`.
- `watch_end()` explicitly ends the innermost active watch before the current
  C++ scope exits.
- `wreport()` prints summaries across completed watches.
- `wreset()` clears recorded state when no watch is active.

## Output Behavior

The default mode is `cpp_watch::BOTH`:

- Entering a watch prints one immediate context header.
- `wlap()` prints a short indented `[lap]` line without repeating the watch
  label or occurrence.
- Leaving a watch prints a `[watch-end] ... end <total>` line.
- `cpp_watch::flush()` and normal program exit print each unflushed watch block
  once.

Modes:

- `cpp_watch::IMMEDIATE`: context headers, lap lines, and `[watch-end]` lines;
  no final timeline block.
- `cpp_watch::BUFFERED`: no immediate output; final timeline block at
  `cpp_watch::flush()` or program exit.
- `cpp_watch::BOTH`: immediate context/lap/end output and final timeline block.

Context headers and `[watch-end]` lines can be hidden without disabling
immediate lap lines:

```cpp
cpp_watch::set_show_watch_events(false);
```

Calling `cpp_watch::flush()` repeatedly does not print an already flushed block
again.

## Explicit Watch End

Use `watch_end()` when setup work and repeated test cases live in the same
function:

```cpp
int main() {
    watch("setup");
    precompute();
    wlap("precompute");
    watch_end();

    int T = 5;
    while (T--) solve();
}
```

The later C++ scope exit will not record the same watch again. If no watch is
active, `watch_end()` prints a warning.

## Locations

The default path style is `cpp_watch::SOURCE_PATH`, which prints `__FILE__`
unchanged. Compiling `examples/basic.cpp` from the repository root therefore
produces locations such as `examples/basic.cpp:16`, which terminals such as
VSCode can resolve relative to the current workspace.

- `cpp_watch::SOURCE_PATH`: the source path exactly as supplied by `__FILE__`.
- `cpp_watch::FILENAME`: basename only, such as `basic.cpp`.
- `cpp_watch::FULL`: retained for compatibility and currently prints the same
  raw source path as `SOURCE_PATH`.

## Reports

`wreport("label")` uses these lookup rules:

- If `label` is a watch label, it prints that scope summary, its child lap
  summary, and occurrence details.
- Otherwise, if `label` is a lap label, it prints matching laps across watches.
- If the same text exists as both a watch label and a lap label, the watch label
  takes precedence. Matching laps under other watches are not included.
- If no record matches, a warning is printed.

Non-empty `wreport()` output starts with:

```text
--- cpp-watch report ---
```

## Nested Watches

A watch created inside another active watch is rendered under its parent instead
of as a separate top-level block:

```text
[watch] solve #1  603.952 ms  examples/basic.cpp:10
  ...

  nested watches
  └─ [watch] scope #1  0.015 ms  examples/basic.cpp:22
       label         lap                split     location
       ├─ (line 23)  0.002 ms ( 14.0%)  0.002 ms  examples/basic.cpp:23
       └─ (rest)     0.013 ms ( 86.0%)  0.015 ms
```

Nested scopes remain independent records for `wreport()` scope and lap
summaries. Their timings are not inserted into the parent lap table.

## Requirements

- C++17 or later
- Standard library only
- Multiple translation units are supported
- Single-threaded use is assumed in v0.1

## Tests

Run the strict C++17 compile and behavior tests with:

```sh
tests/run_tests.sh
```

The same suite can be run through CMake/CTest:

```sh
cmake -S . -B build -DCPP_WATCH_BUILD_EXAMPLES=ON -DCPP_WATCH_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CI runs the shell suite and CMake smoke test on Linux and macOS.

## Contributing

See [`CONTRIBUTING.md`](CONTRIBUTING.md). Behavior changes should update both
the tests and this README when user-visible behavior changes.

## License

MIT. See [`LICENSE`](LICENSE).
