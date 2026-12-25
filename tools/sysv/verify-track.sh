#!/bin/sh
# ReUnix project code; not part of original AT&T Unix.
# Static checks for the isolated System V / KDE track tooling and evidence.
set -u

ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
fail=0

for script in "${ROOT}"/tools/sysv/*.sh; do
    [ -f "${script}" ] || continue
    if ! bash -n "${script}" 2>/dev/null; then
        echo "FAIL sysv-track: syntax error in ${script}" >&2
        fail=1
    fi
done

for required in \
    "${ROOT}/docs/SYSV_KDE_TRACK.md" \
    "${ROOT}/docs/evidence/sysv-kde-eval/unixware10-kde112-desktop.png" \
    "${ROOT}/docs/evidence/sysv-kde-eval/unixware10-qt144-widget-test.png" \
    "${ROOT}/docs/evidence/sysv-kde-eval/svr4v21-login.png" \
    "${ROOT}/docs/evidence/sysv-kde-eval/unixware10-stage3-toolchain.txt"; do
    if [ ! -f "${required}" ]; then
        echo "FAIL sysv-track: missing ${required#"${ROOT}"/}" >&2
        fail=1
    fi
done

if ! grep -q 'Stage 3' "${ROOT}/docs/SYSV_KDE_TRACK.md" 2>/dev/null; then
    echo "FAIL sysv-track: docs/SYSV_KDE_TRACK.md has no Stage 3 record" >&2
    fail=1
fi

if [ "${fail}" -ne 0 ]; then
    echo "FAIL sysv-track-tooling"
    exit 1
fi
echo "SYSV_TRACK_TOOLING_OK scripts=$(ls "${ROOT}"/tools/sysv/*.sh | wc -l | tr -d ' ') evidence=5"
exit 0
