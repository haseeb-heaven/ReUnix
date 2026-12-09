# True Unix Package Management (`/usr/bin/upkg`)

`os/user/cmd_upkg.c` provides a native IA-32 package registry and file-integrity
verifier inspired by OpenIndiana IPS (`pkg5`), operating on `/tmp/upkg.db` without
requiring Python or illumos APIs.

- `upkg install <name> <version> <file>`: validates `<file>` via `stat()` and registers its name, version, byte size, and path.
- `upkg list`: lists registered packages.
- `upkg verify <name>`: re-stats the registered file and verifies byte-size integrity (`UPKG_VERIFY_OK <name>`).
- `upkg remove <name>`: unregisters the package entry.
- **QEMU Verification:** `PASS kernel-os-services` exercises `install`, `list`, `verify`, and `remove` on `/usr/bin/dbus-daemon`.
