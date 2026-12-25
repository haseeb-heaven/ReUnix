# Verified screenshots

Every image here was captured from a running QEMU guest or a host UDE test
binary; no mock-ups or unverified images are included. All captures are dated
**2026-12-25** unless noted.

## V7/x86 image — `reunix-0.0.4-x86.img`

Image used for the V7/QEMU captures:

```text
sha256 d6b34ec940a39cbc38b4efb2a73b2b2004a09e5c398ba4739651aa694c22c0d3
size   152,764,416 bytes
```

QEMU 11.2.0 (`qemu-system-i386`) on macOS arm64, headless with a monitor
socket. Base command:

```sh
qemu-system-i386 -M pc -m 32M -rtc base=utc \
  -drive file=reunix-0.0.4-x86.img,format=raw,media=disk \
  -vga std -display none \
  -serial file:serial.log \
  -monitor unix:/tmp/reunix-mon.sock,server,nowait
```

Screenshots were taken with QEMU monitor `screendump <file.ppm>` and converted
to PNG with ImageMagick (`magick file.ppm file.png`).

| File | Size (bytes) | SHA-256 | What it shows | How it was captured |
|---|---:|---|---|---|
| `v7-boot-login.png` | 3356 | `9a8f4e1e11a7904b845d94596738d0b6ff2873f42749a0cfea70e145fc4bbfbe` | V7/x86 boot loader, ReUnix kernel messages (RTC, rootfs, init) and the `ReUnix login:` prompt. | Boot the image, wait ~6 s, `screendump`. |
| `v7-login-shell.png` | 4874 | `09bcd22337f23258379d7e680bff4794204fdd87984b94654b3a03d9b1d7087c` | Authenticated login (`root`) followed by the ReUnix 0.0.4 banner and V7 `#` shell prompt. | Send `root` + Return twice over the monitor (`sendkey`), then `screendump`. |
| `ude-account-setup.png` | 11527 | `d6243beac802f6187d60740a9a39cfacc38e5196fb61030c18a77e08ffacc96a` | Native C11 UDE first-run Account Setup overlay over the Breeze-dark desktop (1280×720×32). | At the `#` shell prompt send `ude` + Return, wait ~6 s, `screendump`. |
| `ude-desktop.png` | 15526 | `83186e8f631144973ee1862e8ab9379479c8b8cca182b31b0462e61c818765c7` | Logged-in UDE session: top panel, desktop icons, Files and Terminal windows, system monitor and bottom dock. | From Account Setup choose Sign In, enter `root`/`root` and Return, wait ~5 s, `screendump`. |

The UDE is launched manually from the logged-in V7 shell in these captures
(`/usr/bin/ude`, installed by `tools/build-reunix-image.sh`); the default image
boots to the authenticated login prompt.

## V7x86 + KDE-style UDE screenshots (earlier capture)

Captured from `feat/kde-style-ude` (see the UDE desktop branch history); QEMU
screendumps of the same image family and host-rendered frames from
`ude-tests kde-style`.

| File | Size (bytes) | SHA-256 | What it shows | How it was produced |
|---|---:|---|---|---|
| `kde-ude-qemu-desktop.png` | 16723 | `48773b6070251f1b623c3352f5e83959978262da0a0665808855230db1b066f9` | UDE guest desktop after Account Setup: Breeze Dark, panel, Kickoff, task list, clock. | QEMU 11.2.0 `screendump` of the booted disk image. |
| `kde-ude-qemu-setup.png` | 16307 | `f94d86bb3c1a7be32b77c56341914f441c9601427480ad2b286abb163c232944` | UDE Account Setup overlay on first boot. | QEMU 11.2.0 `screendump` of the booted disk image. |
| `kde-ude-kickoff-host.png` | 15811 | `bfb7f0f8883ce3ff876ba7299fea9ed312c8f1f2a98d7c269a64ce3325f5fe5f` | Host-rendered Kickoff launcher (categories, search, app list, Leave buttons). | `ude-tests kde-style` writing `ude_kde_kickoff.ppm`, converted to PNG. |
| `kde-ude-krunner-host.png` | 16219 | `bf7e57157c4a8cfab701cc8bd91fff1d0e5c465983807612ca30668f042da9dc` | Host-rendered KRunner overlay (Alt+Space) with ranked results. | `ude-tests kde-style` writing `ude_kde_krunner.ppm`, converted to PNG. |

## System V track — real KDE 1.1.2 on UnixWare 1.0

| File | Size (bytes) | SHA-256 | What it shows | How it was produced |
|---|---:|---|---|---|
| `sysv-kde112-desktop.png` | 39392 | `152ede61b98eb1197bb1c8d438b45ba6a389a07573de4d8e26980a09e571c466` | KDE 1.1.2 desktop (`kwm` + `kpanel` + `krootwm`) on AT&T UnixWare 1.0 (SVR4.2-derived) in QEMU. | Copy of `docs/evidence/sysv-kde-eval/unixware10-kde112-desktop.png`; built and launched inside the guest by `tools/sysv/stage3-guest-kde.sh` as documented in `docs/SYSV_KDE_TRACK.md` §3 (QEMU `screendump`, 2026-12-25). |

## Not included

- Hybrid KDE-front-end apps driving original Unix tools do not exist yet, so
  no hybrid app screenshot is included. Nothing unverified was added.
