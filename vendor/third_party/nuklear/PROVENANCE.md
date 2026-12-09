# Nuklear provenance

Third-party GUI library, not part of original Research Unix V7.

- Upstream: <https://github.com/Immediate-Mode-UI/Nuklear>
- Pinned commit: `4a6686d7460b1d2d5c4aae0c1e5d5e4c80c82f87`
  (2026-11-18, "menu: switch to a hovered title while another menu is open")
- Vendored files: `nuklear.h`, `LICENSE`
- `nuklear.h` SHA-256:
  `6c3324b001c13910a46d9b651bc44781cf515c39a4c92b70f587d965060d8eac`
- License: dual-licensed by upstream as MIT or public domain; see `LICENSE`.

Only the single-header library and its license are vendored. The upstream
repository's demos, examples and fonts are not part of ReUnix.

This tracked copy replaces the former local-only clone under
`reunix-materials/third_party/nuklear/`, so a clean checkout builds without a
separate dependency download.
