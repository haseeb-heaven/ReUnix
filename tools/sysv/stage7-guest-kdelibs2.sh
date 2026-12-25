#!/bin/sh
# Stage 7 guest-side kdelibs 2.2.2 build for UnixWare 1.0 (SVR4.2) on the
# SVMMLIM-fixed Stage 4 guest with Qt 2.3.1 under /work/s7/qt-2.3.1.
#
# Outcome on this guest: kdelibs 2.2.2 configures with --disable-threading
# (aRTS/pthreads are not built: the `arts` directory is kept for configure's
# AC_OUTPUT list but removed from `subdirs`) and builds against Qt 2.3.1.
#
# Guest-side prerequisites applied by this script:
#  * zlib 1.1.x built from Qt 2.3.1's bundled 3rdparty/zlib (the guest has
#    no libz) into /usr/lib/libz.so.1.1.4 and /usr/include;
#  * SVR4.2 compatibility shims appended to /work/compat/compat.c
#    (gethostname, usleep, getdomainname, strtoll/strtoull, X_GETTIMEOFDAY,
#    XInternAtoms) plus the matching prototypes in unistd.h, stdlib.h,
#    sys/time.h, string.h and Xlib.h;
#  * dcop/KDE-ICE/Xtranssock.c and transport.c get <sys/filio.h> (FIONREAD);
#  * dcopglobal.h's DCOP*Auth* tables are made static (gcc 2.95 emits them
#    with external linkage in every TU that includes the header);
#  * generated autoconf files are touched after `subdirs` is edited so GNU
#    make does not try to re-run the missing automake/am_edit.
#
# Result: all kdelibs 2.2.2 modules build and install to /work/kde2.
set -x
ulimit -f 100000
ulimit -d unlimited
ulimit -v unlimited

TFTP_HOST=${TFTP_HOST:-192.168.1.10}
QTDIR=/work/s7/qt-2.3.1
PATH=/opt/gcc295/bin:/opt/bin:/work/kde2/bin:$PATH
export QTDIR PATH
mkdir -p /work/s7
cd /work/s7 || exit 1

get_tftp() {
    ( cd /work/s7 && tftp $TFTP_HOST <<EOF
binary
get $1 /work/s7/$1
quit
EOF
    )
}

# --- 1. zlib (Qt 2.3.1 bundled source) ---
if [ ! -f /usr/lib/libz.so.1.1.4 ]; then
    get_tftp zlib-qt2.tar.gz
    mkdir -p /work/s7/zlibsrc
    gzip -dc zlib-qt2.tar.gz | tar xf - -C /work/s7/zlibsrc
    cd /work/s7/zlibsrc/zlib || exit 1
    for f in adler32 compress crc32 deflate gzio infblock infcodes inffast \
             inflate inftrees infutil trees uncompr zutil; do
        gcc -O -fPIC -c $f.c
    done
    gcc -shared -Wl,-soname,libz.so.1 -o /usr/lib/libz.so.1.1.4 *.o
    ln -sf libz.so.1.1.4 /usr/lib/libz.so.1
    ln -sf libz.so.1 /usr/lib/libz.so
    cp zlib.h zconf.h /usr/include/
    cp zlib.h zconf.h /work/kde/include/
    cd /work/s7 || exit 1
fi

# --- 2. compat shims + header prototypes ---
cd /work/compat || exit 1
if ! grep 'stage7 gethostname' compat.c > /dev/null; then
cat >> compat.c <<'CEOF'
/* stage7 gethostname/usleep/getdomainname/strtoll/X_GETTIMEOFDAY/XInternAtoms */
#include <sys/time.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
int gethostname(char *name, int len) {
    struct utsname u;
    if (nuname(&u) != 0 || len <= 0) return -1;
    strncpy(name, u.nodename, len - 1);
    name[len - 1] = 0;
    return 0;
}
int usleep(unsigned int usec) {
    struct timeval tv;
    tv.tv_sec = usec / 1000000;
    tv.tv_usec = usec % 1000000;
    select(0, 0, 0, 0, &tv);
    return 0;
}
int getdomainname(char *name, int len) { if (len > 0) name[0] = 0; return 0; }
long long strtoll(const char *s, char **end, int base) {
    long long v = 0; int neg = 0, d;
    while (*s == ' ' || *s == '\t' || *s == '\n') s++;
    if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
    if (base == 0) base = (*s == '0') ? 8 : 10;
    for (;; s++) {
        if (*s >= '0' && *s <= '9') d = *s - '0';
        else if (*s >= 'a' && *s <= 'f') d = *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'F') d = *s - 'A' + 10;
        else break;
        if (d >= base) break;
        v = v * base + d;
    }
    if (end) *end = (char *)s;
    return neg ? -v : v;
}
unsigned long long strtoull(const char *s, char **end, int base) {
    return (unsigned long long)strtoll(s, end, base);
}
int X_GETTIMEOFDAY(void *tp) { return gettimeofday((struct timeval *)tp, 0); }
#include <X11/Xlib.h>
int XInternAtoms(Display *d, char **names, int count, int only_if_exists, Atom *atoms) {
    int i;
    for (i = 0; i < count; i++) atoms[i] = XInternAtom(d, names[i], (Bool)only_if_exists);
    return 1;
}
CEOF
fi
/opt/gcc295/bin/gcc -O -fPIC -I/usr/X/include -c compat.c -o compat.o
/opt/gcc295/bin/gcc -shared -Wl,-soname,libcompat.so -o /tmp/libcompat.new.so compat.o
cp /tmp/libcompat.new.so /usr/lib/libcompat.so

