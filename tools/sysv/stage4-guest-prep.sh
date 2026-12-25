#!/bin/sh
# Stage 4 guest preparation for UnixWare 1.0 (SVR4.2-derived).
# 1. Raises the SVR4.2 kernel per-process virtual-memory tunables.  The 16 MiB
#    default (SVMMLIM/HVMMLIM) is the real cause of the g++ "virtual memory
#    exhausted" failure when compiling kfmgui.cpp; idbuild -B rebuilds the
#    kernel and the script exits 42 so the host pipeline can reboot the guest.
# 2. Adds the remaining SVR4.2 header prototypes (seteuid, index/rindex,
#    C++-guarded bcopy/bzero/bcmp) and libcompat shims (__thr_errno, killpg)
#    needed by kvt, kdm and libm.a.
# 3. Converts the C++ comment generated into config.h by KDE's configure.
set -x
ulimit -f 100000
ulimit -d unlimited

# --- 1. kernel virtual memory limits ---
CUR=`/etc/conf/bin/idtune -g SVMMLIM | awk '{print $1}'`
if [ "$CUR" != "0x7FFFFFFF" ]; then
    cd /etc/conf/bin || exit 1
    ./idtune SVMMLIM 0x7FFFFFFF
    ./idtune HVMMLIM 0x7FFFFFFF
    ./idtune SDATLIM 0x7FFFFFFF
    ./idtune HDATLIM 0x7FFFFFFF
    ./idtune SSTKLIM 0x7FFFFFFF
    ./idtune HSTKLIM 0x7FFFFFFF
    ./idtune SFSZLIM 0x7FFFFFFF
    ./idtune HFSZLIM 0x7FFFFFFF
    ./idtune MAXUMEM 32768
    ./idtune MAXPMEM 16384
    ./idtune ARG_MAX 51200
    ./idbuild -B > /work/idbuild-stage4.log 2>&1
    echo "STAGE4_REBOOT_NEEDED"
    exit 42
fi

FIXINC=/opt/gcc295/lib/gcc-lib/i386-univel-sysv4.2/2.95.3/include

# --- 2. header prototypes ---
for f in /usr/include/unistd.h "$FIXINC/unistd.h"; do
    [ -f "$f" ] || continue
    if ! grep -q 'int seteuid' "$f"; then
        cat >> "$f" << 'EOF'
#ifdef __cplusplus
extern "C" {
#endif
int seteuid(uid_t);
int setegid(gid_t);
int setreuid(uid_t, uid_t);
int setregid(gid_t, gid_t);
#ifdef __cplusplus
}
#endif
EOF
    fi
done

for f in /usr/include/string.h "$FIXINC/string.h"; do
    [ -f "$f" ] || continue
    # The old C parser in kdm/reset.c trips over bare ANSI bcopy prototypes.
    if grep -q '^void bcopy' "$f"; then
        grep -v -e '^void bcopy' -e '^void bzero' -e '^int bcmp' "$f" > /tmp/stage4-string.new
        cp /tmp/stage4-string.new "$f"
    fi
    if ! grep -q '__stage4_protos' "$f"; then
        cat >> "$f" << 'EOF'
/* __stage4_protos */
#ifdef __cplusplus
extern "C" {
#endif
int strcasecmp(const char *, const char *);
int strncasecmp(const char *, const char *, size_t);
void bcopy(const void *, void *, int);
void bzero(void *, int);
int bcmp(const void *, const void *, int);
char *index(const char *, int);
char *rindex(const char *, int);
#ifdef __cplusplus
}
#endif
EOF
    fi
done

# --- 3. libcompat shims (libm.a merr.o and kdm/session.c need these) ---
if [ -d /work/compat ] && [ -f /work/compat/compat.c ]; then
    if ! grep -q '__thr_errno' /work/compat/compat.c; then
        cat >> /work/compat/compat.c << 'EOF'
#include <errno.h>
#include <signal.h>
int *__thr_errno(void) { return &errno; }
int killpg(int pgrp, int sig) { return kill(-pgrp, sig); }
EOF
    fi
    cd /work/compat || exit 1
    /opt/gcc295/bin/gcc -O -fPIC -c compat.c -o compat.o
    # link to a temp file: -lcompat is injected by the GCC specs file, so
    # linking directly onto /usr/lib/libcompat.so truncates it in place.
    /opt/gcc295/bin/gcc -shared -Wl,-soname,libcompat.so -o /tmp/libcompat.new.so compat.o
    cp /tmp/libcompat.new.so /usr/lib/libcompat.so
fi

# --- 4. config.h C++ comment emitted by KDE's configure ---
for f in /work/src/kdebase-1.1.2/config.h /work/src/kdelibs-1.1.2/config.h; do
    [ -f "$f" ] || continue
    if grep -q '// defined in fakes.cpp' "$f"; then
        sed 's|// defined in fakes.cpp|/* defined in fakes.cpp */|' "$f" > /tmp/stage4-config.new
        cp /tmp/stage4-config.new "$f"
    fi
done

set +x
echo "Stage 4 guest preparation complete"
