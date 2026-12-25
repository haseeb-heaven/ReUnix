#!/bin/sh
# Stage 3 guest-side bootstrap for UnixWare 1.0 (SVR4.2-derived).
# Copies the guest-side build material from the host TFTP server (192.168.1.10),
# installs missing X11 headers, guest-side libc shims, GNU binutils, GCC 2.95.3
# (C and C++ with libstdc++) and libXpm.  Nothing here is installed into the
# ReUnix repository; it all lives in the scratch guest under /work.
set -x
ulimit -f 100000
ulimit -d unlimited

TFTP_HOST=${TFTP_HOST:-192.168.1.10}
mkdir -p /work/src /work/compat /work/kde

get_tftp() {
    f=$1
    ( cd /work/src && tftp $TFTP_HOST <<EOF
binary
get $f /work/src/$f
quit
EOF
    )
}

get_split() {
    base=$1; parts=$2; out=$3
    rm -f /work/src/$base.part.* /work/src/$out
    for p in $parts; do
        get_tftp $base.part.$p
    done
    cat /work/src/$base.part.* > /work/src/$out
    rm -f /work/src/$base.part.*
}

get_tftp x11headers.tar.gz
get_tftp xpm-3.0c.tar.gz
get_tftp qt-1.44.tar.gz
get_tftp kdelibs-1.1.2.tar.gz
get_tftp kdesupport-1.1.2.tar.gz
get_split gcc aa ab ac ad gcc-2.95.3.tar.gz
get_split binutils aa ab binutils-2.9.1.tar.gz
get_split kdebase aa ab ac kdebase-1.1.2.tar.gz

# --- X11R5 Xaw/Xmu headers and extensions (Qt/KDE only need the headers;
# the guest already carries libXaw/libXmu/libX11 from UnixWare) ---
gzip -dc /work/src/x11headers.tar.gz | tar xf - -C /
gzip -dc /work/src/xpm-3.0c.tar.gz | tar xf -
gzip -dc /work/src/qt-1.44.tar.gz | tar xf -
gzip -dc /work/src/gcc-2.95.3.tar.gz | tar xf -
gzip -dc /work/src/binutils-2.9.1.tar.gz | tar xf -
gzip -dc /work/src/kdelibs-1.1.2.tar.gz | tar xf -
gzip -dc /work/src/kdesupport-1.1.2.tar.gz | tar xf -
gzip -dc /work/src/kdebase-1.1.2.tar.gz | tar xf -

# --- Guest-only header compatibility fixes (UnixWare 1.2 SDK headers) ---
# X11R5 headers use implicit int functions which GCC 2.92 C++ rejects.
for f in /usr/X/include/X11/Xlib.h /usr/X/include/X11/Xutil.h /usr/X/include/X11/Xatom.h /usr/X/include/X11/Xresource.h /usr/X/include/X11/Xos.h; do
    [ -f $f ] || continue
    sed -e 's/^extern[ ][ ]*\([A-Za-z_][A-Za-z0-9_]*\)(/extern int \1(/' $f > /tmp/hdr.new
    cmp -s $f /tmp/hdr.new || cp /tmp/hdr.new $f
done
# Xos.h's index/rindex dock with Qt's QFile::index member in C++.
sed -e 's/^#define index strchr/\/* index removed *\//' \
    -e 's/^#define rindex strrchr/\/* rindex removed *\//' \
    /usr/X/include/X11/Xos.h > /tmp/xos.new
