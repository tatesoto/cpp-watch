#!/usr/bin/env sh
set -eu

CXX=${CXX:-c++}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BUILD_DIR=$(mktemp -d "${TMPDIR:-/tmp}/cpp-watch-tests.XXXXXX")
trap 'rm -rf "$BUILD_DIR"' EXIT HUP INT TERM
cd "$ROOT"

CXXFLAGS="-std=c++17 -Wall -Wextra -pedantic -I$ROOT/include"

compile() {
  name=$1
  shift
  "$CXX" $CXXFLAGS "$@" -o "$BUILD_DIR/$name.out"
}

require_line() {
  pattern=$1
  file=$2
  if ! grep -F -- "$pattern" "$file" >/dev/null; then
    printf 'missing expected output: %s\n' "$pattern" >&2
    cat "$file" >&2
    exit 1
  fi
}

require_pattern() {
  pattern=$1
  file=$2
  if ! grep -E "$pattern" "$file" >/dev/null; then
    printf 'missing expected output pattern: %s\n' "$pattern" >&2
    cat "$file" >&2
    exit 1
  fi
}

compile test_default_output tests/test_default_output.cpp
"$BUILD_DIR/test_default_output.out" 2>"$BUILD_DIR/default.txt"
require_pattern '^  \[lap\] input +\+[0-9.]+ ms  \(at ' "$BUILD_DIR/default.txt"
require_line "(at " "$BUILD_DIR/default.txt"
require_line "tests/test_default_output.cpp:8" "$BUILD_DIR/default.txt"
require_pattern '^\[watch\] solve #1  tests/test_default_output\.cpp:7$' "$BUILD_DIR/default.txt"
if grep -E '^  \[lap\].*solve #1' "$BUILD_DIR/default.txt" >/dev/null; then
  printf 'immediate lap repeated its parent watch context\n' >&2
  exit 1
fi
require_line "label" "$BUILD_DIR/default.txt"
require_line "(rest)" "$BUILD_DIR/default.txt"
timeline_count=$(grep -c '^--- cpp-watch timeline ---$' "$BUILD_DIR/default.txt")
test "$timeline_count" -eq 1
if grep -E 'auto flush|cpp-watch flush' "$BUILD_DIR/default.txt" >/dev/null; then
  printf 'user-facing output exposed flush implementation details\n' >&2
  exit 1
fi
require_pattern '^  label +lap +split +location$' "$BUILD_DIR/default.txt"
require_pattern '^  ├─ input +[^ ]+ ms \( +[0-9.]+%\) +[^ ]+ ms +tests/test_default_output\.cpp:8$' "$BUILD_DIR/default.txt"
require_pattern '^  └─ \(rest\) +[^ ]+ ms \( +[0-9.]+%\) +[^ ]+ ms *$' "$BUILD_DIR/default.txt"
watch_lines=$(grep -c '^\[watch\] solve #1' "$BUILD_DIR/default.txt")
test "$watch_lines" -eq 2

compile test_large_format tests/test_large_format.cpp
"$BUILD_DIR/test_large_format.out" 2>"$BUILD_DIR/large-format.txt"
require_pattern '^  \[lap\] sort +\+12718\.289 ms  \(at +12909\.632 ms\)  examples/basic\.cpp:19$' "$BUILD_DIR/large-format.txt"
require_pattern '^\[watch-end\] solve #1 end 13243\.079 ms$' "$BUILD_DIR/large-format.txt"
require_pattern '^  ├─ sort +12718\.289 ms \( +96\.0%\) +12909\.632 ms +examples/basic\.cpp:19$' "$BUILD_DIR/large-format.txt"
require_pattern '^  └─ \(rest\) ' "$BUILD_DIR/large-format.txt"
if grep -E '\+ +[0-9]' "$BUILD_DIR/large-format.txt" >/dev/null; then
  printf 'large duration output contains joined columns\n' >&2
  cat "$BUILD_DIR/large-format.txt" >&2
  exit 1
