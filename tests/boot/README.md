# ReUnix boot tests

Headless scripted boot test invoked by `tools/test-boot.sh`.

- `serial-shell.profile` replaces `/.profile` in a temporary copy of the
  bootable image so the V7 shell talks over the 8250 serial port (`/dev/sr0`).
- `boot-selftest.txt` is fed to that shell after the kernel and init reach a
  shell prompt.
- `expected-markers.txt` lists the strings that must appear in the captured
  serial log for the test to pass.

The original image is never modified. Run:

```sh
./tools/test-boot.sh
```

The test prints `PASS`, `FAIL`, or `SKIP` and writes the serial log to
`build-x86/boot-test.log` by default.