cp /tmp/xos.new /usr/X/include/X11/Xos.h
cat >> /usr/X/include/X11/keysymdef.h <<'EOF'
#ifndef XK_KP_Home
#define XK_KP_Home 0xff95
#define XK_KP_Left 0xff96
#define XK_KP_Up 0xff97
#define XK_KP_Right 0xff98
#define XK_KP_Down 0xff99
#define XK_KP_Prior 0xff9a
#define XK_KP_Next 0xff9b
#define XK_KP_End 0xff9c
#define XK_KP_Begin 0xff9d
#define XK_KP_Insert 0xff9e
#define XK_KP_Delete 0xff9f
#endif
EOF
# POSIX S_IS* macros missing from the UnixWare <sys/stat.h>.
cat >> /usr/include/sys/stat.h <<'EOF'
#ifndef S_ISLNK
#define S_ISLNK(m) (((m) & S_IFMT) == S_IFLNK)
#endif
#ifndef S_ISSOCK
#define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)
#endif
EOF
# SVR4 socket prototypes are absent from the SDK header; Qt/KDE need them.
cat >> /usr/include/sys/socket.h <<'EOF'
#ifdef __cplusplus
extern "C" {
#endif
int socket(int, int, int);
int connect(int, const struct sockaddr *, size_t);
int bind(int, const struct sockaddr *, size_t);
int listen(int, int);
int accept(int, struct sockaddr *, size_t *);
int recv(int, void *, int, int);
int send(int, const void *, int, int);
int recvfrom(int, void *, int, int, struct sockaddr *, size_t *);
int sendto(int, const void *, int, int, const struct sockaddr *, size_t);
int getsockname(int, struct sockaddr *, size_t *);
int getpeername(int, struct sockaddr *, size_t *);
int setsockopt(int, int, int, const void *, int);
int getsockopt(int, int, int, void *, int *);
int shutdown(int, int);
int socketpair(int, int, int, int *);
#ifdef __cplusplus
}
#endif
EOF
# select() is missing from <sys/time.h>.
cat >> /usr/include/sys/time.h <<'EOF'
#include <sys/select.h>
#ifdef __cplusplus
extern "C" {
#endif
int select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
#ifdef __cplusplus
}
#endif
EOF
# Old-style signal/sigaction declarations conflict in C++.
sed -e 's/void (\*sa_handler)();/void (*sa_handler)(int);/' \
    -e 's/(void(\*)())0/(void(*)(int))0/' \
    /usr/include/sys/signal.h > /tmp/sig.new
cp /tmp/sig.new /usr/include/sys/signal.h
sed '72s/.*/extern void (*signal(int, void (*)(int)))(int);/' /usr/include/signal.h > /tmp/sig2.new
cp /tmp/sig2.new /usr/include/signal.h
# UnixWare sys/utsname.h defines a K&R static uname() which C++ cannot parse.
sed 's/#if defined(__STDC__)/#if defined(__STDC__) || defined(__cplusplus)/' /usr/include/sys/utsname.h > /tmp/uts.new
echo '#define _STYPES 1' > /tmp/uts2.new
cat /tmp/uts.new >> /tmp/uts2.new
cp /tmp/uts2.new /usr/include/sys/utsname.h
cat >> /usr/include/string.h <<'EOF'
#ifdef __cplusplus
extern "C" {
#endif
int strcasecmp(const char *, const char *);
int strncasecmp(const char *, const char *, size_t);
#ifdef __cplusplus
}
#endif
EOF
cat >> /usr/include/stdlib.h <<'EOF'
#ifdef __cplusplus
extern "C" {
#endif
int setenv(const char *, const char *, int);
int unsetenv(const char *);
long lrand48(void);
void srand48(long);
double drand48(void);
#ifdef __cplusplus
}
#endif
EOF
cat >> /usr/include/unistd.h <<'EOF'
#ifdef __cplusplus
extern "C" {
#endif
int setenv(const char *, const char *, int);
int unsetenv(const char *);
#ifdef __cplusplus
}
#endif
EOF
# The g++ 2.95 fixincludes copies also need the same macros/prototypes.
FIXINC=/opt/gcc295/lib/gcc-lib/i386-univel-sysv4.2/2.95.3/include
# (fixincludes are created after the compiler is installed; they are patched below)