fi
lap_ms_columns=$(grep '^  [├└]─ ' "$BUILD_DIR/large-format.txt" | awk '{ print index($0, " ms") }' | sort -u | wc -l)
split_ms_columns=$(grep '^  [├└]─ ' "$BUILD_DIR/large-format.txt" | awk '{
  first = index($0, " ms");
  tail = substr($0, first + 3);
  print first + 2 + index(tail, " ms");
}' | sort -u | wc -l)
percent_close_columns=$(grep '^  [├└]─ ' "$BUILD_DIR/large-format.txt" | awk '{
  first = index($0, " ms");
  tail = substr($0, first + 3);
  print first + 2 + index(tail, ")");
}' | sort -u | wc -l)
test "$lap_ms_columns" -eq 1
test "$split_ms_columns" -eq 1
test "$percent_close_columns" -eq 1

compile test_watch_events tests/test_watch_events.cpp
"$BUILD_DIR/test_watch_events.out" 2>"$BUILD_DIR/watch-events.txt"
require_pattern '^  \[lap\] still-visible +\+' "$BUILD_DIR/watch-events.txt"
if grep -E '^\[watch' "$BUILD_DIR/watch-events.txt" >/dev/null; then
  printf 'set_show_watch_events(false) did not suppress watch events\n' >&2
  exit 1
fi

compile test_watch_end tests/test_watch_end.cpp
"$BUILD_DIR/test_watch_end.out" 2>"$BUILD_DIR/watch-end.txt"
require_pattern '^\[watch\] setup #1  tests/test_watch_end\.cpp:7$' "$BUILD_DIR/watch-end.txt"
require_pattern '^  \[lap\] init +\+' "$BUILD_DIR/watch-end.txt"
watch_end_count=$(grep -c '^\[watch-end\] setup #1 end ' "$BUILD_DIR/watch-end.txt")
test "$watch_end_count" -eq 1
require_line 'wlap("after-end") called without active watch' "$BUILD_DIR/watch-end.txt"
require_pattern '^\[watch\] setup #1  [^ ]+ ms  tests/test_watch_end\.cpp:7$' "$BUILD_DIR/watch-end.txt"
if grep -E '^  [├└]─ after-end ' "$BUILD_DIR/watch-end.txt" >/dev/null; then
  printf 'wlap after explicit watch_end was recorded\n' >&2
  exit 1
fi
setup_count=$(awk '$1 == "setup" { print $2 }' "$BUILD_DIR/watch-end.txt" | tail -n 1)
test "$setup_count" -eq 1

compile test_empty_headers tests/test_empty_headers.cpp
"$BUILD_DIR/test_empty_headers.out" 2>"$BUILD_DIR/empty-headers.txt"
test ! -s "$BUILD_DIR/empty-headers.txt"

compile test_macro_arity "$ROOT/tests/test_macro_arity.cpp"
"$BUILD_DIR/test_macro_arity.out" >/dev/null 2>&1

compile test_disabled "$ROOT/tests/test_disabled.cpp"
"$BUILD_DIR/test_disabled.out"

