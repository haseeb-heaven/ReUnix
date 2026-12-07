# ReUnix source and userland layers

ReUnix is built from the original Research Unix lineage outward. The original kernel and original userland are core project material, not optional references.

## Required layers

1. **Original Research Unix V7** — preserved at the repository root in
   `kernel/`, `userland/`, `utils/`, and `shell/`, byte-identical to upstream and
   marked by a `NOTICE.md` in each directory. `vendor/unix-v7/PROVENANCE.md`
   records the mapping and `vendor/unix-v7/MANIFEST.sha256` records checksums.
2. **V7/x86 port** — preserve Robert Nordier’s IA-32 boot, compiler, assembly, device, and hardware adaptations separately from original V7.
3. **ReUnix compatibility and hardware layer** — add C11 modernization, framebuffer, keyboard, mouse, storage, boot, and compatibility code as isolated adapters or new files.
4. **UDE (Unix Desktop Environment)** — build the desktop, terminal, file manager, launcher, and window manager above the existing V7 process and userland model.

## Userland preservation rule

The original V7 userland remains available and executable. This includes the original shell and available commands such as `sh`, `ls`, `cat`, `cp`, `mv`, `rm`, `mkdir`, `vi`, `ed`, `grep`, and `find`. UDE invokes or wraps these programs; it does not remove them or replace them merely for convenience.

New graphical applications are additional programs. They must use the real V7 filesystem, file descriptors, process model, terminal interfaces, and error semantics wherever practical.

## System-call policy

- First use existing V7 system calls and userland facilities.
- If a desktop feature cannot be implemented with those interfaces, add the smallest documented extension.
- Never remove or change the meaning of an original system call to make the GUI easier.
- New calls require a design note, kernel/user ABI definition, compatibility behavior, tests, and an entry in `HISTORICAL_CHANGES.md`.
- Prefer a device endpoint, adapter, daemon, or existing process boundary before adding a new syscall.

## Attribution markers

Historical author attribution is represented by preserved source headers, upstream license files, exact source checksums, and this provenance map. New files use a clear header such as:

```c
/* ReUnix project code; not part of original Research Unix V7. */
```

Do not add Dennis M. Ritchie or Ken Thompson signatures to new code. Their names identify the historical Unix authors; they do not imply authorship of UDE or downstream work.