# --- Guest-side libc compatibility shims (snprintf, setenv, fnmatch,
# strcasecmp, mkstemp, uname, ...) ---
cat > /work/compat/compat.c <<'EOF'
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stddef.h>
#include <fcntl.h>
#include <unistd.h>
#include <ctype.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
extern char **_environ;
int strcasecmp(const char *a, const char *b){while(*a&&*b){int ca=tolower((unsigned char)*a),cb=tolower((unsigned char)*b);if(ca!=cb)return ca-cb;a++;b++;}return tolower((unsigned char)*a)-tolower((unsigned char)*b);}
int strncasecmp(const char *a,const char *b,size_t n){while(n&&*a&&*b){int ca=tolower((unsigned char)*a),cb=tolower((unsigned char)*b);if(ca!=cb)return ca-cb;a++;b++;n--;}if(!n)return 0;return tolower((unsigned char)*a)-tolower((unsigned char)*b);}
static int find_env(const char *name,size_t len){int i;if(!_environ)return -1;for(i=0;_environ[i];i++)if(!strncmp(_environ[i],name,len)&&_environ[i][len]=='=')return i;return -1;}
int setenv(const char *name,const char *value,int overwrite){size_t nlen,vlen;int idx,count,i;char **ne,*entry;if(!name||!*name||strchr(name,'=')){errno=EINVAL;return -1;}nlen=strlen(name);idx=find_env(name,nlen);if(idx>=0&&!overwrite)return 0;vlen=strlen(value?value:"");entry=(char*)malloc(nlen+1+vlen+1);if(!entry)return -1;memcpy(entry,name,nlen);entry[nlen]='=';if(vlen)memcpy(entry+nlen+1,value,vlen);entry[nlen+1+vlen]=0;if(idx>=0){free(_environ[idx]);_environ[idx]=entry;return 0;}count=0;if(_environ)while(_environ[count])count++;ne=(char**)malloc((count+2)*sizeof(char*));if(!ne){free(entry);return -1;}if(count)memcpy(ne,_environ,count*sizeof(char*));ne[count]=entry;ne[count+1]=0;if(_environ)free(_environ);_environ=ne;return 0;}
int unsetenv(const char *name){size_t nlen;int idx,i;if(!name||!*name){errno=EINVAL;return -1;}nlen=strlen(name);idx=find_env(name,nlen);if(idx<0)return 0;free(_environ[idx]);for(i=idx;_environ[i];i++)_environ[i]=_environ[i+1];return 0;}
struct outbuf{char *buf;size_t n,pos;};
static void ob_putc(struct outbuf *o,char c){if(o->buf&&o->pos+1<o->n)o->buf[o->pos]=c;o->pos++;}
static void ob_pad(struct outbuf *o,char c,int n){while(n-->0)ob_putc(o,c);}
int vsnprintf(char *buf,size_t n,const char *fmt,va_list ap){struct outbuf o;o.buf=buf;o.n=n;o.pos=0;while(*fmt){const char *st;int left,zero=0,plus=0,space=0,alt=0,width=0,prec=-1,lng=0;char tmp[80];if(*fmt!='%'){ob_putc(&o,*fmt++);continue;}fmt++;for(;;){if(*fmt=='-')fmt++;else if(*fmt=='0'){zero=1;fmt++;}else if(*fmt=='+'){plus=1;fmt++;}else if(*fmt==' '){space=1;fmt++;}else if(*fmt=='#'){alt=1;fmt++;}else break;}if(*fmt=='*'){width=va_arg(ap,int);fmt++;}else while(*fmt>='0'&&*fmt<='9'){width=width*10+(*fmt-'0');fmt++;}if(*fmt=='.'){fmt++;prec=0;while(*fmt>='0'&&*fmt<='9'){prec=prec*10+(*fmt-'0');fmt++;}}if(*fmt=='h')fmt++;else if(*fmt=='l'){lng=1;fmt++;if(*fmt=='l'){lng=2;fmt++;}}st=fmt++;switch(*st){case 'd':case 'i':{long long v=lng==2?va_arg(ap,long long):(lng?va_arg(ap,long):va_arg(ap,int));unsigned long long u;int neg=0,len=0,i;if(v<0){neg=1;u=(unsigned long long)(-v);}else u=(unsigned long long)v;if(!u)tmp[len++]='0';while(u){tmp[len++]='0'+(int)(u%10);u/=10;}if(prec>=0)zero=0;left=width-len-(neg||plus||space?1:0);if(prec>len)left-=(prec-len);if(!zero)ob_pad(&o,' ',left);if(neg)ob_putc(&o,'-');else if(plus)ob_putc(&o,'+');else if(space)ob_putc(&o,' ');if(zero)ob_pad(&o,'0',left);if(prec>len)ob_pad(&o,'0',prec-len);for(i=len-1;i>=0;i--)ob_putc(&o,tmp[i]);break;}case 'u':case 'o':case 'x':case 'X':{unsigned long long u=lng==2?va_arg(ap,unsigned long long):(lng?va_arg(ap,unsigned long):va_arg(ap,unsigned int));unsigned base=(*st=='o')?8:((*st=='x'||*st=='X')?16:10);const char *digs=(*st=='X')?"0123456789ABCDEF":"0123456789abcdef";int len=0,i;if(!u)tmp[len++]='0';while(u){tmp[len++]=digs[u%base];u/=base;}if(prec>=0)zero=0;left=width-len;if(prec>len)left-=(prec-len);if(!zero)ob_pad(&o,' ',left);if(zero)ob_pad(&o,'0',left);if(prec>len)ob_pad(&o,'0',prec-len);for(i=len-1;i>=0;i--)ob_putc(&o,tmp[i]);break;}case 's':{char *s=va_arg(ap,char*);int len,left;if(!s)s="(null)";len=(int)strlen(s);if(prec>=0&&prec<len)len=prec;left=width-len;if(left>0)ob_pad(&o,' ',left);while(len--)ob_putc(&o,*s++);break;}case 'c':{int left=width-1;if(left>0)ob_pad(&o,' ',left);ob_putc(&o,(char)va_arg(ap,int));break;}case 'p':{unsigned long v=(unsigned long)va_arg(ap,void*);char t[24];int i,len=0;if(!v){ob_putc(&o,'0');break;}t[len++]='0';t[len++]='x';while(v){t[len++]="0123456789abcdef"[v&15];v>>=4;}for(i=len-1;i>=0;i--)ob_putc(&o,t[i]);break;}case '%':ob_putc(&o,'%');break;default:break;}}if(o.buf&&o.n){if(o.pos<o.n)o.buf[o.pos]=0;else o.buf[o.n-1]=0;}return (int)o.pos;}
int snprintf(char *buf,size_t n,const char *fmt,...){va_list ap;int r;va_start(ap,fmt);r=vsnprintf(buf,n,fmt,ap);va_end(ap);return r;}
int fnmatch(const char *pattern,const char *string,int flags){const char *p=pattern,*s=string;while(*p){if(*p=='*'){while(*p=='*')p++;if(!*p)return 0;while(*s){if(!fnmatch(p,s,flags))return 0;if((flags&1)&&*s=='/')break;s++;}return fnmatch(p,s,flags)?1:0;}else if(*p=='?'){if(!*s)return 1;if((flags&1)&&*s=='/')return 1;p++;s++;}else if(*p=='['){int neg=0,mat=0;const char *q=p+1;if(*q=='!'||*q=='^'){neg=1;q++;}if(!*s)return 1;while(*q&&*q!=']'){if(q[1]=='-'&&q[2]&&q[2]!=']'){if((unsigned char)*s>=(unsigned char)q[0]&&(unsigned char)*s<=(unsigned char)q[2])mat=1;q+=3;}else{if(*s==*q)mat=1;q++;}}if(!*q)return 1;if(mat==neg)return 1;p=q+1;s++;}else{if(*p!=*s)return 1;p++;s++;}}return *s?1:0;}
int mkstemp(char *tmpl){static int counter=0;size_t len=strlen(tmpl);int tries;if(len<6||strcmp(tmpl+len-6,"XXXXXX")!=0){errno=EINVAL;return -1;}for(tries=0;tries<1000;tries++){unsigned long v=(unsigned long)getpid()*131+(unsigned long)counter++;int i;char *p=tmpl+len-6;for(i=0;i<6;i++){p[i]="abcdefghijklmnopqrstuvwxyz0123456789"[v%36];v/=36;}if((i=open(tmpl,O_RDWR|O_CREAT|O_EXCL,0600))>=0)return i;}return -1;}
struct utsname;
extern int nuname(struct utsname *);
int uname(struct utsname *u){return nuname(u);}
EOF
cd /work/compat
/opt/bin/gcc -O -fPIC -c compat.c -o compat.o
/opt/bin/gcc -shared -Wl,-soname,libcompat.so -o /usr/lib/libcompat.so compat.o
cp /work/compat/compat.c /tmp/compat.c
cp /usr/include/string.h /usr/include/stdlib.h /usr/include/unistd.h /tmp/ 2>/dev/null || true

