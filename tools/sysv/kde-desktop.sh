#!/usr/bin/env bash
# Stage 4 one-command pipeline for the AT&T System V + real KDE 1.1.2 track.
#
#   tools/sysv/kde-desktop.sh
#
# Steps: fetch media -> boot UnixWare 1.0 in QEMU (96 MiB) -> build/verify the
# g++ 2.95.3 toolchain, Qt 1.44 and KDE 1.1.2 in the guest (skipping anything
# already built there) -> start X + kwm/kpanel/kfm/krootwm/kvt/kedit/kcalc ->
# capture the QEMU VGA screendump as PNG -> optionally quit QEMU.
#
# The script is idempotent: a second run on the same guest only boots, verifies
# and re-creates the screenshot.  A pristine guest (tenox LEMU UnixWare 1.0
# qcow2) builds the whole chain and takes roughly 2-4 hours on this Mac; an
# incremental run against a built guest takes about 2-4 minutes, mostly boot
# and login timing.  Set KEEP_QEMU=1 to leave the VM running after the shot.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
TFTP="${UNIXWARE_TFTP_DIR:-$WORKDIR/tftproot}"
MON_PORT="${UNIXWARE_MON_PORT:-4445}"
TELNET_PORT="${UNIXWARE_TELNET_PORT:-25023}"
RAM_MB="${UNIXWARE_RAM:-96}"
EVIDENCE_DIR="${KDE_EVIDENCE_DIR:-$REPO/docs/evidence/sysv-kde-eval}"
OUT_PNG="${KDE_SCREENSHOT_PNG:-$EVIDENCE_DIR/unixware10-kde112-stage4-session.png}"
GL="$WORKDIR/kde-desktop-guest.log"
QEMU_LOG="$WORKDIR/kde-desktop-qemu.log"
GFIFO="$WORKDIR/kde-desktop.fifo"
START_TS=$(date +%s)

log() { printf '[kde-desktop] %s\n' "$*"; }

# ---------------------------------------------------------------- 1. media ---
log "staging media (stage4-fetch.sh)"
"$HERE/stage4-fetch.sh" >/dev/null

# ---------------------------------------------------------------- 2. QEMU ----
qemu_alive() { nc -z 127.0.0.1 "$MON_PORT" >/dev/null 2>&1; }
telnet_alive() { nc -z 127.0.0.1 "$TELNET_PORT" >/dev/null 2>&1; }

STARTED_QEMU=0
if qemu_alive; then
    log "reusing already-running QEMU (monitor port $MON_PORT)"
else
    log "booting UnixWare 1.0 (${RAM_MB} MiB) in QEMU"
    UNIXWARE_RAM="$RAM_MB" UNIXWARE_TFTP_DIR="$TFTP" \
        UNIXWARE_EXTRA_DISK="$WORKDIR/uxw-work.qcow2" \
        "$HERE/run-unixware10.sh" > "$QEMU_LOG" 2>&1 &
    QEMU_PID=$!
    STARTED_QEMU=1
    for _ in $(seq 1 60); do
        if qemu_alive && telnet_alive; then break; fi
        sleep 2
    done
    if ! qemu_alive; then
        log "QEMU monitor did not come up; see $QEMU_LOG" >&2
        exit 1
    fi
    sleep 25
fi

# ---------------------------------------------------- 3. guest shell helpers -
guest_wait() {
    local pat="$1" limit="${2:-60}" i
    for ((i=0; i<limit; i++)); do
        if grep -aq "$pat" "$GL" 2>/dev/null; then return 0; fi
        sleep 1
    done
    log "guest wait timeout: $pat"
    return 1
}

guest_open() {
    rm -f "$GFIFO"; mkfifo "$GFIFO"
    : > "$GL"
    nc 127.0.0.1 "$TELNET_PORT" < "$GFIFO" > "$GL" 2>&1 &
    NC_PID=$!
    exec 3> "$GFIFO"
    sleep 1
    : > "$GL"; printf '\r\n' >&3; guest_wait 'login:' 60
    : > "$GL"; printf 'user\r\n' >&3; guest_wait 'Password:' 60
    : > "$GL"; printf 'user\r\n' >&3; guest_wait 'Display Desktop' 60
    : > "$GL"; printf 'n\r\n' >&3; sleep 2
    : > "$GL"; printf 'su -\r\n' >&3; guest_wait 'Password:' 60
    : > "$GL"; printf 'root\r\n' >&3; guest_wait 'Display Desktop' 60
    : > "$GL"; printf 'n\r\n' >&3; sleep 2
    : > "$GL"; printf '%s\r\n' "printf 'GUEST_%s\n' READY" >&3; guest_wait 'GUEST_READY' 60
}

