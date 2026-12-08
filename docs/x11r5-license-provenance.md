# License and provenance audit

SVR4.2 X11R5 is a mixed-origin tree:
- X11R5 originates with the MIT X Consortium and its licence (permissive MIT-style;
  `common/X11R5/lib/X/copyright.h` exists in the tree).
- The SVR4.2 files themselves carry USL/AT&T proprietary notices, e.g.
  `common/X11R5/server/dix/main.c`: "Copyright (c) 1990, 1991, 1992 UNIX System
  Laboratories, Inc." and "THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF UNIX System
  Laboratories, Inc."; same in `lib/Xaw/Text.c`, which additionally carries DEC/MIT
  copyright text.
- The SVR4.2 repositories are a source-availability artifact of a proprietary product
  lineage (AT&T/USL/Novell/SCO). Public hosting does not grant redistribution rights.

Rules applied:
- No X11R5 file may be copied into ReUnix until file-level provenance and
  redistribution rights are established.
- Microwindows is separate: its LICENSE states MPL 1.1 with GPL 2.0 as the alternative
  (audited at the pinned revision).

Attribution inventory for any future import must record: upstream repo, revision,
original path, original notices, modifications and the ReUnix destination path.
