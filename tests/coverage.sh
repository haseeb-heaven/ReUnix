#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Host-side LLVM source-based coverage measurement.
#
# Usage: sh tests/coverage.sh [--build-dir DIR] [--out-dir DIR] [--no-build]
#
# Configures a dedicated coverage build (-DREUNIX_ENABLE_COVERAGE=ON, which
# adds -fprofile-instr-generate -fcoverage-mapping), builds every host tool and
# test, runs the CTest suite with LLVM_PROFILE_FILE, merges the profiles, and
# emits:
#   tests/reports/coverage-<sha>.txt   per-file table, uncovered functions, limits
#   tests/reports/coverage-<sha>.json  machine-readable totals and per-file data
#
# Honest scope: this measures host-side C code that executes on the host
# (tests, tools, ude host adapter, monitor backends, auth, host models). Kernel-
# only paths and historical Unix sources run inside QEMU and are not captured
# here; tests/ and vendor/ are excluded from the product-code headline but are
# still shown in the full table.

set -u

ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
BUILD_DIR="${ROOT}/build-cov"
OUT_DIR="${ROOT}/tests/reports"
NO_BUILD=0

while [ "$#" -gt 0 ]; do
    case "$1" in
        --build-dir)
            shift; [ "$#" -gt 0 ] || { echo "coverage: --build-dir needs a value" >&2; exit 2; }
            BUILD_DIR="$1" ;;
        --out-dir)
            shift; [ "$#" -gt 0 ] || { echo "coverage: --out-dir needs a value" >&2; exit 2; }
            OUT_DIR="$1" ;;
        --no-build) NO_BUILD=1 ;;
        -h|--help) sed -n '2,18p' "$0"; exit 0 ;;
        *) echo "coverage: unknown argument: $1" >&2; exit 2 ;;
    esac
    shift
done

mkdir -p "${OUT_DIR}"
SHA="$(git -C "${ROOT}" rev-parse HEAD 2>/dev/null || echo unknown)"
BRANCH="$(git -C "${ROOT}" rev-parse --abbrev-ref HEAD 2>/dev/null || echo unknown)"
TXT="${OUT_DIR}/coverage-${SHA}.txt"
JSON="${OUT_DIR}/coverage-${SHA}.json"
CTEST_LOG="${OUT_DIR}/coverage-${SHA}-ctest.log"

if [ "${NO_BUILD}" -eq 0 ]; then
    if ! cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Debug \
            -DREUNIX_ENABLE_COVERAGE=ON >"${OUT_DIR}/coverage-configure.log" 2>&1; then
        echo "coverage: configure failed (see ${OUT_DIR}/coverage-configure.log)" >&2
        exit 1
    fi
    if ! cmake --build "${BUILD_DIR}" --parallel >"${OUT_DIR}/coverage-build.log" 2>&1; then
        echo "coverage: build failed (see ${OUT_DIR}/coverage-build.log)" >&2
        exit 1
    fi
fi

LLVM_COV=""
LLVM_PROFDATA=""
if [ -r "${BUILD_DIR}/coverage-tools.txt" ]; then
    LLVM_COV="$(sed -n '1p' "${BUILD_DIR}/coverage-tools.txt")"
    LLVM_PROFDATA="$(sed -n '2p' "${BUILD_DIR}/coverage-tools.txt")"
fi
if [ -z "${LLVM_COV}" ] || [ ! -x "${LLVM_COV}" ]; then
    if command -v xcrun >/dev/null 2>&1 && xcrun --find llvm-cov >/dev/null 2>&1; then
        LLVM_COV="$(xcrun --find llvm-cov)"
    else
        LLVM_COV="$(command -v llvm-cov || true)"
    fi
fi
if [ -z "${LLVM_PROFDATA}" ] || [ ! -x "${LLVM_PROFDATA}" ]; then
    if command -v xcrun >/dev/null 2>&1 && xcrun --find llvm-profdata >/dev/null 2>&1; then
        LLVM_PROFDATA="$(xcrun --find llvm-profdata)"
    else
        LLVM_PROFDATA="$(command -v llvm-profdata || true)"
    fi
fi
if [ -z "${LLVM_COV}" ] || [ -z "${LLVM_PROFDATA}" ]; then
    echo "coverage: llvm-cov and llvm-profdata are required" >&2
    exit 1
fi

PROF_DIR="${BUILD_DIR}/coverage"
rm -rf "${PROF_DIR}"
mkdir -p "${PROF_DIR}"

LLVM_PROFILE_FILE="${PROF_DIR}/%p-%m.profraw" \
    ctest --test-dir "${BUILD_DIR}" --output-on-failure >"${CTEST_LOG}" 2>&1
CTEST_RC=$?

PROFDATA="${PROF_DIR}/coverage.profdata"
if ! "${LLVM_PROFDATA}" merge -sparse "${PROF_DIR}" -o "${PROFDATA}" >/dev/null 2>&1; then
    echo "coverage: failed to merge raw profiles in ${PROF_DIR}" >&2
    exit 1
