# Upstream source boundary

This directory is the provenance boundary for source imported into ReUnix.

```text
vendor/
├── original-v7/     pristine Research Unix V7 source and userland
├── v7x86/           pristine Robert Nordier V7/x86 port
├── third_party/     reviewed GUI and utility libraries with original licenses
└── patches/         reviewable downstream patches only
```

Historical kernel and userland files must remain readable and attributable. Do not silently replace them with new implementations.

