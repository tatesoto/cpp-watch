# cpp-watch

[English](README.md) | 日本語

`cpp-watch` は、競技プログラミングやローカルデバッグ向けの C++17
header-only pretty timer です。計測したいスコープの先頭に `watch()`、
途中の区切りに `wlap()` を置くだけで、即時の lap 出力と終了時の timeline を確認できます。

## Quick Start

[`include/cpp_watch.hpp`](include/cpp_watch.hpp) をプロジェクトにコピーし、
C++17 でコンパイルします。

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

デフォルトは `cpp_watch::BOTH` なので、即時出力と最後の timeline の両方が出ます。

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

提出時などに計測をすべて消したい場合は、include より前に
`CPP_WATCH_DISABLE` を定義します。

```cpp
#define CPP_WATCH_DISABLE
#include "cpp_watch.hpp"
```

この場合、`watch`, `wlap`, `wreport` に渡した label 式も評価されません。

## examples を実行する

各 example は自己完結しており、標準入力は不要です。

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

examples の内容:

- [`examples/basic.cpp`](examples/basic.cpp): デフォルト `BOTH` mode での最小例
- [`examples/multi_case.cpp`](examples/multi_case.cpp): `watch_end()` による初期化処理の明示終了、`while (T--) solve();`、occurrence number、`wreport("solve")`
- [`examples/modes.cpp`](examples/modes.cpp): `IMMEDIATE`, `BUFFERED`, `BOTH` の違い
- [`examples/disable.cpp`](examples/disable.cpp): `CPP_WATCH_DISABLE` による無効化と label 式の非評価
- [`examples/options.cpp`](examples/options.cpp): 単位、精度、色、path style、表示列のカスタマイズ

## 導入方法

### ヘッダをコピーする

[`include/cpp_watch.hpp`](include/cpp_watch.hpp) をコピーし、include path を指定します。

```sh
c++ -std=c++17 -Wall -Wextra -pedantic main.cpp -Iinclude
```

### CMake

このリポジトリを subdirectory として使う場合:

```cmake
add_subdirectory(cpp-watch)
target_link_libraries(your_target PRIVATE cpp_watch::cpp_watch)
```

install して package config から使う場合:

```sh
cmake -S . -B build
cmake --install build --prefix /path/to/prefix
```

```cmake
find_package(cpp-watch CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE cpp_watch::cpp_watch)
```

## 基本 API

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

- `watch()` は現在の C++ スコープの計測を開始します。label を省略すると `__func__` を使います。
- `wlap()` は最内の active watch に lap を記録します。label を省略すると `(line N)` を使います。
- `watch_end()` は現在の C++ スコープ終了前に、最内の active watch を明示的に終了します。
- `wreport()` は終了済み watch の summary を表示します。
- `wreset()` は active watch がない状態で記録済み state を消します。

## 出力 mode

デフォルト mode は `cpp_watch::BOTH` です。

- watch 開始時に immediate context header を 1 回出力します。
- `wlap()` で、watch label を繰り返さない短い `[lap]` 行を出力します。
- watch 終了時に `[watch-end] ... end <total>` を出力します。
- `cpp_watch::flush()` またはプログラム終了時に、未出力の watch block を 1 回だけ出力します。

mode の違い:

- `cpp_watch::IMMEDIATE`: context header、lap、`[watch-end]` を出す。最後の timeline block は出さない。
- `cpp_watch::BUFFERED`: immediate 出力を出さない。`flush()` またはプログラム終了時に timeline block を出す。
- `cpp_watch::BOTH`: immediate の context/lap/end と、最後の timeline block の両方を出す。

context header と `[watch-end]` は、immediate lap 行を残したまま非表示にできます。

```cpp
cpp_watch::set_show_watch_events(false);
```

`cpp_watch::flush()` を複数回呼んでも、すでに出力済みの block は二重出力されません。

## 明示的に watch を終了する

初期化処理と複数 test case の処理が同じ関数にある場合は、`watch_end()` が便利です。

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

後で C++ スコープを抜けても、同じ watch は二重記録されません。active watch がない状態で
`watch_end()` を呼ぶと warning を出します。

## location 表示

デフォルトの path style は `cpp_watch::SOURCE_PATH` です。`__FILE__` をそのまま表示するため、
リポジトリ root から `examples/basic.cpp` をコンパイルすると `examples/basic.cpp:16`
のように表示され、VSCode terminal などでクリックしやすくなります。

- `cpp_watch::SOURCE_PATH`: `__FILE__` の source path をそのまま表示
- `cpp_watch::FILENAME`: `basic.cpp` のように basename のみ表示
- `cpp_watch::FULL`: 互換性のため維持。現在は `SOURCE_PATH` と同じ raw source path を表示

## report

`wreport("label")` の lookup rule は以下です。

- `label` が watch label として存在する場合、その scope summary、配下の lap summary、occurrence details を表示します。
- そうでなく、`label` が lap label として存在する場合、watch をまたいで一致する lap を表示します。
- 同じ文字列が watch label と lap label の両方に存在する場合、watch label を優先します。
- 一致する record がない場合は warning を出します。

空でない `wreport()` 出力は以下の header から始まります。

```text
--- cpp-watch report ---
```

## nested watch

active watch の中で作った watch は、top-level block として二重表示せず、親 watch の下に表示します。

```text
[watch] solve #1  603.952 ms  examples/basic.cpp:10
  ...

  nested watches
  └─ [watch] scope #1  0.015 ms  examples/basic.cpp:22
       label         lap                split     location
       ├─ (line 23)  0.002 ms ( 14.0%)  0.002 ms  examples/basic.cpp:23
       └─ (rest)     0.013 ms ( 86.0%)  0.015 ms
```

nested watch は `wreport()` の scope summary、lap summary では独立した watch record として扱います。
親の lap table には child watch の時間を別 row として混ぜません。

## Requirements

- C++17 以上
- 標準ライブラリのみ
- 複数 translation unit で include 可能
- v0.1 では単一スレッド利用を想定

## Tests

厳しめの C++17 compile / behavior test は以下で実行できます。

```sh
tests/run_tests.sh
```

CMake / CTest 経由でも実行できます。

```sh
cmake -S . -B build -DCPP_WATCH_BUILD_EXAMPLES=ON -DCPP_WATCH_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CI では Linux と macOS で shell test と CMake smoke test を実行します。

## Contributing

[`CONTRIBUTING.md`](CONTRIBUTING.md) を参照してください。ユーザーから見える挙動を変更する場合は、
tests と README を合わせて更新してください。

## License

MIT. 詳細は [`LICENSE`](LICENSE) を参照してください。
