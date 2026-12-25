#!/usr/bin/env bash
# ReUnix project code; not part of original AT&T Unix.
# End-to-end check that the ORIGINAL AT&T System V (UnixWare 1.0 / SVR4.2)
# tools work inside the QEMU guest: ed, vi/ex, sed, awk, sh, tar, cpio,
# compress/uncompress.
#
# Boots a fresh qcow2 overlay of the out-of-tree Stage 4 UnixWare 1.0 image
# (override with REUNIX_SYSV_E2E_TOOLS_IMAGE) on private ports, logs in as root
# over telnet and runs each real tool on a real file in /work/att-e2e.
#
# Exit: 0 PASS, 1 FAIL, 2 BLOCKED (out-of-tree media missing).
# Env:  REUNIX_SYSV_E2E_TOOLS_IMAGE, E2E_TOOLS_MON_PORT (4505),
#       E2E_TOOLS_TELNET_PORT (25543), E2E_EVIDENCE_DIR.
set -uo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/e2e-common.sh"

MODE_LABEL="sysv-e2e-att-tools"
IMAGE="${REUNIX_SYSV_E2E_TOOLS_IMAGE:-$E2E_SYSV_WORKDIR/unixware10/unixware10x86-lemu/unixware10.qcow2}"
MON_PORT="${E2E_TOOLS_MON_PORT:-4505}"
TELNET_PORT="${E2E_TOOLS_TELNET_PORT:-25543}"
RAM_MB="${E2E_TOOLS_RAM_MB:-96}"
WORK="$E2E_WORK_ROOT/att-tools"
LOG="$WORK/att-tools-e2e.txt"
QEMU_LOG="$WORK/qemu.log"
EVIDENCE_LOG="$E2E_EVIDENCE_DIR/att-tools-e2e.txt"

e2e_require_media "$IMAGE" "$MODE_LABEL"
e2e_require_free_ports "$MON_PORT" "$TELNET_PORT"

mkdir -p "$WORK" "$E2E_EVIDENCE_DIR"
e2e_log "fresh overlay of $IMAGE"
OVERLAY="$WORK/run-att-tools.qcow2"
e2e_fresh_overlay "$IMAGE" "$OVERLAY"

trap e2e_stop_qemu EXIT
e2e_log "booting UnixWare 1.0 (${RAM_MB} MiB) on mon $MON_PORT telnet $TELNET_PORT"
e2e_start_qemu "$OVERLAY" "$MON_PORT" "$TELNET_PORT" "$RAM_MB" "" "$QEMU_LOG"

e2e_write_py_lib "$WORK/ux_e2e_lib.py"

python3 - "$WORK/ux_e2e_lib.py" "$MON_PORT" "$TELNET_PORT" "$WORK" "$LOG" <<'PY'
import sys
import time

lib, mon, telnet, work, log_path = sys.argv[1:6]
telnet = int(telnet)
exec(open(lib).read())

log = Log(log_path)
c = Checks(log)
g = Guest(telnet)

ok = g.login()
c.check('guest-root-login', ok, 'telnet user/user then su - root')
if not ok:
    c.summary('ATT_TOOLS')
    log.close()
    sys.exit(1)
uo, _ = g.run('uname -a', 20)
c.check('guest-is-unixware-svr4.2', 'UNIX_SV' in uo and '4.2' in uo,
        ' '.join(uo.replace('\r', ' ').split())[:120])

