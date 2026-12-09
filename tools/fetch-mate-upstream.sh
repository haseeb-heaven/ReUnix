#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Fetch and strictly verify pinned official upstream MATE Desktop repositories
# listed in vendor/mate/UPSTREAM_MANIFEST.md.
set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
MANIFEST="${ROOT_DIR}/vendor/mate/UPSTREAM_MANIFEST.md"
DEST_DIR="${ROOT_DIR}/reunix-materials/third_party/mate"
OLD_DIR="${ROOT_DIR}/reunix-materials/third_party"

VERIFY_ONLY=0
if [ "${1:-}" = "--verify" ]; then
    VERIFY_ONLY=1
elif [ -n "${1:-}" ]; then
    echo "usage: $0 [--verify]" >&2
    exit 2
fi

if [ ! -f "${MANIFEST}" ]; then
    echo "error: missing upstream manifest ${MANIFEST}" >&2
    exit 1
fi

mkdir -p "${DEST_DIR}"

count=0
failed=0

while IFS= read -r line; do
    case "${line}" in
        "| \`mate-"*"|"*|"| \`marco\` "*|"| \`caja\` "*|"| \`pluma\` "*|"| \`eom\` "*|"| \`atril\` "*|"| \`engrampa\` "*|"| \`mozo\` "*)
            ;;
        *)
            continue
            ;;
    esac

    repo=$(printf '%s\n' "${line}" | awk -F'|' '{print $2}' | tr -d ' `')
    expected_sha=$(printf '%s\n' "${line}" | awk -F'|' '{print $3}' | tr -d ' `')

    if [ -z "${repo}" ] || [ -z "${expected_sha}" ]; then
        continue
    fi

    target="${DEST_DIR}/${repo}"
    if [ "${VERIFY_ONLY}" -eq 0 ]; then
        if [ ! -d "${target}/.git" ] && [ -d "${OLD_DIR}/${repo}/.git" ]; then
            mv "${OLD_DIR}/${repo}" "${target}"
        fi
        if [ ! -d "${target}/.git" ]; then
            git clone --depth 1 --quiet "https://github.com/mate-desktop/${repo}.git" "${target}"
        fi
        actual_sha=$(git -C "${target}" rev-parse HEAD)
        if [ "${actual_sha}" != "${expected_sha}" ]; then
            git -C "${target}" fetch --depth 1 --quiet origin "${expected_sha}"
            git -C "${target}" checkout --quiet --detach "${expected_sha}"
        fi
    fi

    if [ ! -d "${target}/.git" ]; then
        echo "FAIL ${repo}: missing repository at ${target}" >&2
        failed=$((failed + 1))
        continue
    fi

    actual_sha=$(git -C "${target}" rev-parse HEAD)
    if [ "${actual_sha}" != "${expected_sha}" ]; then
        echo "FAIL ${repo}: expected ${expected_sha}, got ${actual_sha}" >&2
        failed=$((failed + 1))
        continue
    fi

    licenses=""
    for lf in COPYING COPYING.LIB COPYING.GPL COPYING.LGPL LICENSE; do
        if [ -f "${target}/${lf}" ]; then
            if [ -n "${licenses}" ]; then
                licenses="${licenses},${lf}"
            else
                licenses="${lf}"
            fi
        fi
    done
    if [ -z "${licenses}" ]; then
        licenses="none"
    fi

    printf "OK   %-22s %s %s\n" "${repo}" "${actual_sha}" "${licenses}"
    count=$((count + 1))
done < "${MANIFEST}"

if [ "${failed}" -ne 0 ] || [ "${count}" -ne 18 ]; then
    echo "error: upstream MATE verification failed (verified=${count}/18, failed=${failed})" >&2
    exit 1
fi

echo "Verified all ${count} pinned upstream MATE repositories."
