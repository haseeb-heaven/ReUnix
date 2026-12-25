# KDE-style UDE screenshot evidence

All images were captured from this repository state (`feat/kde-style-ude`).
ReUnix UDE is native C11 styled after KDE Plasma; it is not KDE software and
bundles no Qt, KDE, or X11 code.

| File | What it shows | How it was produced |
|---|---|---|
| `kde-ude-qemu-desktop.png` | Booted IA-32 ReUnix guest after Account Setup login: Breeze Dark desktop, rounded Breeze window decoration with round close/minimise/maximise buttons, bottom panel with Kickoff button, pinned favourites, task-manager buttons, system tray, digital clock and show-desktop. | QEMU 11.2.0 screendump of the disk image (below). |
| `kde-ude-qemu-setup.png` | First boot of the image: UDE starts from `/etc/rc` and shows the Account Setup overlay over the Breeze Dark desktop. | QEMU 11.2.0 screendump of the disk image (below). |
| `kde-ude-kickoff-host.png` | Host-rendered Kickoff launcher: categories sidebar, search field, filtered app list and Leave buttons (Lock / Log Out / Shut Down). | `ude-tests kde-style` writes `ude_kde_kickoff.ppm` (converted to PNG). |
| `kde-ude-krunner-host.png` | Host-rendered KRunner overlay (Alt+Space): ranked App / Action / File results with selection highlight. | `ude-tests kde-style` writes `ude_kde_krunner.ppm` (converted to PNG). |

## Exact build and boot commands

```sh
cd <repo>
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./tools/build-ude.sh
export REUNIX_MATERIALS=/Users/haseeb-mir/Documents/Code/ReUnix/reunix-materials
./tools/build-reunix-image.sh
```

`tools/build-reunix-image.sh` installs `/bin/ude` on the `/usr` partition and
appends `/usr/bin/ude </dev/console >/dev/console 2>&1` to `/etc/rc` and
`/.profile`, so the desktop auto-starts on boot. On a fresh image UDE shows
Account Setup (default root password `root`); pressing Enter twice logs in as
root and starts the session with Files and Terminal open.

Headless boot with serial capture:

```sh
qemu-system-i386 -M pc -m 32M -rtc base=utc \
  -drive file=build-x86/reunix-0.0.4-x86.img,format=raw,media=disk \
  -vga std -display none \
  -serial file:build-x86/qemu-serial.log \
  -monitor unix:/tmp/reunix-mon.sock,server,nowait
```

With QEMU running, capture a framebuffer screenshot through the monitor
socket (using any socket client, for example Python):

```
screendump /absolute/path/to/ude-qemu-desktop.ppm
```

To reach the logged-in desktop from the setup screen, send two Return keys
through the monitor (`sendkey ret`, then `sendkey ret` again) and take the
second screendump.

Serial output observed on boot:

```
Thompson-Ritchie Kernel -- ReUnix
mem = 31832 KiB (detected=31 MiB, usable=31 MiB, reserved=0 MiB)
REUNIX_RTC_OK utc=1798167679
REUNIX_FB_OK 1280x720x32 phys=0xFD000000
```

The same image also works with the repo wrapper:
`./tools/run-qemu.sh --profile headless --timeout 45`.
