# Research Unix V10 source (vendored subset)

Upstream: <https://github.com/Alhadis/Research-Unix-v10>
Pinned commit: `59b9cdae24725c9832d4ff615cf22507d26796f3`
Upstream path: `v10/cmd/*.c`

This directory holds verbatim copies of the 41 Research Unix V10 command
sources compiled into ReUnix Original. The complete upstream snapshot is
fetched locally by `tools/fetch-v10-source.sh` and is not redistributed here
(upstream licensing is uncertain; see the upstream `README` and `COPYING.pdf`).
The ReUnix MIT license does not apply to these historical sources.

`v10/MANIFEST.sha256` records the SHA-256 of every vendored file relative to
`v10/cmd/`. Verify with:

```sh
(cd vendor/research-unix-v10/v10/cmd && shasum -a 256 -c ../MANIFEST.sha256)
```
