# UDE host tests

These tests link the real `gui/ude` and `system-monitor` C11 modules through the
host platform adapter (`gui/ude/platform_host.c`).

Run all desktop tests:

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R '^(reunix-version|ude-)'
```

The `ude-tests` binary also accepts a single suite name, for example
`./build/tests/ude/ude-tests desktop`.

Suites: `compositor`, `customization`, `desktop`, `end-to-end`, `framebuffer`,
`kde-style`, `lock-session`, `mem-discovery`, `multitasking`,
`plasma-desktop`, `platform-file-manager`, `rtc`, `shell-features`,
`system-experience`, `terminal`, `utrash`, `version`, `windows`,
`window-manager`, `input-queue`.

`kde-style` tests the KDE-style UDE models: Breeze theme values and default,
Kickoff launcher categories/favourites/search/Leave actions, KRunner
app/action/file result ranking, task-manager window actions, and the host
desktop integration (Alt+Space KRunner, panel, Kickoff, Leave lock). It writes
host-rendered PPM screenshots (`ude_kde_kickoff.ppm`, `ude_kde_krunner.ppm`,
`ude_kde_desktop.ppm`) into the test build directory.

QEMU desktop validation requires the V7/x86 baseline image materials and is
blocked when `reunix-materials/extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img` is
absent.