# --- GNU binutils 2.9.1 (gas/ld/ar/nm) ---
cat > /opt/bin/ranlib <<'EOF'
#!/bin/sh
exit 0
EOF
chmod 755 /opt/bin/ranlib
mkdir -p /work/build-binutils
cd /work/build-binutils
CC=/opt/bin/gcc /work/src/binutils-2.9.1/configure --host=i386-univel-sysv4.2 --target=i386-univel-sysv4.2 --prefix=/opt/gcc295 --disable-nls --disable-shared > /work/conf-binutils.log 2>&1
for d in libiberty bfd gas ld binutils; do
    cd /work/build-binutils/$d
    /opt/bin/gmake CFLAGS="-O -Denviron=_environ" > /work/mk-bu-$d.log 2>&1
done
cp /work/build-binutils/gas/as-new /opt/gcc295/bin/as
cp /work/build-binutils/ld/ld-new /opt/gcc295/bin/ld
cp /work/build-binutils/binutils/ar /opt/gcc295/bin/ar
cp /work/build-binutils/binutils/ranlib /opt/gcc295/bin/ranlib
cp /work/build-binutils/binutils/nm-new /opt/gcc295/bin/nm 2>/dev/null || true
# Note: binutils is built with the already-installed bootstrap g++ 2.5.8 in
# the recorded run, or with g++ 2.95.3 when folding this into a later stage.

