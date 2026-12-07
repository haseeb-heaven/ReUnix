# Baseline build evidence

## Current ReUnix bootstrap

Passed on the development host:

```text
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
1/1 test passed
```

## Original V7/x86 source

The V7/x86 `usr/bin/buildall` script is designed to run inside the V7 environment. It expects the historical `ar`, `as`, `cc`, `ld`, `sh`, filesystem layout, and installed `/usr` tree, so it cannot be run as a normal host build script without first booting the V7 image or reconstructing its original cross-build toolchain.

The original source is complete in the local materials kit, including `usr/sys`, `usr/boot`, `usr/src/cmd`, `usr/src/libc`, headers, libraries, shell, utilities, and documentation.

## C11 modernization probe

The untouched historical `usr/src/cmd/echo.c` was checked with Clang C11. It fails for the expected historical reasons: K&R `main(argc, argv)` syntax, implicit `int`, old V7 stdio declarations, and implicit `exit`. No historical file was modified. The downstream modernization task may convert only signatures and declarations first, then re-run behavior tests against the original V7 executable.

This is the required order:

1. Preserve and checksum the original source.
2. Build/boot the original V7/x86 baseline in its native environment.
3. Create a downstream C11 copy or patch.
4. Modernize signatures and declarations mechanically.
5. Compare command behavior and record any change in `HISTORICAL_CHANGES.md`.

