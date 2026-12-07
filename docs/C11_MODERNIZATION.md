# C11 modernization policy

ReUnix will modernize the downstream buildable copy of historical C code while preserving the original source unchanged. Modernization is mechanical unless a behavioral correction is explicitly justified.

## Allowed transformations

- K&R definitions to ANSI C11 definitions with explicit return and parameter types.
- Function declarations to prototypes and `void` parameter lists.
- Explicit integer and pointer conversions where required by the compiler.
- Required undefined-behavior corrections with a historical-change entry.
- C11-compatible headers and build rules for the IA-32 target.

## Preservation requirements

- Preserve algorithms, data structures, system-call semantics, command behavior, and userland interfaces.
- Keep original source headers, comments, notices, and attribution intact.
- Do not insert a modern signature into an original file and do not claim historical authorship for downstream code.
- Every modernized file must be comparable against its pristine upstream counterpart.
- New ReUnix code uses clear C11 style and an explicit marker:

```c
/* ReUnix project code; downstream C11 implementation. */
```

The original author attribution remains in the upstream source and provenance documentation; the modernized copy is identified as a downstream ReUnix transformation.

