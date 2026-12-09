# True Unix System Services (`/usr/bin/usvc`)

`os/user/cmd_usvc.c` provides a lightweight, offline-first service supervisor for
AT&T True Unix inspired by OpenIndiana SMF without illumos kernel dependencies.

- `usvc run <service> <exec_path>`: launches `<exec_path>`, tracks PID in `/tmp/usvc.<service>.pid`, waits on child exit, and cleans up PID state.
- `usvc status <service>`: probes service liveness via `kill(pid, 0)`.
- `usvc stop <service>`: sends `SIGTERM` and removes `/tmp/usvc.<service>.pid`.
- **QEMU Verification:** `PASS kernel-os-services` supervises `/usr/bin/elfhello` offline (`-nic none`).
