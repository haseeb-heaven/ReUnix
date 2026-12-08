# ReUnix complete local materials kit

The ignored `reunix-materials/` directory is the local bring-up kit for building and studying ReUnix. It is intentionally excluded from Git because it contains upstream archives, VM images, cloned repositories, and nested metadata. This manifest is the tracked source of truth for what belongs there.

## Required materials

| Material | Source | Expected local location |
|---|---|---|
| V7/x86 all-source archive | <https://www.nordier.com/v7x86/v7x86-0.8a-all.tar.xz> | `reunix-materials/upstream/v7x86-0.8a-all.tar.xz` |
| V7/x86 reference VM | <https://www.nordier.com/v7x86/releases/v7x86-0.8a-vm.zip> | `reunix-materials/upstream/v7x86-0.8a-vm.zip` |
| V7 source browser snapshot | <https://www.tuhs.org/cgi-bin/utree.pl?file=V7> | `reunix-materials/upstream/v7-reference.html` |
| Original V7 source mirror | <https://github.com/calmsacibis995/v7-src> | `reunix-materials/upstream/original-v7-v7-src/` at commit `c791eee8388f2b1c272ad838f017ef50f3a56e3d`; repository metadata reports no SPDX license |
| Nuklear | <https://github.com/Immediate-Mode-UI/Nuklear> | vendored in `vendor/third_party/nuklear/` at commit `4a6686d7460b1d2d5c4aae0c1e5d5e4c80c82f87`; local clone at `reunix-materials/third_party/nuklear/` is optional |
| stb | <https://github.com/nothings/stb> | `reunix-materials/third_party/stb/` |
| uthash | <https://github.com/troydhanson/uthash> | `reunix-materials/third_party/uthash/` |
| microui | <https://github.com/rxi/microui> | `reunix-materials/third_party/microui/` at commit `0850aba860959c3e75fb3e97120ca92957f9d057` |
| klib link from original brief | <https://github.com/WangYicheng/klib> | unavailable: repository returned 404 |

## Bootable outputs

| Output | Local location | Use |
|---|---|---|
| V7/x86 ISO | `reunix-materials/boot-images/reunix-v7x86-0.8a.iso` | QEMU CD boot, VM optical media, or physical disc |
| V7/x86 boot image | `reunix-materials/boot-images/v7x86-0.8a-boot.img` | Legacy boot/image experiments |
| Reference VM disk | `reunix-materials/extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img` | Reference VM disk for the supplied emulator configs |

## Checksums

Current downloaded archive checksums:

```text
05236c3635af5cdf1e70bc97b466964fa727e434dd4b80b97d3d85aae84329a7  reunix-materials/upstream/v7x86-0.8a-all.tar.xz
2813bdab1def102a268576c681313cefc423b5b0db45926d34ce3ae7c29c7b43  reunix-materials/upstream/v7x86-0.8a-vm.zip
0600eac50d4b9ccb5bfcfaf925a1e44c0cb6aa8b01870069a131ec7b11141e9e  reunix-materials/upstream/v7-reference.html
89491b6858a23621dbc6e86fa5c3d2f6a19a73595faed4d435347805b2b31dad  reunix-materials/upstream/original-v7-v7-src-c791eee.tar
fd14c2e7186db77cbdbc3c621f6fee872240f5f0f35ff9a2813a4d19e7598a32  reunix-materials/boot-images/reunix-v7x86-0.8a.iso
47cb6b78be9c768a244e5e2d246eb9e0e5b8fb73aaeb54bccca8540c9a519cb5  reunix-materials/boot-images/v7x86-0.8a-boot.img
```

Before using a new upstream revision, record its exact commit or checksum and inspect its license. Do not execute downloaded files directly on the host; boot VM material only through an isolated, documented QEMU invocation.

## Host prerequisites

- Clang/LLVM and LLD with IA-32 support.
- CMake and Make.
- QEMU `qemu-system-i386`.
- `xz`, `unzip`, Git, and GitHub CLI.

All prerequisites are present on the current development host. The current CMake smoke test is the only automated build in this bootstrap; the V7/x86 baseline must be built and booted in the next bring-up phase.

