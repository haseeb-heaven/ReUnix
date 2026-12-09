#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Build official upstream MATE Desktop (https://github.com/mate-desktop) for the
# ReUnix IA-32 AT&T True Unix target sysroot and install U-prefixed .desktop overlays.
set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
MATE_SRC_DIR="${ROOT_DIR}/reunix-materials/third_party/mate"
BRANDING_DIR="${ROOT_DIR}/mate/branding/applications"
SYSROOT="${REUNIX_SYSROOT:-${ROOT_DIR}/build-x86/sysroot}"
PREFIX="${REUNIX_MATE_PREFIX:-/usr}"
DESTDIR="${REUNIX_MATE_DESTDIR:-${SYSROOT}}"
JOBS="${REUNIX_BUILD_JOBS:-4}"

TARGET_MODULE=""
while [ $# -gt 0 ]; do
    case "$1" in
        --sysroot)
            SYSROOT="$2"
            DESTDIR="${REUNIX_MATE_DESTDIR:-${SYSROOT}}"
            shift 2
            ;;
        --module)
            TARGET_MODULE="$2"
            shift 2
            ;;
        *)
            echo "error: unknown option: $1" >&2
            exit 1
            ;;
    esac
done

if [ ! -d "${MATE_SRC_DIR}/mate-desktop" ] || [ ! -d "${MATE_SRC_DIR}/mate-panel" ]; then
    echo "error: upstream MATE repositories not found under ${MATE_SRC_DIR}" >&2
    echo "hint: run ./tools/fetch-mate-upstream.sh first." >&2
    exit 1
fi

if ! command -v pkg-config >/dev/null 2>&1; then
    echo "error: pkg-config is required to inspect target sysroot dependencies." >&2
    exit 1
fi

export PKG_CONFIG_SYSROOT_DIR="${SYSROOT}"
export PKG_CONFIG_LIBDIR="${SYSROOT}/usr/lib/pkgconfig:${SYSROOT}/usr/share/pkgconfig"
unset PKG_CONFIG_PATH

REQUIRED_PKGS="glib-2.0 gio-unix-2.0 gtk+-3.0 x11 dbus-1 cairo pango"
MISSING_PKGS=""

for pkg in ${REQUIRED_PKGS}; do
    if ! pkg-config --exists "${pkg}" >/dev/null 2>&1; then
        MISSING_PKGS="${MISSING_PKGS} ${pkg}"
    fi
done

if [ -n "${MISSING_PKGS}" ]; then
    echo "error: cannot build real upstream MATE for IA-32 sysroot (${SYSROOT})." >&2
    echo "missing target sysroot pkg-config modules:${MISSING_PKGS}" >&2
    echo "see docs/SVR4_MATE_AUDIT.md and vendor/mate/UPSTREAM_MANIFEST.md for the required" >&2
    echo "AT&T SVR4 (ELF32/mmap/AF_UNIX/pthreads) -> X.Org/X11 -> D-Bus -> GLib -> GTK 3 stack." >&2
    exit 2
fi

BUILD_ORDER="
mate-common
mate-desktop
mate-menus
mate-settings-daemon
marco
mate-panel
mate-session-manager
mate-control-center
caja
pluma
mate-terminal
mate-system-monitor
eom
atril
engrampa
mate-calc
mate-utils
mozo
"

for mod in ${TARGET_MODULE:-${BUILD_ORDER}}; do
    src="${MATE_SRC_DIR}/${mod}"
    if [ ! -d "${src}" ]; then
        echo "error: missing upstream MATE module directory: ${src}" >&2
        exit 1
    fi
    echo "==> Building upstream MATE module: ${mod}"
    if [ -f "${src}/meson.build" ] && command -v meson >/dev/null 2>&1; then
        bdir="${ROOT_DIR}/build-mate/${mod}"
        if [ -d "${bdir}" ]; then
            meson setup --wipe "${bdir}" "${src}" --cross-file "${SYSROOT}/trueunix-i386-cross.ini" --prefix="${PREFIX}" --sysconfdir=/etc
        else
            meson setup "${bdir}" "${src}" --cross-file "${SYSROOT}/trueunix-i386-cross.ini" --prefix="${PREFIX}" --sysconfdir=/etc
        fi
        ninja -C "${bdir}" -j "${JOBS}"
        DESTDIR="${DESTDIR}" ninja -C "${bdir}" install
    elif [ -f "${src}/autogen.sh" ]; then
        (
            cd "${src}"
            NOCONFIGURE=1 ./autogen.sh
            ./configure --prefix="${PREFIX}" --sysconfdir=/etc
            make -j "${JOBS}"
            make install DESTDIR="${DESTDIR}"
        )
    else
        echo "error: unsupported build system in ${src}" >&2
        exit 1
    fi
done

install_dir="${DESTDIR}${PREFIX}/share/applications"
mkdir -p "${install_dir}"
cp "${BRANDING_DIR}"/*.desktop "${install_dir}/"
echo "Installed ReUnix U-prefixed MATE .desktop overlays into ${install_dir}"
