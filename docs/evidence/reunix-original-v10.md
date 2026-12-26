# ReUnix Original (v0.2.0-v10) — verification evidence

Date: 2026-12-26
Host: macOS arm64 (Haseeb's MacBook Pro), Clang 21, QEMU 11.2.0 (`qemu-system-i386`)

## 1. V10 snapshot and vendored sources

- `tools/fetch-v10-source.sh` pins `Alhadis/Research-Unix-v10` commit
  `59b9cdae24725c9832d4ff615cf22507d26796f3`.
- 41 original V10 command sources are vendored verbatim in
  `vendor/research-unix-v10/v10/cmd/`; checksums in
  `vendor/research-unix-v10/v10/MANIFEST.sha256` (`shasum -a 256 -c`).
- `tools/build-v10-userland.sh` compiles them unmodified against the ReUnix V7
  runtime plus `os/user/v10_userland_shim.c`:

```text
$ sh tools/build-v10-userland.sh
Built 41 Research Unix V10 userland commands into build-x86/v10-bin
```

- Installed in `/usr/bin` on the release image by
  `tools/build-reunix-image.sh` (on the hd0e /usr partition).

## 2. Host validation

```text
$ cmake -S . -B build && cmake --build build --parallel
exit 0
$ ctest --test-dir build --output-on-failure
100% tests passed out of 42
$ sh tools/verify-provenance.sh
Provenance OK: 377 TUHS V7 + 888 V7/x86 = 1265 historical files verified.
```

## 3. QEMU guest validation (V10 commands)

`sh tests/kernel/run-qemu-v10-userland-test.sh` boots the release image
headless and sends commands over the serial shell:

```text
PASS v10-userland: V10 commands verified in the guest
```

Raw guest transcript excerpt (`build-x86/v10-userland-test.log`):

```text
# basename /usr/bin/cat
cat
# echo abc | wc -c
      4
# printf 'b\na\na\n' | uniq
b
a
# printf 'abc\ndef\n' | tr a-z A-Z
ABC
DEF
# echo hello | tee /tmp/v10tee.txt
hello
# cat /tmp/v10tee.txt
hello
# pwd
/
# echo ok > /tmp/v10file
# cat /tmp/v10file
ok
# cal 12 2026 | head -3
   December 2026
 S  M Tu  W Th  F  S
       1  2  3  4  5
# yes | head -2
y
y
# true; echo true_rc=$?
true_rc=0
# false; echo false_rc=$?
false_rc=1
```

## 4. Boot and desktop timing (QEMU, 32 MiB, -vga std, headless)

Method: `/.profile` on a temporary copy of the image launches
`/usr/bin/ude </dev/sr0 >/dev/sr0 2>&1`; host timestamps each serial line.

| Milestone | Before (v0.1.0-v7 UDE) | After (ReUnix Original) |
|---|---:|---:|
| Kernel + init markers | 0.22 s | 0.21 s |
| `REUNIX_FB_OK` | 1.41 s | 1.20 s |
| `REUNIX_UDE_READY 1280x720x32` | 3.19 s | 1.40–1.93 s |

The boot splash in `os/user/ude_main.c` was reduced from 21 full-screen
redraws with 12 ms sleeps (21 × 4 × 12 ms = ~1.0 s of sleeps plus 21 full-frame
conversions) to 4 redraws with no delay.

## 5. Release image boots into the UDE desktop

The release `/.profile` launches `/usr/bin/ude` on `/dev/console`; a fresh
QEMU boot of `reunix-v10-0.2.0-x86.img` with `-display none` captured a
1280x720 screendump showing the ReUnix UDE top panel, desktop icons,
taskbar and the "Sign in to ReUnix" overlay. (No screenshots are attached to
the GitHub release page.)

## 6. Release pipeline

```text
$ sh tools/test-boot.sh --no-build
PASS test-boot: all serial markers found
$ sh tools/build-reunix-iso.sh
Built bootable ISO: build-x86/reunix-v10-0.2.0-x86.iso
$ sh tools/release.sh --skip-build --no-github
VERIFY_ALL=PASS
```
