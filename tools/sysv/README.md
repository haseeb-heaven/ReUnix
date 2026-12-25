# System V / KDE track — QEMU helper scripts

This directory belongs to the isolated AT&T System V + KDE 1.x track (issues #62, #61, ADR-006).
It does not touch the Research Unix V7 tools (`tools/*.sh`), kernel, userland or UDE desktop.

All disk images, floppy media and downloaded archives stay **outside** the repository, under
`~/.capy/work/sysv/` on this workstation. Only scripts and documentation are versioned here.

## Verified environment (Stage 2, 2026-12-25)

| Target | Media | Status |
|---|---|---|
| AT&T UNIX System V/386 Release 4.0 Version 2.1 | `RawImages/UNIX_SYSVr4v21_01..10_base_XXof10.img` from archive.org item `att-unix-sysv-386-r4.0v2.1` | Installed to disk and booted to login (`uname -a`: `svr4 svr4 4.0 2.1 i386 386/AT`). Base package has no C compiler or make. |
| UnixWare 1.0 Personal Edition (SVR4.2, Univel 1992) | Tenox LEMU portable kit `unixware10x86-lemu.tar.lz` (74 MB) | Boots to X graphical login, text shell over telnet, USL `cc` + `make`, `gcc` + `g++` 2.5.8, GNU make 3.70, X11R5 libraries and Xlib/Xt headers. |

The UnixWare 1.0 kit already carries the development toolchain and is the practical build-host base for
Stages 3+. Its disk image is a scratch download and was not copied into this repository.

## Scripts

```sh
# Boot the installed AT&T SVR4.0 v2.1 disk headless.
SVR4_MON_PORT=4444 tools/sysv/run-svr4v21.sh

# Boot the UnixWare 1.0 image with Tenox's LEMU QEMU fork.
# The telnet console listens on 127.0.0.1:25023 (user/user, then su - root/root).
UNIXWARE_MON_PORT=4445 tools/sysv/run-unixware10.sh
```

Both scripts expect the scratch media directory at `~/.capy/work/sysv/` (override with
`REUNIX_SYSV_WORKDIR`). `tools/sysv/monitor.sh <port> <monitor command>` sends one QEMU monitor command
using `nc`; for example:

```sh
tools/sysv/monitor.sh 4444 "screendump /tmp/screen.ppm"
tools/sysv/monitor.sh 4445 "screendump /tmp/uxw.ppm"
```

With `-display none`, read the guest screen with `screendump` (PPM; convert with `sips -s format png`)
and drive the keyboard with `sendkey`.

## Media and SHA-256 (all kept outside the repository)

AT&T SVR4.0 v2.1 base floppies (`https://archive.org/download/att-unix-sysv-386-r4.0v2.1/RawImages/`):

```
68d1a89e92599b723342ef4020432efc8ccc4ad30e3d63645573a0e7f2f9ffb3  base_01.img  UNIX_SYSVr4v21_01_base_01of10.img
f10142f68d2b5257e953e11bd8e2c3ae976b29e303542eb39ecb9deb237507cb  base_02.img  UNIX_SYSVr4v21_02_base_02of10.img
03e38d6146de14ac91792bb5b49b847c75308c7edb02468133b754c692a0832d  base_03.img  UNIX_SYSVr4v21_03_base_03of10.img
249a42be54dbf669176414b81668e125c079c434fec3a4d32da39b2cddd38970  base_04.img  UNIX_SYSVr4v21_04_base_04of10.img
7699a1d94c7553486ee138a00f15e48dff8f986751daf395b7204d70aa68d812  base_05.img  UNIX_SYSVr4v21_05_base_05of10.img
347a90b65d70912815b5a880577c571a1bab4e465752efc040eb02d2aeb889ec  base_06.img  UNIX_SYSVr4v21_06_base_06of10.img
6243bbc0150adcf39cae8690709792662ed7101c69f937f5f8a0366568565070  base_07.img  UNIX_SYSVr4v21_07_base_07of10.img
255e1ab8188df9862d5d01bf82675fec623eb4fa2f216a2ccd2abbe19eebdc6c  base_08.img  UNIX_SYSVr4v21_08_base_08of10.img
df5a2a60abb2cd8470a5f3a83670bef53b54dc1eda29044b6a647ca87c48b645  base_09.img  UNIX_SYSVr4v21_09_base_09of10.img
d7be3a48bf0e50e5135abb8bcee6b9f0fc833668d526bf49ee0d750c90d4ca8d  base_10.img  UNIX_SYSVr4v21_10_base_10of10.img
```

UnixWare 1.0 LEMU kit and sources:

```
8ea39ed5fea30f0d9e3669fd9da95947c952114cbddf95813330ff721f2d6aab  unixware10x86-lemu.tar.lz
fb44eabfb88eabdc245b761e25c6856ddb24b6ed35d75abf7db4e84cd34afc36  unixware10.qcow2  (inside the kit)
999513daec736b961d2392bfb9da53fa24dc0e328a46c02b32a9445c46b8b4e3  bin/macos-arm64/qemu-system-i386
```

GCC 2.95.3 source for the Stage 3 bootstrap attempt:

```
2a950e220c2f64c4abf781be3bb6d4c472ef8b3685873e77061788df85c6d5da  gcc-2.95.3.tar.gz  https://gcc.gnu.org/pub/gcc/releases/gcc-2.95.3/gcc-2.95.3.tar.gz
fb5851098a0ab0d6b1d2c18ef834453943bebda7169b583f0cdd4c41d139ff4d  qt-1.44.tar.gz
```

No USL/AT&T binaries or media are stored in ReUnix. Licence status remains unresolved; this track
is evaluation-only until the owner makes the licensing decision recorded in ADR-006.