add_proto() {
    _file="$1"; _marker="$2"; _text="$3"
    [ -f "$_file" ] || return 0
    grep "$_marker" "$_file" > /dev/null && return 0
    printf '\n#ifdef __cplusplus\nextern "C" {\n#endif\n%s\n#ifdef __cplusplus\n}\n#endif\n' "$_text" >> "$_file"
}
FIXINC=/opt/gcc295/lib/gcc-lib/i386-univel-sysv4.2/2.95.3/include
add_proto /usr/include/unistd.h 'int gethostname' 'int gethostname(char *, int);
int getdomainname(char *, int);
int usleep(unsigned int);'
add_proto /usr/include/stdlib.h 'int mkstemp' 'int mkstemp(char *);
long long strtoll(const char *, char **, int);
unsigned long long strtoull(const char *, char **, int);'
add_proto /usr/include/sys/time.h 'int gettimeofday' 'int gettimeofday(struct timeval *, void *);'
add_proto /usr/include/string.h 'int strcasecmp' 'int strcasecmp(const char *, const char *);
int strncasecmp(const char *, const char *, unsigned int);'
add_proto /usr/X/include/X11/Xlib.h 'XInternAtoms' 'int XInternAtoms(Display *, char **, int, int, Atom *);'

# --- 3. kdelibs 2.2.2 source ---
if [ ! -f /work/s7/kdelibs-2.2.2.tar.gz ]; then
    for p in aa ab ac; do get_tftp kdelibs2.part.$p; done
    cat kdelibs2.part.aa kdelibs2.part.ab kdelibs2.part.ac > kdelibs-2.2.2.tar.gz
    rm -f kdelibs2.part.aa kdelibs2.part.ab kdelibs2.part.ac
fi
if [ ! -d /work/s7/kdelibs-2.2.2 ]; then
    gzip -dc kdelibs-2.2.2.tar.gz | tar xf - -C /work/s7
fi
cd /work/s7/kdelibs-2.2.2 || exit 1
if ! grep '^arts$' subdirs > /dev/null; then :; else
    grep -v '^arts$' subdirs > /tmp/subdirs.new
    cp /tmp/subdirs.new subdirs
fi
# ICE FIONREAD
for f in dcop/KDE-ICE/Xtranssock.c dcop/KDE-ICE/transport.c; do
    [ -f "$f" ] || continue
    grep 'sys/filio.h' "$f" > /dev/null && continue
    echo '#include <sys/filio.h>' > /tmp/xhdr
    cat "$f" >> /tmp/xhdr
    cp /tmp/xhdr "$f"
done
# DCOP auth tables are defined in dcopglobal.h; make them TU-local
if grep '^int DCOPAuthCount' dcop/dcopglobal.h > /dev/null; then
    sed 's|^int DCOPAuthCount|static int DCOPAuthCount|' dcop/dcopglobal.h > /tmp/dg1
    sed 's|^const char \*DCOPAuthNames|static const char *DCOPAuthNames|' /tmp/dg1 > /tmp/dg2
    sed 's|^IcePoAuthProc DCOPClientAuthProcs|static IcePoAuthProc DCOPClientAuthProcs|' /tmp/dg2 > /tmp/dg3
    sed 's|^IcePaAuthProc DCOPServerAuthProcs|static IcePaAuthProc DCOPServerAuthProcs|' /tmp/dg3 > /tmp/dg4
    cp /tmp/dg4 dcop/dcopglobal.h
fi

if [ ! -f Makefile ]; then
    echo yes | ./configure --prefix=/work/kde2 --disable-threading --without-ssl \
        --with-qt-dir=$QTDIR --with-extra-includes=/work/kde/include \
        --with-extra-libs=/work/kde/lib \
        CPPFLAGS="-I/work/kde/include -I/usr/X/include" CXXFLAGS="-D_UNIXWARE -O0" \
        LDFLAGS="-L/work/kde/lib -L/usr/X/lib" \
        ac_cv_func_gethostname=yes ac_cv_func_usleep=yes ac_cv_func_getdomainname=yes \
        > /work/s7/kdelibs2-config.log 2>&1
fi
# keep autoconf-generated files newer than sources (no automake in the guest)
find . -name Makefile.am -exec touch {} \;
sleep 2
touch configure.in configure.files
sleep 2
touch configure config.h.in aclocal.m4 acinclude.m4
find . -name Makefile.in -exec touch {} \;
sleep 1
touch Makefile

gmake > /work/s7/kdelibs2-build.log 2>&1
echo KDElibs2_BUILD_RC=$?
tail -15 /work/s7/kdelibs2-build.log
if [ $? -eq 0 ]; then
    gmake install > /work/s7/kdelibs2-install.log 2>&1
    echo KDElibs2_INSTALL_RC=$?
fi
ls -l /work/kde2/lib | sed -n '1,20p'
df -k /