tools_script = r'''rm -rf /work/att-e2e
mkdir -p /work/att-e2e
cd /work/att-e2e
printf 'one\ntwo\nthree\n' > ed.txt
/usr/bin/ed - ed.txt << 'ZEOF'
3a
ED_MARKER_ADDED
.
w
q
ZEOF
echo "ED_RC=$?"
grep ED_MARKER_ADDED ed.txt
grep 'one' ed.txt
printf 'alpha foo\nbeta foo\n' > ex.txt
/usr/bin/ex -s ex.txt << 'ZEOF'
1,$s/foo/bar/
w
q
ZEOF
echo "EX_RC=$?"
grep 'alpha bar' ex.txt
printf 'hello world\n' | /usr/bin/sed 's/world/unix/' > sed.out
echo "SED_RC=$?"
grep 'hello unix' sed.out
printf '3 4\n' | /usr/bin/awk '{print $1+$2}' > awk.out
echo "AWK_RC=$?"
grep '^7$' awk.out
/bin/sh -c 'echo sh_ok' > sh.out
echo "SH_RC=$?"
grep sh_ok sh.out
mkdir -p tar.d
printf 'tar-content\n' > tar.d/f.txt
/usr/sbin/tar -cf tar.out tar.d
echo "TAR_RC=$?"
/usr/sbin/tar -tf tar.out > tar.list
grep 'tar.d/f.txt' tar.list
printf 'cpio-content\n' > cpio.txt
find cpio.txt -print | /usr/bin/cpio -o > cpio.out 2> cpio.err
echo "CPIO_RC=$?"
/usr/bin/cpio -it < cpio.out > cpio.list
grep cpio.txt cpio.list
printf 'compress me now\n' > comp.txt
/usr/bin/compress -f comp.txt
echo "COMPRESS_RC=$?"
/usr/bin/uncompress -c comp.txt.Z > comp.out
echo "UNCOMPRESS_RC=$?"
grep 'compress me now' comp.out
ls -l /usr/bin/ed /usr/bin/vi /usr/bin/sed /usr/bin/awk /bin/sh /usr/sbin/tar /usr/bin/cpio /usr/bin/compress
'''
out, ok = g.sh(tools_script, 120, '/tmp/e2e_att_tools.sh')
log.note(out.replace('\r', ''))

c.check('ed-edits-file', 'ED_RC=0' in out and 'ED_MARKER_ADDED' in out and 'one' in out,
        '/usr/bin/ed appended a line and kept the original')
c.check('ex-vi-edits-file', 'EX_RC=0' in out and 'alpha bar' in out,
        '/usr/bin/ex (vi binary) substituted on disk')
c.check('sed-filters', 'SED_RC=0' in out and 'hello unix' in out, '/usr/bin/sed')
c.check('awk-computes', 'AWK_RC=0' in out and '\n7\n' in out.replace('\r', ''), '/usr/bin/awk')
c.check('sh-runs-script', 'SH_RC=0' in out and 'sh_ok' in out, '/bin/sh')
c.check('tar-archives-lists', 'TAR_RC=0' in out and 'tar.d/f.txt' in out, '/usr/sbin/tar')
c.check('cpio-archives-lists', 'CPIO_RC=0' in out and 'cpio.txt' in out, '/usr/bin/cpio')
c.check('compress-roundtrip',
        'COMPRESS_RC=0' in out and 'UNCOMPRESS_RC=0' in out and 'compress me now' in out,
        '/usr/bin/compress + /usr/bin/uncompress')

g.send("cd /work/att-e2e; printf 'foo line\\n' > vi.txt; TERM=vt100; export TERM; /usr/bin/vi vi.txt\r")
vout, vok = g.read_until(r'foo line', 10)
c.check('vi-opens-in-terminal', vok, '/usr/bin/vi mapped on the telnet pty')
g.send(":1,$s/foo/VIPTY/\r")
time.sleep(1)
g.send(":wq\r")
vout, vok = g.read_until(r'# ', 10)
vfile, _ = g.run('cat /work/att-e2e/vi.txt', 15)
c.check('vi-edits-file-on-disk', 'VIPTY line' in vfile, '/usr/bin/vi wrote the substitution to disk')

ok = c.summary('ATT_TOOLS')
g.close()
log.close()
sys.exit(0 if ok else 1)
PY
RC=$?

if [ -f "$LOG" ]; then
    cp "$LOG" "$EVIDENCE_LOG"
    echo "--- raw guest log ($EVIDENCE_LOG) ---"
    cat "$LOG"
fi
if [ "$RC" -ne 0 ]; then
    echo "ATT_TOOLS_RESULT=FAIL"
    exit 1
fi
echo "ATT_TOOLS_RESULT=PASS"
exit 0
