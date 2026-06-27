# Contributing

Thanks for considering a contribution to cpp-watch.

## Development Setup

cpp-watch is a C++17 header-only library with no third-party runtime
dependencies. A typical local check is:

```sh
tests/run_tests.sh
```

You can also exercise the CMake integration:

```sh
cmake -S . -B build -DCPP_WATCH_BUILD_EXAMPLES=ON -DCPP_WATCH_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Pull Requests

- Keep the public API small and compatible with C++17.
- Add or update tests in `tests/run_tests.sh` for output-format changes.
- Keep examples self-contained and free of standard-input requirements unless
  the example is explicitly about input handling.
- Update `README.md` when user-visible behavior changes.

## Release Checklist

1. Update the version in `CMakeLists.txt`.
2. Update `CHANGELOG.md`.
3. Run `tests/run_tests.sh`.
4. Run the CMake smoke test:

   ```sh
   cmake -S . -B build -DCPP_WATCH_BUILD_EXAMPLES=ON -DCPP_WATCH_BUILD_TESTS=ON
   cmake --build build --parallel
   ctest --test-dir build --output-on-failure
   ```

5. Verify `README.md` examples still match current output.
6. Create a signed or annotated tag, for example `v0.1.0`.
7. Publish the GitHub release with the changelog entry.

## Style

- Prefer standard-library-only implementations.
- Avoid global dependencies beyond the single public header.
- Keep output deterministic enough for text-based regression tests.