# --- GCC 2.95.3 bootstrap with gcc 2.5.8 ---
mkdir -p /work/build-gcc
cd /work/build-gcc
/work/src/gcc-2.95.3/configure --enable-languages=c,c++ --prefix=/opt/gcc295 \
  --with-as=/usr/ccs/bin/as --with-ld=/usr/ccs/bin/ld --disable-threads --disable-shared > /work/conf-gcc.log 2>&1
cd /work/build-gcc/libiberty && /opt/bin/gmake >> /work/mk-liberty.log 2>&1
cd /work/build-gcc/gcc && /opt/bin/gmake CFLAGS="-O -Denviron=_environ" MAKEINFO=true >> /work/mk-gcc.log 2>&1
/opt/bin/gmake CFLAGS="-O -Denviron=_environ" MAKEINFO=true install >> /work/inst-gcc.log 2>&1 || true
cp /work/build-gcc/gcc/xgcc /opt/gcc295/bin/gcc
chmod 755 /opt/gcc295/bin/gcc
# Rebuild with GNU as/ld for C++ (GCC 2.95 emits constructs USL as crashes on).
mkdir -p /work/build-gnu
cd /work/build-gnu
PATH=/opt/gcc295/bin:$PATH /work/src/gcc-2.95.3/configure --enable-languages=c,c++ --prefix=/opt/gcc295 \
  --with-gnu-as --with-as=/opt/gcc295/bin/as --with-gnu-ld --with-ld=/opt/gcc295/bin/ld \
  --disable-threads --disable-shared > /work/conf-gnu.log 2>&1
cd /work/build-gnu/libiberty && /opt/bin/gmake CFLAGS="-O -Denviron=_environ" >> /work/mk-gnu-libiberty.log 2>&1
cd /work/build-gnu/gcc && /opt/bin/gmake CFLAGS="-O -Denviron=_environ" MAKEINFO=true >> /work/mk-gnu-gcc.log 2>&1
cd /work/build-gnu/gcc && /opt/bin/gmake CFLAGS="-O -Denviron=_environ" MAKEINFO=true install >> /work/inst-gnu.log 2>&1 || true
cp /work/build-gnu/gcc/xgcc /opt/gcc295/bin/gcc
chmod 755 /opt/gcc295/bin/gcc
cat > /opt/bin/ranlib <<'EOF'
#!/bin/sh
exit 0
EOF
chmod 755 /opt/bin/ranlib
# The make install above does not install libstdc++; do libio + libstdc++ now.
export PATH=/opt/gcc295/bin:$PATH
for D in libio libstdc++; do
  mkdir -p /work/build-gnu/i386-univel-sysv4.2/$D
  cd /work/build-gnu/i386-univel-sysv4.2/$D
  CONFIG_SITE=no-such-file /work/src/gcc-2.95.3/configure --srcdir=/work/src/gcc-2.95.3/$D \
    --with-target-subdir=i386-univel-sysv4.2 --host=i386-univel-sysv4.2 --target=i386-univel-sysv4.2 \
    --prefix=/opt/gcc295 > /work/conf-$D.log 2>&1
  /opt/bin/gmake > /work/make-$D.log 2>&1
  /opt/bin/gmake install > /work/inst-$D.log 2>&1
