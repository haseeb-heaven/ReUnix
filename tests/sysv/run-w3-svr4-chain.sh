#!/bin/sh
# ReUnix project code; not part of original AT&T Unix.
# Run the W3 S4 chain probes (upstream zlib, GLib/GObject, GIO cross-built for
# AT&T SVR4.2) in a private UnixWare 1.0 guest and require each marker.
#
# env: REUNIX_SVR4_PROBE_IMAGE (UnixWare 1.0 qcow2 copy), REUNIX_UNIXWARE_KIT,
#      REUNIX_SVR4_WORK (scratch dir), REUNIX_SVR4_TFTP, REUNIX_SVR4_RAM (default 64)
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT="$ROOT/build-x86/svr4"
WORK="${REUNIX_SVR4_WORK:-$OUT/guest}"
TFTP="${REUNIX_SVR4_TFTP:-$OUT/tftp}"
RAM="${REUNIX_SVR4_RAM:-64}"
RC=0

run_one() {
    name="$1"; bin="$2"; marker="$3"
    if [ ! -f "$OUT/$bin" ]; then
        echo "FAIL $name: $OUT/$bin not built (run tools/w3/build-svr4-chain.sh)" >&2
        return 1
    fi
    log="$WORK/$name.log"
    if python3 "$ROOT/tests/sysv/w3-s4-probe.py" --tftp "$TFTP" --work "$WORK/guest" \
            --ram "$RAM" --upload "$OUT/$bin=$bin" \
            --command "/$bin; echo W3_S4_RC=\$?" --expect "$marker" > "$log" 2>&1; then
        grep -E 'REUNIX_|W3_S4_RC' "$log"
        echo "PASS $name"
    else
        echo "FAIL $name" >&2
        tail -5 "$log" >&2
        return 1
    fi
}

mkdir -p "$WORK"
run_one zlib w3zlib REUNIX_W3_ZLIB_OK || RC=1
run_one glib w3glib REUNIX_W3_GLIB_OK || RC=1
run_one gio  w3gio  REUNIX_W3_GIO_OK  || RC=1
exit "$RC"
