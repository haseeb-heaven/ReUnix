# ReUnix release process

ReUnix releases are cut from `develop` (active development) and promoted to
`master` (stable) separately when appropriate. This document is the exact
procedure for cutting a V7/x86 release.

## 1. What "fully working" means (verify-all gate)

A release may be published only when every item below is green on the commit
being released:

| Gate | Command | Expected result |
|---|---|---|
| Host build | `cmake -S . -B build && cmake --build build --parallel` | exit 0 |
| Host test suite | `ctest --test-dir build --output-on-failure` | `100% tests passed out of 38` |
| Historical provenance | `./tools/verify-provenance.sh` | `Provenance OK: ... historical files verified.` |
| Materials kit | `./tools/verify-materials.sh` | `Materials OK: ...` |
| Kernel | `./tools/build-kernel.sh` | exit 0, `build-x86/unix` built |
| Disk image | `./tools/build-reunix-image.sh` | exit 0, `build-x86/reunix-<ver>-x86.img` built |
| ISO packaging | `./tools/build-reunix-iso.sh` | exit 0, `build-x86/reunix-<ver>-x86.iso` built |
| Headless boot | `./tools/test-boot.sh` | `PASS test-boot: all serial markers found` |
| ISO content boot | extract the `.img` from the ISO and run `tools/test-boot.sh --image` | `PASS test-boot: all serial markers found` |

A `SKIP` from `test-boot.sh` is never a pass. If any gate fails or is skipped,
`tools/release.sh` still builds what it can but creates a **draft** GitHub
release so the failure is visible and the artifacts are not published as a
finished release.

### Known limitations carried into the gate

- The V7 kernel roots from the primary IDE disk (`hd0`); the ISO therefore
  packages the bootable disk image (`reunix-<ver>-x86.img`) rather than booting
  as a live CD. Boot the `.img` directly in QEMU. The release gate extracts the
  disk image from the ISO and boots that copy to prove the packaged image is
  good.
- The System V / UnixWare 1.0 + KDE 1.1.2 track is an evaluation in a scratch
  guest, not a shipped product image.
- Networking is loopback-only (`AF_UNIX` + `AF_INET` loopback).

## 2. Required host tools and materials

- macOS arm64 (verified host) or Linux with the same toolchain: Clang (with
  `i386-unknown-none-elf` target), `ld.lld`, CMake, QEMU (`qemu-system-i386`),
  `xorriso`, `gh`.
- The local V7/x86 materials kit (not in git):

```sh
export REUNIX_MATERIALS=/Users/haseeb-mir/Documents/Code/ReUnix/reunix-materials
./tools/verify-materials.sh
```

The two required inputs are
`extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img` and
`extracted/v7x86-source/source-tree/boot`; their hashes are recorded in
`docs/BUILDING.md` and checked by `verify-materials.sh`.

## 3. Prepare the release from a clean checkout

```sh
git clone https://github.com/haseeb-heaven/reunix.git
cd reunix
git checkout develop
export REUNIX_MATERIALS=/absolute/path/to/reunix-materials

cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./tools/verify-provenance.sh
./tools/verify-materials.sh
./tools/build-kernel.sh
./tools/build-reunix-image.sh
./tools/build-reunix-iso.sh
./tools/test-boot.sh
```

Then bump the version and changelog on a feature branch:

1. Update `VERSION` (for example `0.0.5-alpha`).
2. Update `CHANGELOG.md` with the release date and changes.
3. Open a pull request into `develop`; do not merge it yourself.
4. After review and merge, run the release script on `develop`.

## 4. One-command release

```sh
export REUNIX_MATERIALS=/absolute/path/to/reunix-materials
export GH_TOKEN=$(gh auth token --user haseeb-heaven)
./tools/release.sh
```

`tools/release.sh` performs, in order:

1. `cmake` configure/build and `ctest` (skip host build with `--skip-build`).
2. `verify-provenance.sh` and `verify-materials.sh`.
3. Kernel, disk image and ISO builds.
4. Headless boot test of the disk image (`tools/test-boot.sh`).
5. Extraction of the disk image from the ISO and the identical headless boot
   test against that copy.
6. Staging of `dist/`:

   | File | Description |
   |---|---|
   | `dist/reunix-<ver>-x86.img` | Bootable IA-32 V7/x86 disk image (152 MB). |
   | `dist/reunix-<ver>-x86.iso` | El Torito ISO packaging the same disk image. |
   | `dist/SHA256SUMS` | SHA-256 checksums for the image, ISO, changelog, boot log and verify summary. |
   | `dist/CHANGELOG.md` | Release changelog. |
   | `dist/RELEASE_NOTES.md` | GitHub release body (current version section plus verification summary). |
   | `dist/boot-test-<ver>.log` | Raw serial log from the passing headless boot test. |
   | `dist/VERIFY_ALL.txt` | PASS/FAIL summary of every verify-all gate. |

7. Creation or update of the GitHub release `v<ver>` on the current commit,
   attaching the image, ISO, checksums, changelog, boot log and verify summary.
   - If `VERIFY_OK=1`, the release is published (and marked prerelease for
     `alpha`/`beta`/`rc` versions).
   - If any gate failed or `--force-draft` was passed, the release is created
     as a draft.
8. Prints the release URL.

Useful options:

```sh
./tools/release.sh --no-github      # build + verify + dist/SHA256SUMS only
./tools/release.sh --skip-build     # reuse existing build/ and build-x86/
./tools/release.sh --force-draft    # always draft
./tools/release.sh --tag TAG       # override tag (default v<VERSION>)
```

Large artifacts (`*.img`, `*.iso`, `dist/`) are ignored by git and live only on
the GitHub release page; only source, docs, scripts and screenshots are
committed.

## 5. Verify a downloaded release

```sh
gh release download v0.0.4-alpha -R haseeb-heaven/reunix
shasum -a 256 -c SHA256SUMS        # macOS
sha256sum -c SHA256SUMS            # Linux
```

Boot the image headlessly and interact on VGA, or run the automated boot test:

```sh
qemu-system-i386 -M pc -m 32M -rtc base=utc \
  -drive file=reunix-0.0.4-x86.img,format=raw,media=disk \
  -vga std -display none -serial file:serial.log \
  -monitor unix:/tmp/reunix-mon.sock,server,nowait
```

The default image boots to `ReUnix login:`. Default accounts provisioned for
the test image are `root` / `root`, `reunix` / `reunix`, `guest` / `guest`
(see `tools/build-reunix-image.sh`); change them before any real use. After
logging in as `root`, run `/usr/bin/ude` to start the UDE desktop.

## 6. Promotion to stable (`master`)

When a tested release should become stable, open a pull request from `develop`
into `master` (or cherry-pick the release commits), repeat the verify-all gate
on the promoted commit, and note the promotion in `CHANGELOG.md`. `master` and
`develop` share the same tag scheme; the release artifact is the one attached
to the tag.
