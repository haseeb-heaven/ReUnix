# Build and test

Hosted:
```
cmake -S . -B build && cmake --build build
ctest --test-dir build -R "ude-"      # 16/16 suites pass
```
IA-32 V7:
```
sh tools/build-reunix-image.sh       # kernel + build-x86/ude (a.out 0407) + bootable image
```
QEMU boot: verified via kernel serial log (`REUNIX_FB_OK 1280x720x32`) and the UDE
framebuffer. The known-failing `vendor-v7-sources` check is a pre-existing material
checkout issue unrelated to UDE.

No Xfce component was built or tested because none can be built on this platform.
