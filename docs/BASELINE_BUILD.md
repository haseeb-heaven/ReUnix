# Baseline build evidence

## Current ReUnix bootstrap

Passed on the development host on 2026-12-08:

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

```text
-- ReUnix version 0.0.2-alpha (image reunix-0.0.2-x86.iso)
100% tests passed out of 11
```

The same suite runs under plain `make`:

```sh
make -j4
make test
```

```text
PASS all
PASS vendor
```

Coverage is opt-in and uses LLVM source-based instrumentation:

```sh
cmake -S . -B build-cov -DREUNIX_ENABLE_COVERAGE=ON
cmake --build build-cov --target coverage
# or, from the repo root (writes tests/reports/coverage-<sha>.txt|json):
sh tests/coverage.sh
```

## Original V7/x86 source

The V7/x86 `usr/bin/buildall` script is designed to run inside the V7 environment. It expects the historical `ar`, `as`, `cc`, `ld`, `sh`, filesystem layout, and installed `/usr` tree, so it cannot be run as a normal host build script without first booting the V7 image or reconstructing its original cross-build toolchain.

The original source is now imported at the repository root in `kernel/`, `userland/`, `utils/`, and `shell/`, and checked by `vendor-v7-sources`. Building it still requires the native V7 environment; the import itself is verified, not compiled.

## C11 modernization probe

The untouched historical `usr/src/cmd/echo.c` was checked with Clang C11. It fails for the expected historical reasons: K&R `main(argc, argv)` syntax, implicit `int`, old V7 stdio declarations, and implicit `exit`. No historical file was modified. The downstream modernization task may convert only signatures and declarations first, then re-run behavior tests against the original V7 executable.

This is the required order:

1. Preserve and checksum the original source.
2. Build/boot the original V7/x86 baseline in its native environment.
3. Create a downstream C11 copy or patch.
4. Modernize signatures and declarations mechanically.
5. Compare command behavior and record any change in `HISTORICAL_CHANGES.md`.