done
mkdir -p /work/build-gnu/i386-univel-sysv4.2/libiberty
cp /work/build-gnu/libiberty/*.o /work/build-gnu/i386-univel-sysv4.2/libiberty/
cp /work/build-gnu/libiberty/libiberty.a /work/build-gnu/i386-univel-sysv4.2/libiberty/
cd /work/build-gnu/i386-univel-sysv4.2/libstdc++
/opt/bin/gmake CXXFLAGS="-O -fno-implicit-templates" >> /work/make-libstdcxx.log 2>&1 || true
/opt/bin/gmake CXXFLAGS="-O -fno-implicit-templates" install >> /work/inst-libstdcxx.log 2>&1 || true

# Apply fixincluded header shims (created by the GCC install).
FIXINC=/opt/gcc295/lib/gcc-lib/i386-univel-sysv4.2/2.95.3/include
if [ -d $FIXINC ]; then
  cat >> $FIXINC/sys/stat.h <<'EOF'
#ifndef S_ISLNK
#define S_ISLNK(m) (((m) & S_IFMT) == S_IFLNK)
#endif
#ifndef S_ISSOCK
#define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)
#endif
EOF
  cp /usr/include/string.h $FIXINC/string.h
  cp /usr/include/stdlib.h $FIXINC/stdlib.h
  cp /usr/include/unistd.h $FIXINC/unistd.h
  [ -f $FIXINC/sys/signal.h ] && cp /usr/include/sys/signal.h $FIXINC/sys/signal.h
  [ -f $FIXINC/signal.h ] && cp /usr/include/signal.h $FIXINC/signal.h
fi

# --- Xpm 3.0c (built against the guest X11R5 headers) ---
cd /work/src/xpm
/opt/gcc295/bin/gcc -O -DZPIPE -I. -I/usr/X/include -c data.c create.c visual.c misc.c rgb.c scan.c parse.c XpmWrFFrP.c XpmRdFToP.c XpmCrPFData.c XpmCrDataFP.c XpmWrFFrI.c XpmRdFToI.c XpmCrIFData.c XpmCrDataFI.c
/usr/ccs/bin/ar rc libXpm.a *.o
/opt/gcc295/bin/gcc -shared -Wl,-soname,libXpm.so.4 -o libXpm.so.4.0 data.o create.o visual.o misc.o rgb.o scan.o parse.o XpmWrFFrP.o XpmRdFToP.o XpmCrPFData.o XpmCrDataFP.o XpmWrFFrI.o XpmRdFToI.o XpmCrIFData.o XpmCrDataFI.o -L/usr/X/lib -lX11
cp libXpm.so.4.0 /usr/X/lib/
ln -sf libXpm.so.4.0 /usr/X/lib/libXpm.so.4
ln -sf libXpm.so.4.0 /usr/X/lib/libXpm.so
cp libXpm.a /usr/X/lib/

# --- C++ linkage random/srandom shim (kdelibs config.h declares these C++) ---
cat > /work/compat/kshim.cpp <<'EOF'
#include <stdlib.h>
long int random(void) { return lrand48(); }
void srandom(unsigned int seed) { srand48((long)seed); }
EOF
cd /work/compat
SPECS=/opt/gcc295/lib/gcc-lib/i386-univel-sysv4.2/2.95.3/specs
cp $SPECS $SPECS.orig
/opt/gcc295/bin/g++ -fPIC -c kshim.cpp -o kshim.o
/opt/gcc295/bin/g++ -shared -Wl,-soname,libkshim.so -o /usr/lib/libkshim.so kshim.o
sed 's|%{!shared:%{!symbolic:-lc}}|-lcompat -lkshim %{!shared:%{!symbolic:-lc}}|' $SPECS.orig > $SPECS
set +x
echo "Stage 3 toolchain bootstrap complete: /opt/gcc295/bin/g++ 2.95.3, libXpm, compat/kshim"