fi

set --
for bin in $(find "${BUILD_DIR}" -type f -perm -u+x \
        -not -path '*/CMakeFiles/*' -not -path '*/coverage/*' | sort); do
    set -- "$@" -object "${bin}"
done
if [ "$#" -eq 0 ]; then
    echo "coverage: no instrumented binaries found in ${BUILD_DIR}" >&2
    exit 1
fi

FULL_TABLE="${PROF_DIR}/full.txt"
PRODUCT_TABLE="${PROF_DIR}/product.txt"
"${LLVM_COV}" report -instr-profile="${PROFDATA}" "$@" >"${FULL_TABLE}" 2>"${PROF_DIR}/report.err"
"${LLVM_COV}" report --ignore-filename-regex='(^|/)(tests|vendor)/' \
    -instr-profile="${PROFDATA}" "$@" >"${PRODUCT_TABLE}" 2>>"${PROF_DIR}/report.err"

totals() {
    awk '/^TOTAL/ { printf "%s %s %s %s", $4, $7, $10, $13; exit }' "$1"
}
full_totals="$(totals "${FULL_TABLE}")"
product_totals="$(totals "${PRODUCT_TABLE}")"
set -- ${full_totals}
FULL_REG="${1:-n/a}"; FULL_FUNC="${2:-n/a}"; FULL_LINE="${3:-n/a}"; FULL_BR="${4:-n/a}"
set -- ${product_totals}
PROD_REG="${1:-n/a}"; PROD_FUNC="${2:-n/a}"; PROD_LINE="${3:-n/a}"; PROD_BR="${4:-n/a}"

