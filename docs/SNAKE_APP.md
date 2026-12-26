# Snake — a MODERN native app for the ReUnix UDE desktop

**Track:** Research Unix V7 x86 image + native C11 UDE desktop (IA-32)  
**Provenance label:** `MODERN` (ReUnix native C11 application, not an AT&T Unix original)  
**Source:** `gui/ude/USnake.c`, `gui/ude/include/ude/USnake.h`  
**Tests:** `tests/ude/test_snake.c` (`ude-snake` CTest), `tests/ude/run-qemu-snake-test.sh` (manifest suite `ude-snake`)  
**Evidence:** `docs/evidence/snake-app/snake-{start,mid,exit}.png`

## 1. What was built

Snake is a complete 2D arcade game, not a mock-up. It provides:

- A 28×18-cell board with a growing snake, deterministic PRNG food placement,
  wall and self collision, score, length, step counter, pause, restart and
  game-over states.
- Pure C11 game logic (`usnake_*`) with no UDE dependency, so the logic is
  covered by a host CTest without a framebuffer or guest.
- Full UDE window integration: a `[MODERN] Snake` window with a board grid,
  snake/apple rendering, HUD, clickable `Pause`/`Restart`/`Quit` buttons and a
  keyboard/mouse hint footer.
- Input:
  - Keyboard: arrows or WASD steer, Space pauses/resumes (or starts from
    Ready), Enter starts/restarts, `R` restarts, `Q` closes the window.
  - Mouse: left-click the board to start and steer toward the clicked cell;
    left-click the `Pause`/`Restart`/`Quit` buttons.
- A 120 ms game step driven by the desktop tick loop, redrawing at ~8 Hz.
- Clean exit through `ude_wm_close_window`, which invokes the app close
  callback and logs `REUNIX_SNAKE_APP_EXIT score=… steps=…`.
- Desktop integration: catalog entry `#17`, Application Manager tile, Start
  menu/KRunner entry, desktop icon, taskbar entry, and shortcut
  **Ctrl+Alt+G** (`gui/ude/shortcut.c`).

## 2. UDE interface confirmation (before this change)

The current UDE exposes:

- **Windows:** `ude_wm_create_window` (`gui/ude/wm.c:148`) with per-window
  `draw`, `handle_event` and `close` callbacks (`gui/ude/include/ude/ude_wm.h`).
- **Events:** `ude_event` keyboard/mouse records (`gui/ude/include/ude/ude_event.h`),
  fed from `/dev/kbd` and `/dev/mouse` in `os/user/ude_main.c` and delivered to
  the active window's `handle_event`.
- **Framebuffer:** `ude_fb_fill_rect`, `ude_fb_draw_outline`,
  `ude_fb_draw_hline`/`vline`, `ude_fb_draw_text` and the 5×7 font helpers
  (`gui/ude/include/ude/ude_fb.h`, `ude_font.h`).
- **Timers:** `ude_platform_ticks_milliseconds` (`gui/ude/platform_v7.c:35`);
  the main loop idles on `REUNIX_FB_IOCTL_WAIT_TICK`
  (`os/user/ude_main.c:602`), and `ude_desktop_tick_at`
  (`gui/ude/desktop.c:5357`) runs every loop iteration.

What was **missing** for an animated app, and what was added:

1. **No per-window periodic tick callback.** Only `umonitor_tick_window` and
   `ude_terminal_window_pump_all` were hard-coded in `ude_desktop_tick_at`.
   Added `ude_window_tick_function tick` to `ude_window`
   (`gui/ude/include/ude/ude_wm.h:66,92`) and invoked it for every visible,
   non-minimized window in `ude_desktop_tick_at`
   (`gui/ude/desktop.c:5394-5406`). The tick returns whether to redraw; the
   desktop marks the window dirty accordingly.
2. **Shortcut-launched windows were not marked dirty.** The global shortcut
   path in `ude_desktop_handle_event` executed the action and returned without
   `mark_scene_dirty`, so a window launched via a shortcut did not appear until
   the next input event. Fixed at `gui/ude/desktop.c:5318`.
3. **No audio, no app resource/menu API, no per-process app sandbox.** UDE is
   a single process; an app draws directly into the UDE framebuffer and cannot
   spawn its own helper UI. These are not needed for Snake and remain open for
   richer apps.
4. **No provenance-label field in the catalog model.** `ude_app_catalog_entry`
   (`gui/ude/include/ude/ude_catalog.h`) has no ORIGINAL/MODERN/HYBRID label.
   To honor the owner convention without changing the shared catalog shape for
   every existing entry, Snake's catalog name and window title carry
   `[MODERN]`; a proper `label` field in `ude_app_catalog_entry` plus a
   launcher badge is the follow-up for the launcher owner (REUN-56).
5. **Guest test harness serial path.** The stock image's `/.profile` starts
   `/etc/getty console` on the VGA tty, so UDE markers never reach the serial
   log. The QEMU acceptance test installs a test-only `/.profile` that runs
   `exec /usr/bin/ude < /dev/sr0 > /dev/sr0 2>&1` (see
   `tests/ude/run-qemu-snake-test.sh`), which is the same serial-console
   technique used by the driver tests. The shipped image itself is unchanged.

## 3. How to run

- Build the desktop/UDE host tests and the image:

```sh
cmake -S . -B build && cmake --build build --parallel
ctest --test-dir build --output-on-failure -R 'ude-snake'
REUNIX_MATERIALS=/path/to/reunix-materials ./tools/build-reunix-image.sh
```

- From the V7 guest desktop: click the **Snake** desktop icon, open
  **Applications → Games → [MODERN] Snake**, or press **Ctrl+Alt+G**.
- Headless QEMU acceptance:

```sh
sh tests/ude/run-qemu-snake-test.sh
```

The QEMU script logs in, launches Snake, steers and eats the first apple,
pauses with Space, resumes by injecting a click on the Pause button, quits
with `Q`, and asserts these serial markers:

```
REUNIX_UDE_READY 1280x720x32
REUNIX_SESSION_LOGIN user=root
REUNIX_SNAKE_APP_LAUNCHED grid=28x18
REUNIX_SNAKE_APP_EAT score=1
REUNIX_SNAKE_APP_PAUSE state=Paused
REUNIX_SNAKE_APP_PAUSE state=Running
REUNIX_SNAKE_APP_EXIT score=1 steps=16
```

## 4. Verification evidence

- Host: `ctest --test-dir build --output-on-failure` → **43/43 passed**
  (adds `ude-snake` covering pure logic and the window integration).
- Guest: `sh tests/ude/run-qemu-snake-test.sh` → **PASS ude-snake** (real
  `qemu-system-i386`, 1280×720 VGA, no interaction with other threads' QEMU
  instances).
- Screenshots captured from the real guest:
  - `docs/evidence/snake-app/snake-start.png` — Ready state, score 0, length 3.
  - `docs/evidence/snake-app/snake-mid.png` — score 1, length 4, paused.
  - `docs/evidence/snake-app/snake-exit.png` — desktop after clean exit.

## 5. Regression coverage

- `tests/ude/test_snake.c`:
  - init invariants, food placement, state names;
  - tick pacing and movement;
  - eating, scoring and growth;
  - 180° reversal rejection and pending-direction rules;
  - wall collision and game-over lockout;
  - self collision;
  - pause/resume timing;
  - mouse-style `usnake_steer_to_cell` steering;
  - UDE window open/draw/key/mouse/tick/close integration.
- `tests/ude/run-qemu-snake-test.sh` (registered in `tests/suites.manifest`
  as `ude-snake`): guest launch/run/interaction/exit acceptance.