compile test_nested "$ROOT/tests/test_nested.cpp"
"$BUILD_DIR/test_nested.out" 2>"$BUILD_DIR/nested.txt"
require_pattern '^    \[lap\] inner-a ' "$BUILD_DIR/nested.txt"
require_line "inner-a" "$BUILD_DIR/nested.txt"
require_line "(line " "$BUILD_DIR/nested.txt"
require_pattern '^  \[lap\] outer-a ' "$BUILD_DIR/nested.txt"
require_line "outer-b" "$BUILD_DIR/nested.txt"
require_line "nested watches" "$BUILD_DIR/nested.txt"
require_pattern '^  └─ \[watch\] inner #1 ' "$BUILD_DIR/nested.txt"
require_pattern '^       ├─ inner-a ' "$BUILD_DIR/nested.txt"
require_pattern '^\[watch\] outer #1  ' "$BUILD_DIR/nested.txt"
require_pattern '^  \[watch\] inner #1  ' "$BUILD_DIR/nested.txt"
require_pattern '^\[watch-end\] outer #1 end [^ ]+ ms$' "$BUILD_DIR/nested.txt"
require_pattern '^  \[watch-end\] inner #1 end [^ ]+ ms$' "$BUILD_DIR/nested.txt"
require_line "cpp-watch occurrences: outer" "$BUILD_DIR/nested.txt"
require_line "cpp-watch occurrences: inner" "$BUILD_DIR/nested.txt"
report_header_count=$(grep -c '^--- cpp-watch report ---$' "$BUILD_DIR/nested.txt")
test "$report_header_count" -eq 2
top_level_inner_count=$(awk '/^\[watch\] inner #1 / { count++ } END { print count + 0 }' "$BUILD_DIR/nested.txt")
test "$top_level_inner_count" -eq 0
outer_a_count=$(awk '$1 == "outer-a" { print $2 }' "$BUILD_DIR/nested.txt" | tail -n 1)
outer_b_count=$(awk '$1 == "outer-b" { print $2 }' "$BUILD_DIR/nested.txt" | tail -n 1)
test "$outer_a_count" -eq 1
test "$outer_b_count" -eq 1

compile test_warnings "$ROOT/tests/test_warnings.cpp"
"$BUILD_DIR/test_warnings.out" 2>"$BUILD_DIR/warnings.txt"
require_line "called without active watch" "$BUILD_DIR/warnings.txt"
outside_count=$(grep -c 'called without active watch' "$BUILD_DIR/warnings.txt")
test "$outside_count" -eq 2
require_line "wreset() called while 1 watch scope is still active" "$BUILD_DIR/warnings.txt"
require_line "kept" "$BUILD_DIR/warnings.txt"
require_line "cpp-watch scope summary: active" "$BUILD_DIR/warnings.txt"
require_line 'no records found for label "x"' "$BUILD_DIR/warnings.txt"
report_header_count=$(grep -c '^--- cpp-watch report ---$' "$BUILD_DIR/warnings.txt")
test "$report_header_count" -eq 1

compile test_report_label "$ROOT/tests/test_report_label.cpp"
for label in watch-only lap-only both missing; do
  "$BUILD_DIR/test_report_label.out" "$label" 2>"$BUILD_DIR/report-$label.txt"
done
require_line "cpp-watch scope summary: watch-only" "$BUILD_DIR/report-watch-only.txt"
require_line "--- cpp-watch report ---" "$BUILD_DIR/report-watch-only.txt"
require_line "cpp-watch lap summary: watch-only" "$BUILD_DIR/report-watch-only.txt"
require_line "child" "$BUILD_DIR/report-watch-only.txt"
require_line "cpp-watch lap summary: lap-only" "$BUILD_DIR/report-lap-only.txt"
require_line "parent" "$BUILD_DIR/report-lap-only.txt"
lap_only_count=$(awk '$1 == "parent" && $2 == "lap-only" { print $3 }' "$BUILD_DIR/report-lap-only.txt")
test "$lap_only_count" -eq 1
require_line "cpp-watch scope summary: both" "$BUILD_DIR/report-both.txt"
require_line "both-child" "$BUILD_DIR/report-both.txt"
if grep '^parent' "$BUILD_DIR/report-both.txt" >/dev/null; then
  printf 'watch-label precedence was not preserved for wreport("both")\n' >&2
  exit 1
fi
require_line 'no records found for label "missing"' "$BUILD_DIR/report-missing.txt"
if grep -F -- "--- cpp-watch report ---" "$BUILD_DIR/report-missing.txt" >/dev/null; then
  printf 'missing-label report printed an empty report header\n' >&2
  exit 1
fi

"$CXX" $CXXFLAGS \
  "$ROOT/tests/multi_tu_a.cpp" \
  "$ROOT/tests/multi_tu_b.cpp" \
  "$ROOT/tests/multi_tu_main.cpp" \
  -o "$BUILD_DIR/multi_tu.out"