guest_close() {
    exec 3>&- 2>/dev/null || true
    kill "$NC_PID" 2>/dev/null || true
    rm -f "$GFIFO"
}

guest_trap() { trap 'guest_close' EXIT; }

# ------------------------------------------------------- 4. build / verify ----
guest_open
guest_trap

# install the current guest-side scripts over the TFTP server.  Long single
# lines overflow the UnixWare pty linediscipline, so drive tftp interactively.
SCRIPTS="stage3-guest-toolchain.sh stage3-guest-qt.sh stage3-guest-kde.sh stage4-guest-prep.sh stage4-guest-apps.sh stage4-guest-session.sh stage4-guest-all.sh"
gsend() { printf '%s\r\n' "$1" >&3; }
gsend "mkdir -p /work/src/guest-scripts"
gsend "cd /work/src/guest-scripts"
sleep 1
gsend "tftp 192.168.1.10"
sleep 1
gsend "binary"
for f in $SCRIPTS; do gsend "get $f"; sleep 0.2; done
gsend "quit"
sleep 3
: > "$GL"
gsend "printf 'GUEST_SCRIPTS_%s\\n' OK"
guest_wait 'GUEST_SCRIPTS_OK' 120

run_guest_stage4() {
    : > "$GL"
    printf '%s\r\n' "sh /work/src/guest-scripts/stage4-guest-all.sh && printf 'STAGE4_ALL_%s\\n' OK || printf 'STAGE4_ALL_%s\\n' FAIL" >&3
    local i
    for ((i=0; i<${STAGE4_TIMEOUT:-10800}; i++)); do
        if grep -aqE 'STAGE4_ALL_(OK|FAIL)' "$GL" 2>/dev/null; then break; fi
        sleep 1
    done
    grep -aq 'STAGE4_REBOOT_NEEDED' "$GL" && return 42
    grep -aq 'STAGE4_ALL_OK' "$GL" && return 0
    return 1
}

log "running stage4 guest setup (idempotent; skips already-built parts)"
set +e
run_guest_stage4
RC=$?
set -e
if [ "$RC" -eq 42 ]; then
    log "kernel tune requires a reboot; resetting guest and retrying"
    guest_close
    printf 'system_reset\n' | nc -w 2 127.0.0.1 "$MON_PORT" >/dev/null || true
    sleep 45
    guest_open
    run_guest_stage4 || { log "stage4 guest setup failed"; tail -40 "$GL"; exit 1; }
elif [ "$RC" -ne 0 ]; then
    log "stage4 guest setup failed; tail of log:"
    tail -40 "$GL"
    exit 1
fi

# ---------------------------------------------------------- 5. desktop -------
log "starting KDE 1.1.2 session"
: > "$GL"
printf '%s\r\n' "sh /work/src/guest-scripts/stage4-guest-session.sh; printf 'KDE_SESSION_%s\n' STARTED" >&3
guest_wait 'KDE_SESSION_STARTED' 120
# keep the telnet session (and therefore UnixWare's foreground process group)
# alive while the session renders and the monitor captures the VGA screen.
sleep 25

log "capturing QEMU screendump"
TMPPPM="$WORKDIR/kde-desktop-screen.ppm"
printf 'screendump %s\n' "$TMPPPM" | nc -w 2 127.0.0.1 "$MON_PORT" >/dev/null
if [ ! -s "$TMPPPM" ]; then
    log "screendump was not written" >&2
    exit 1
fi
mkdir -p "$(dirname "$OUT_PNG")"
if command -v sips >/dev/null 2>&1; then
    sips -s format png "$TMPPPM" --out "$OUT_PNG" >/dev/null
elif command -v magick >/dev/null 2>&1; then
    magick "$TMPPPM" "$OUT_PNG"
else
    convert "$TMPPPM" "$OUT_PNG"
fi
log "screenshot: $OUT_PNG"

# ---------------------------------------------------------- 6. cleanup -------
guest_close
trap - EXIT
if [ "${KEEP_QEMU:-0}" != "1" ] && [ "$STARTED_QEMU" = "1" ]; then
    log "stopping QEMU"
    printf 'quit\n' | nc -w 2 127.0.0.1 "$MON_PORT" >/dev/null || true
fi

END_TS=$(date +%s)
log "done in $((END_TS - START_TS))s"
