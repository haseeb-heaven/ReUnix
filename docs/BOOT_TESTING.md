# Boot testing in QEMU

Verified on 2026-12-25 with QEMU 11.2.0 on macOS arm64.

## Image under test

```text
build-x86/reunix-0.0.4-x86.img
size   152,764,416 bytes
sha256 daac30f6a5accbdaee94b32bb96e34dc6f9a1af918a5d2b37d5dd74c733b31ed
```

## Headless launch

The image boots to the V7/x86 boot loader, loads `/unix`, starts the ReUnix
kernel, initializes memory/RTC/root filesystem, and `init` starts a
single-user root shell (`#`). By default that console is VGA; the kernel
`printf` stream is also mirrored to COM1.

Direct headless invocation (QEMU keeps running until killed):

```sh
qemu-system-i386 \
  -M pc -m 32M -rtc base=utc \
  -drive file=build-x86/reunix-0.0.4-x86.img,format=raw,media=disk \
  -vga std -display none -serial stdio -monitor none
```

Or with the delivered launcher:

```sh
./tools/run-qemu.sh --profile headless --serial-log build-x86/qemu-serial.log
./tools/run-qemu.sh --profile normal       # cocoa display
./tools/run-qemu.sh --profile debug        # headless + qemu trace log
```

`--timeout SECONDS` bounds a headless run. Verified: the `headless` and
`debug` profiles both started and captured serial output; the `debug` profile
wrote a QEMU interrupt/CPU-reset trace (`build-x86/qemu-debug.log`).

## Verified boot milestone

Milestones reached and observed with raw serial output and a VGA
`screendump`:

1. Boot loader: `BOOT [hd(0,0)unix]:` with hands-free autoboot.
2. Kernel entry and memory init:
   `Thompson-Ritchie Kernel -- ReUnix`,
   `mem = 31832 KiB (detected=32252 KiB, usable=31832 KiB, reserved=420 KiB)`.
3. Clock/RTC init: `REUNIX_RTC_OK utc=...`.
4. Root filesystem and `init`: `/etc/init` starts a single-user root shell
   (`#`) on the console.
5. Shell command execution: real V7 commands run and return output (see
   excerpt below). A VGA screendump after 10 seconds showed the same boot
   messages followed by the `#` prompt.

The default image was not modified for these checks. For scripted serial
interaction the boot test makes a temporary copy, adds `/dev/sr0` (major 3,
minor 0), and replaces `/.profile` with `tests/boot/serial-shell.profile`
so the shell reads and writes the 8250 serial port.

## Automated boot test

```sh
export REUNIX_MATERIALS=/absolute/path/to/reunix-materials   # if the image must be built first
./tools/test-boot.sh
```

The test copies the image to a temporary directory, injects the serial
shell profile, feeds `tests/boot/boot-selftest.txt`, asserts every marker in
`tests/boot/expected-markers.txt`, and writes the stripped serial log to
`build-x86/boot-test.log` (override with `--log PATH`).

Verified result:

```text
PASS test-boot: all serial markers found (log: .../build-x86/boot-test.log)
```

The test prints `PASS` (exit 0), `FAIL` (exit 1, with missing markers and
serial tail), or `SKIP` (exit 0, when `qemu-system-i386` or the image and
materials are unavailable; a skip is never reported as a pass). Use
`--no-build` to prevent automatic image construction.

Captured serial excerpt from the passing run:

```text
Thompson-Ritchie Kernel -- ReUnix
mem = 31832 KiB (detected=32252 KiB, usable=31832 KiB, reserved=420 KiB)
REUNIX_RTC_OK utc=1798161643
# echo REUNIX_BOOT_OK
REUNIX_BOOT_OK
# /usr/bin/uname -a
ReUnix ReUnix 0.0.2 Research Unix V7 i386
# ls /
.profile
COPYRIGHT
bin
boot
dev
etc
hd0unix
hd1unix
lib
md0unix
tmp
unix
usr
# cat /etc/motd
ReUnix 0.0.4 (AT&T / Bell Labs True Unix Lineage — IA-32)
Strictly AT&T / Bell Labs Unix (Research Unix V1-V10, System III, System V) — not Linux.
Target Desktop Environment: Real upstream MATE Desktop (feat/mate-att-unix).
```

Expected markers asserted by the test:

- `Thompson-Ritchie Kernel -- ReUnix`
- `REUNIX_RTC_OK`
- `REUNIX_BOOT_OK`
- `ReUnix ReUnix 0.0.2 Research Unix V7 i386`
- `COPYRIGHT`

## Kernel QEMU regression tests

With the image built, the existing `tests/kernel/run-qemu-*.sh` scripts were
run unmodified (`-m 1024`, each booting a temporary copy and using the serial
shell profile). All 17 passed on 2026-12-25:

```text
tests/kernel/run-qemu-dbus-test.sh        PASS
tests/kernel/run-qemu-dlopen-test.sh      PASS
tests/kernel/run-qemu-elf32-test.sh       PASS
tests/kernel/run-qemu-glib-cairo-test.sh  PASS
tests/kernel/run-qemu-gtk3-test.sh        PASS
tests/kernel/run-qemu-inet-test.sh        PASS
tests/kernel/run-qemu-libdbus-test.sh     PASS
tests/kernel/run-qemu-mmap-test.sh        PASS
tests/kernel/run-qemu-os-services-test.sh PASS
tests/kernel/run-qemu-poll-test.sh        PASS
tests/kernel/run-qemu-ptinterp-test.sh    PASS
tests/kernel/run-qemu-pty-test.sh         PASS
tests/kernel/run-qemu-security-tests.sh   PASS
tests/kernel/run-qemu-socket-test.sh      PASS
tests/kernel/run-qemu-sysroot-test.sh     PASS
tests/kernel/run-qemu-thread-test.sh      PASS
tests/kernel/run-qemu-x11-test.sh         PASS
```

Combined runner output was captured at `build-x86/kernel-qemu-tests.log`.

## Known limitations

- The boot login path observed is `init` -> single-user root shell (`#`);
  no interactive `login:` prompt or credential check was exercised.
- The default `/dev/console` is VGA only. Scripted interaction relies on
  redirecting the shell to `/dev/sr0` in a temporary image copy; the delivered
  image itself is unchanged.
- `/usr/bin/uname -a` reports `0.0.2` from the kernel string while the image
  is versioned `0.0.4`; this version mismatch is pre-existing.
- The ISO produced by `tools/build-reunix-iso.sh` was not booted.
- UDE, Xorg and MATE sessions are outside this boot-test scope.
- QEMU was verified on macOS arm64 only; Linux QEMU invocation is expected
  to work with the same arguments but was not tested here.
