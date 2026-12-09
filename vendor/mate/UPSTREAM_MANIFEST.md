# Upstream MATE Desktop Provenance Manifest

All upstream desktop components targeted by `feat/mate-att-unix` originate directly
from the official [MATE Desktop](https://github.com/mate-desktop) organization and
are fetched into `reunix-materials/third_party/mate/` via `tools/fetch-mate-upstream.sh`.

## Cloned Repositories (18 Modules)

| Upstream Repository | Cloned Commit SHA | License Files | ReUnix Branded Name |
| --- | --- | --- | --- |
| `mate-common` | `e9a1263f6abf94085a9de4688ea44f0f246fd9b3` | `COPYING` | Build macros |
| `mate-desktop` | `24d5b753f8688435c85fa309f1a26c34451f0b33` | `COPYING,COPYING.LIB` | `UDesktop` (`libmate-desktop`) |
| `mate-menus` | `182ff879ecac09943690b35253e067cbf55d14e2` | `COPYING,COPYING.LIB` | Freedesktop menu library |
| `mate-panel` | `7ee0959bbb2302792ef2ef1993e0672192685493` | `COPYING,COPYING.LIB` | `UPanel` |
| `marco` | `3e2692603901951ff5765cafe7fe4df7d8d69c13` | `COPYING` | `UWindowManager` |
| `mate-session-manager` | `25c3158395bbbac9f4b08e8d5363bb779edf8c98` | `COPYING` | `USession` |
| `mate-control-center` | `ba91b10e3080a2cd97246507687ea57c62ee3e26` | `COPYING` | `USettings` |
| `mate-settings-daemon` | `8e9a034cd1af054254a0686c143c243b0b232b09` | `COPYING,COPYING.LIB` | `USettingsDaemon` |
| `caja` | `205c9c78e8b5451c58e644399748b1ef06f343e6` | `COPYING,COPYING.LIB` | `UFiles` |
| `pluma` | `b5e619eb833d44d52b9c6cb5677c89b9d7749a3e` | `COPYING` | `UEditor` |
| `mate-terminal` | `3ba51cb0642c8c52c15a4f61fecf34f8c41cf3d6` | `COPYING` | `UTerminal` |
| `mate-system-monitor` | `33e45b5435103a27c954b63fdec2cac014f57b7d` | `COPYING` | `UMonitor` |
| `eom` | `1c6706bc589bae740a8cd16daceb39f64a4b50b4` | `COPYING` | `UViewer` |
| `atril` | `ae6d338a6b88782b7811be69b1a5aa9600da4ded` | `COPYING` | `UDocumentViewer` |
| `engrampa` | `ab95bf007e87d7311bf105db79d42644e0d428f1` | `COPYING` | `UArchive` |
| `mate-calc` | `7d52f50539d6c210af0179a1c4bcf5c85d68e3a7` | `COPYING` | `UCalculator` |
| `mate-utils` | `c045dfb7e941f341c1d917837871dfcc90f8f4c2` | `COPYING` | `UScreenshot` |
| `mozo` | `89b443b9e082bc62d0726e0ca0664e3b17ad37af` | `COPYING` | `UMenuEditor` |

## Upstream Build Order

`mate-common` -> `mate-desktop` -> `mate-menus` -> `mate-settings-daemon` -> `marco` ->
`mate-panel` -> `mate-session-manager` -> `mate-control-center` -> `caja` -> `pluma` ->
`mate-terminal` -> `mate-system-monitor` -> `eom` -> `atril` -> `engrampa` ->
`mate-calc` -> `mate-utils` -> `mozo`

## Target Sysroot Prerequisites (Not Yet Bootable on IA-32)

Real upstream MATE binaries require the following stack in the AT&T True Unix IA-32 sysroot
(see `docs/SVR4_MATE_AUDIT.md` and `docs/MATE_DESKTOP_PLAN.md`):

1. AT&T SVR4 kernel + userland ABI: `ELF32` dynamic linker (`ld.so.1`), `mmap` / `munmap` / `mprotect`, `AF_UNIX` domain sockets, POSIX threads (`pthreads`).
2. Display & IPC stack: `X.Org / libX11`, `D-Bus` (`dbus-1`).
3. Graphics & toolkit stack: `GLib >= 2.58` (`glib-2.0`, `gio-unix-2.0`), `Cairo`, `Pango`, `GTK 3 >= 3.24` (`gtk+-3.0`), `dconf`.
