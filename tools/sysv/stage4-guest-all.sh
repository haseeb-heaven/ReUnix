#!/bin/sh
# Stage 4 guest orchestration for UnixWare 1.0 (SVR4.2-derived).
# Runs kernel tuning, then fills in only the missing parts of Stage 3 and
# Stage 4.  Idempotent: on an already-built guest it only re-validates the
# kernel/header shims and returns quickly.
set -x
ulimit -f 100000
DIR=/work/src/guest-scripts

sh $DIR/stage4-guest-prep.sh
rc=$?
if [ $rc -eq 42 ]; then
    echo "STAGE4_REBOOT_NEEDED"
    exit 42
fi
if [ $rc -ne 0 ]; then
    echo "STAGE4_PREP_FAILED=$rc"
    exit 1
fi

if [ ! -x /opt/gcc295/bin/g++ ] || [ ! -f /usr/lib/libcompat.so ] || [ ! -f /usr/X/lib/libXpm.so.4.0 ]; then
    sh $DIR/stage3-guest-toolchain.sh
fi

if [ ! -f /work/src/qt-1.44/lib/libqt.so.1.44 ]; then
    sh $DIR/stage3-guest-qt.sh
fi

if [ ! -x /work/kde/bin/kwm ]; then
    sh $DIR/stage3-guest-kde.sh
fi

# after toolchain/KDE configure exist, re-apply headers, compat and config fixes
sh $DIR/stage4-guest-prep.sh || exit 1
sh $DIR/stage4-guest-apps.sh || exit 1

set +x
echo "STAGE4_ALL_DONE"
