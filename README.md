# cpp-watch

`cpp-watch` is a C++17 header-only pretty timer for competitive programming and local debugging.

## Requirements

- C++17 or later
- Standard library only
- Single-threaded use is assumed in v0.1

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

### Disable in Submissions

Define `CPP_WATCH_DISABLE` before including the header to compile out all
instrumentation:

```cpp
#define CPP_WATCH_DISABLE
#include "cpp_watch.hpp"
```

The label expressions passed to `watch`, `wlap`, and `wreport` are not evaluated
when `CPP_WATCH_DISABLE` is defined.

## Quick Start

```cpp
#include "cpp_watch.hpp"

void solve() {
    watch();

    input();
    wlap("input");

    calc();
    wlap("calc");

    output();
    wlap("output");
}

int main() {
    solve();
}
```

Immediate output:

```text
[watch] solve #1  examples/basic.cpp:10
  [lap] input     +191.344 ms  (at   191.344 ms)  examples/basic.cpp:16
  [lap] sort    +12718.289 ms  (at 12909.632 ms)  examples/basic.cpp:19
  [lap] dp        +315.648 ms  (at 13225.280 ms)  examples/basic.cpp:26
```

Watch block at program exit:

```text
--- cpp-watch timeline ---
[watch] solve #1  13243.079 ms  examples/basic.cpp:10
  label      lap                    split         location
  ├─ input     191.344 ms (  1.4%)    191.344 ms  examples/basic.cpp:16
  ├─ sort    12718.289 ms ( 96.0%)  12909.632 ms  examples/basic.cpp:19
  ├─ dp        315.648 ms (  2.4%)  13225.280 ms  examples/basic.cpp:26
  └─ (rest)     17.799 ms (  0.1%)  13243.079 ms
```

## Output behavior

The default mode is `cpp_watch::BOTH`:

- Entering a watch prints one immediate context header.
- `wlap()` prints a short indented `[lap]` line without repeating the watch
  label or occurrence.
- Leaving a watch does not print an immediate event.
- `cpp_watch::flush()` and normal program exit print each unflushed watch block
  once.

`IMMEDIATE` prints context headers, lap lines, and a final
`[watch] ... end <total>` line, but no watch block. `BUFFERED` prints only watch
blocks at flush or program exit. `BOTH` prints immediate context/lap output and
buffered blocks, without the immediate end line.

Context headers can be hidden without disabling immediate lap lines:

```cpp
cpp_watch::set_show_watch_events(false);
```

Lap lines are indented one level below their watch context. Nested watch
contexts and laps add two spaces per watch depth.

Calling `cpp_watch::flush()` repeatedly does not print an already flushed block
again.

Watch blocks are introduced by:

```text
--- cpp-watch timeline ---
```

The same header is used for explicit `cpp_watch::flush()` and automatic output
at program exit. It is printed only when an unflushed watch block exists.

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

With colors enabled, timeline and report headers use a dim style.

## Translation units

The header can be included by multiple translation units. Its state is stored
in an `inline` function-local static and is shared across the program, including
the active watch stack and flush bookkeeping.

The v0.1 implementation is not thread-safe.

## Nested watches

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

## Examples

- [`examples/basic.cpp`](examples/basic.cpp): minimal `watch()` / `wlap()` usage
  with the default `BOTH` mode.
- [`examples/multi_case.cpp`](examples/multi_case.cpp): `while (T--) solve();`
  style with occurrence numbers and `wreport("solve")`.
- [`examples/modes.cpp`](examples/modes.cpp): differences between `IMMEDIATE`,
  `BUFFERED`, and `BOTH`.
- [`examples/disable.cpp`](examples/disable.cpp): removing all instrumentation
  and label evaluation with `CPP_WATCH_DISABLE`.
- [`examples/options.cpp`](examples/options.cpp): customizing units, precision,
  color, path style, and displayed columns.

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