# Per-function coverage per binary, aggregated to a project-wide uncovered list.
RAW_FUNCS="${PROF_DIR}/functions.raw"
: > "${RAW_FUNCS}"
for bin in $(find "${BUILD_DIR}" -type f -perm -u+x \
        -not -path '*/CMakeFiles/*' -not -path '*/coverage/*' | sort); do
    "${LLVM_COV}" report -instr-profile="${PROFDATA}" \
        --ignore-filename-regex='(^|/)(tests|vendor)/' "${bin}" 2>/dev/null |
        awk 'NF >= 13 && $1 != "TOTAL" && $1 != "Filename" && $13 != "-" {print $1}' \
        > "${PROF_DIR}/bin-srcs.txt"
    [ -s "${PROF_DIR}/bin-srcs.txt" ] || continue
    set -- -sources
    while IFS= read -r s; do
        set -- "$@" "${ROOT}/${s}"
    done < "${PROF_DIR}/bin-srcs.txt"
    "${LLVM_COV}" report "${bin}" "$@" -show-functions \
        -instr-profile="${PROFDATA}" 2>/dev/null |
        awk '
            /^File / {
                file = substr($0, 7, length($0) - 8)
                sub(/^.*\/reunix\//, "", file)
                next
            }
            /^Name / || /^---/ || /^TOTAL/ || NF < 10 { next }
            { print file "|" $1 "|" $7 }
        ' >> "${RAW_FUNCS}"
done

sort -u "${RAW_FUNCS}" | awk -F'|' '
    {
        pct = $3
        sub(/%$/, "", pct)
        k = $1 SUBSEP $2
        if (!(k in seen) || pct + 0 > best[k]) best[k] = pct + 0
        seen[k] = 1
        key[k] = $1 "|" $2
    }
    END {
        for (k in key) {
            total++
            if (best[k] + 0 <= 0) uncovered++
        }
        printf "%d %d\n", total, uncovered
    }
' > "${PROF_DIR}/func-counts.txt"
read -r TOTAL_FUNCS UNCOVERED_FUNCS < "${PROF_DIR}/func-counts.txt"
[ -n "${TOTAL_FUNCS:-}" ] || TOTAL_FUNCS=0
[ -n "${UNCOVERED_FUNCS:-}" ] || UNCOVERED_FUNCS=0

sort -u "${RAW_FUNCS}" | awk -F'|' '
    {
        pct = $3; sub(/%$/, "", pct)
        if (!($1 SUBSEP $2 in seen) || pct + 0 > best[$1 SUBSEP $2]) best[$1 SUBSEP $2] = pct + 0
        seen[$1 SUBSEP $2] = 1
        key[$1 SUBSEP $2] = $1 "|" $2
    }
    END {
        for (k in key) if (best[k] + 0 <= 0) print key[k]
    }
' | sort > "${PROF_DIR}/uncovered.txt"

QEMU_VER="$(qemu-system-i386 --version 2>/dev/null | head -1 || echo 'not installed')"

{
    echo "ReUnix host coverage report"
    echo "commit sha:      ${SHA}"
    echo "branch:          ${BRANCH}"
    echo "generated:       $(date -u '+%Y-%m-%dT%H:%M:%SZ')"
    echo "toolchain:       $(${LLVM_COV} --version 2>/dev/null | head -1 || echo llvm-cov)"
    echo "coverage tools:  ${LLVM_COV}, ${LLVM_PROFDATA}"
    echo "qemu version:    ${QEMU_VER}"
    echo "build dir:       ${BUILD_DIR}"
    echo "test command:    LLVM_PROFILE_FILE=<dir>/%p-%m.profraw ctest --test-dir ${BUILD_DIR} --output-on-failure"
    echo "ctest exit code: ${CTEST_RC} (log: ${CTEST_LOG})"
    echo "coverage target: 100% line/branch for host-testable modules"
    echo
    echo "== product-code headline (tests/ and vendor/ excluded) =="
    echo "regions: ${PROD_REG}   functions: ${PROD_FUNC}   lines: ${PROD_LINE}   branches: ${PROD_BR}"
    echo
    echo "== all instrumented host code (includes test sources) =="
    echo "regions: ${FULL_REG}   functions: ${FULL_FUNC}   lines: ${FULL_LINE}   branches: ${FULL_BR}"
    echo
    echo "== function status (product code, all binaries merged) =="
    echo "functions tracked: ${TOTAL_FUNCS}; uncovered (0% lines in every binary): ${UNCOVERED_FUNCS}"
    echo
    echo "== per-file coverage (product code) =="
    cat "${PRODUCT_TABLE}"
    echo
    echo "== uncovered functions (product code) =="
    cat "${PROF_DIR}/uncovered.txt"
    echo
    echo "== full table (including tests/) =="
    cat "${FULL_TABLE}"
    echo
    cat <<'EOF'
== not measured by host coverage (documented, not gamed) ==
- Kernel and guest-only code: os/kernel/, os/user/ guest binaries, user/commands
  guest paths, gui/ude guest framebuffer path, and the V7 historical sources
  (kernel/, userland/, utils/, shell/) execute inside QEMU and are not
  instrumented by this host profile. Kernel behavior is covered by the QEMU
  matrix in tests/suites.manifest.
- Historical and third-party code under vendor/ (including third_party/).
- Test sources under tests/ are included in the "all instrumented host code"
  table but excluded from the product-code headline.
- Platform/conditional branches that cannot run on this host (for example
  non-Apple backends in system-monitor and host-adapter ioctls) remain
  uncovered unless a host path exercises them.
EOF
} > "${TXT}"

GEN_TIME="$(date -u '+%Y-%m-%dT%H:%M:%SZ')"
awk -v sha="${SHA}" -v branch="${BRANCH}" -v gen="${GEN_TIME}" -v full_tot="${FULL_REG}|${FULL_FUNC}|${FULL_LINE}|${FULL_BR}" \
    -v prod_tot="${PROD_REG}|${PROD_FUNC}|${PROD_LINE}|${PROD_BR}" \
    -v uncovered="${UNCOVERED_FUNCS}" '
    BEGIN {
        n = split(full_tot, f, "|"); split(prod_tot, p, "|")
        printf "{\n  \"commit\": \"%s\",\n  \"branch\": \"%s\",\n", sha, branch
        printf "  \"generated_at\": \"%s\",\n", gen
        printf "  \"totals\": {\n"
        printf "    \"product\": {\"regions_percent\": \"%s\", \"functions_percent\": \"%s\", \"lines_percent\": \"%s\", \"branches_percent\": \"%s\"},\n", p[1], p[2], p[3], p[4]
        printf "    \"all_host_code\": {\"regions_percent\": \"%s\", \"functions_percent\": \"%s\", \"lines_percent\": \"%s\", \"branches_percent\": \"%s\"}\n", f[1], f[2], f[3], f[4]
        printf "  },\n  \"uncovered_functions\": %d,\n  \"files\": [\n", uncovered + 0
        first = 1
    }
    /^Filename / || /^---/ || /^TOTAL/ || /^Files which/ || NF < 13 || $13 == "-" { next }
    {
        pct = $13; sub(/%$/, "", pct)
        fpct = $7; sub(/%$/, "", fpct)
        lpct = $10; sub(/%$/, "", lpct)
        if (!first) print ","
        first = 0
        printf "    {\"file\": \"%s\", \"regions_percent\": %s, \"functions_percent\": %s, \"lines_percent\": %s, \"branches_percent\": %s}", $1, $4 + 0, fpct + 0, lpct + 0, pct + 0
    }
    END { printf "\n  ]\n}\n" }
' "${PRODUCT_TABLE}" > "${JSON}"

echo "== coverage summary =="
echo "product code: regions ${PROD_REG}, functions ${PROD_FUNC}, lines ${PROD_LINE}, branches ${PROD_BR}"
echo "all host code: regions ${FULL_REG}, functions ${FULL_FUNC}, lines ${FULL_LINE}, branches ${FULL_BR}"
echo "uncovered functions: ${UNCOVERED_FUNCS} of ${TOTAL_FUNCS} tracked (see ${TXT})"
echo "report: ${TXT}"
echo "json:   ${JSON}"
[ "${CTEST_RC}" -eq 0 ]