"$BUILD_DIR/multi_tu.out" 2>"$BUILD_DIR/multi-tu.txt"
require_pattern '^  \[lap\] from-b ' "$BUILD_DIR/multi-tu.txt"
require_line "from-b" "$BUILD_DIR/multi-tu.txt"
require_line "cpp-watch scope summary: multi-tu" "$BUILD_DIR/multi-tu.txt"
if grep -F "[cpp-watch warning]" "$BUILD_DIR/multi-tu.txt" >/dev/null; then
  printf 'unexpected warning in multiple translation unit test\n' >&2
  cat "$BUILD_DIR/multi-tu.txt" >&2
  exit 1
fi

for example in basic multi_case modes disable options; do
  compile "example-$example" "examples/$example.cpp"
  NO_COLOR=1 "$BUILD_DIR/example-$example.out" \
    >"$BUILD_DIR/example-$example.stdout" \
    2>"$BUILD_DIR/example-$example.stderr"
done
require_pattern '^  \[lap\].*\+[0-9.]+ ms  \(at ' "$BUILD_DIR/example-basic.stderr"
require_line "(at " "$BUILD_DIR/example-basic.stderr"
require_line "examples/basic.cpp:" "$BUILD_DIR/example-basic.stderr"
require_pattern '^\[watch\] solve #1  [^ ]+ ms  examples/basic\.cpp:10$' "$BUILD_DIR/example-basic.stderr"
require_line "--- cpp-watch timeline ---" "$BUILD_DIR/example-basic.stderr"
require_pattern '^  ├─ .+examples/basic\.cpp:16$' "$BUILD_DIR/example-basic.stderr"
require_pattern '^  └─ \(rest\) ' "$BUILD_DIR/example-basic.stderr"
require_pattern '^\[watch\] solve #1  examples/basic\.cpp:10$' "$BUILD_DIR/example-basic.stderr"
require_pattern '^\[watch-end\] solve #1 end [^ ]+ ms$' "$BUILD_DIR/example-basic.stderr"
if grep -E '^  \[lap\].*solve #1' "$BUILD_DIR/example-basic.stderr" >/dev/null; then
  printf 'immediate output repeated context\n' >&2
  exit 1
fi

require_pattern '^  \[lap\] work ' "$BUILD_DIR/example-modes.stderr"
require_pattern '^\[watch\] immediate #1  ' "$BUILD_DIR/example-modes.stderr"
require_pattern '^\[watch-end\] immediate #1 end [^ ]+ ms$' "$BUILD_DIR/example-modes.stderr"
if grep -E '^\[watch\] immediate #1  [^ ]+ ' "$BUILD_DIR/example-modes.stderr" >/dev/null; then
  printf 'IMMEDIATE mode unexpectedly printed a watch block\n' >&2
  exit 1
fi
if grep -E '^\[lap\].*buffered #1|^\[watch\] buffered #1  examples/|^\[watch-end\] buffered #1 end ' "$BUILD_DIR/example-modes.stderr" >/dev/null; then
  printf 'BUFFERED mode unexpectedly printed immediate output\n' >&2
  exit 1
fi
require_pattern '^\[watch\] buffered #1  [^ ]+ ms  examples/modes\.cpp:29$' "$BUILD_DIR/example-modes.stderr"
require_pattern '^\[watch\] both #1  examples/modes\.cpp:42$' "$BUILD_DIR/example-modes.stderr"
require_pattern '^\[watch\] both #1  [^ ]+ ms  examples/modes\.cpp:42$' "$BUILD_DIR/example-modes.stderr"
require_pattern '^\[watch-end\] both #1 end [^ ]+ ms$' "$BUILD_DIR/example-modes.stderr"
test ! -s "$BUILD_DIR/example-disable.stdout"
test ! -s "$BUILD_DIR/example-disable.stderr"

printf 'all cpp-watch tests passed\n'
