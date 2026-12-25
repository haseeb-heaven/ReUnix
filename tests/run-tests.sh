#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Single entry point for the ReUnix test suite.
#
# Usage: sh tests/run-tests.sh [host|qemu|all] [--build-dir DIR] [--no-build]
#
# Status vocabulary: PASS FAIL SKIP UNSUPPORTED BLOCKED NOT_RUN
# Exit status: 0 when no test FAILed (SKIP/BLOCKED/NOT_RUN are not failures),
# non-zero when any test FAILed or the host build failed.

set -u

ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
TIER="host"
BUILD_DIR="${ROOT_DIR}/build"
DO_BUILD=1
CTEST_BIN=ctest
[ -n "${CTEST:-}" ] && CTEST_BIN=$CTEST
MAKE_BIN=make
[ -n "${MAKE:-}" ] && MAKE_BIN=$MAKE

while [ "$#" -gt 0 ]; do
    case "$1" in
        host|qemu|all)
            TIER="$1"
            ;;
        --build-dir)
            shift
            [ "$#" -gt 0 ] || { echo "run-tests: --build-dir needs a value" >&2; exit 2; }
            BUILD_DIR="$2"
            ;;
        --no-build)
            DO_BUILD=0
            ;;
        -h|--help)
            sed -n '2,10p' "$0"
            exit 0
            ;;
        *)
            echo "run-tests: unknown argument: $1" >&2
            exit 2
            ;;
    esac
    shift
done

PASS_COUNT=0
FAIL_COUNT=0
SKIP_COUNT=0
UNSUPPORTED_COUNT=0
BLOCKED_COUNT=0
NOT_RUN_COUNT=0
LOG_DIR="$(mktemp -d)"
trap 'rm -rf "${LOG_DIR}"' EXIT

record() {
    status="$1"
    name="$2"
    detail="$3"
    printf '%-11s %-32s %s\n' "${status}" "${name}" "${detail}"
    case "${status}" in
        PASS) PASS_COUNT=$((PASS_COUNT + 1)) ;;
        FAIL) FAIL_COUNT=$((FAIL_COUNT + 1)) ;;
        SKIP) SKIP_COUNT=$((SKIP_COUNT + 1)) ;;
        UNSUPPORTED) UNSUPPORTED_COUNT=$((UNSUPPORTED_COUNT + 1)) ;;
        BLOCKED) BLOCKED_COUNT=$((BLOCKED_COUNT + 1)) ;;
        NOT_RUN) NOT_RUN_COUNT=$((NOT_RUN_COUNT + 1)) ;;
    esac
}

run_host_tier() {
    echo "== host tier =="
    if [ "${DO_BUILD}" -eq 1 ]; then
        if cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Debug \
                >"${LOG_DIR}/configure.log" 2>&1 &&
           cmake --build "${BUILD_DIR}" --parallel >"${LOG_DIR}/build.log" 2>&1; then
            record PASS "host-build" "${BUILD_DIR}"
        else
            record FAIL "host-build" "see cmake output; last lines:"
            tail -20 "${LOG_DIR}/build.log" 2>/dev/null || \
                tail -20 "${LOG_DIR}/configure.log" 2>/dev/null
            return
        fi
    fi

    if [ -f "${BUILD_DIR}/CTestTestfile.cmake" ] && command -v "${CTEST_BIN}" >/dev/null 2>&1; then
        names="$("${CTEST_BIN}" --test-dir "${BUILD_DIR}" -N 2>/dev/null |
            sed -n 's/^  Test *#[0-9]*: //p')"
        if [ -n "${names}" ]; then
            for name in ${names}; do
                log="${LOG_DIR}/ctest-${name}.log"
                if "${CTEST_BIN}" --test-dir "${BUILD_DIR}" -R "^${name}\$" \
                        --output-on-failure >"${log}" 2>&1; then
                    record PASS "${name}" "ctest"
                else
                    record FAIL "${name}" "ctest; output tail: $(tail -3 "${log}" | tr '\n' ' ')"
                fi
            done
        else
            record NOT_RUN "ctest" "no tests registered in ${BUILD_DIR}"
        fi
    else
        record NOT_RUN "ctest" "${BUILD_DIR} is not configured; rerun without --no-build"
    fi

    if [ "${DO_BUILD}" -eq 1 ] && command -v "${MAKE_BIN}" >/dev/null 2>&1; then
        log="${LOG_DIR}/make-test.log"
        if "${MAKE_BIN}" -C "${ROOT_DIR}" test BUILD_DIR="${ROOT_DIR}/build-make" \
                >"${log}" 2>&1; then
            record PASS "make-test-vendor" "make test"
        else
            record FAIL "make-test-vendor" "make test; output tail: $(tail -3 "${log}" | tr '\n' ' ')"
        fi
    fi

    if [ -x "${ROOT_DIR}/tools/verify-provenance.sh" ]; then
        log="${LOG_DIR}/provenance.log"
        if "${ROOT_DIR}/tools/verify-provenance.sh" >"${log}" 2>&1; then
            record PASS "provenance-verify" "tools/verify-provenance.sh"
        else
            record FAIL "provenance-verify" "tools/verify-provenance.sh; $(grep -m1 'error:' "${log}" | tr '\n' ' ')"
        fi
    fi

    # tests/common/test_utrash.c is present in the tree but wired to nothing and
    # depends on the removed ude/ headers. Report it rather than hide it.
    if [ -f "${ROOT_DIR}/tests/common/test_utrash.c" ]; then
        if [ -f "${ROOT_DIR}/include/ude/utrash.h" ]; then
            record NOT_RUN "utrash" "source present, not registered in CMake or Makefile"
        else
            record NOT_RUN "utrash" "stale: include/ude/utrash.h is absent; not built by any runner"
        fi
    fi
}

run_qemu_tier() {
    echo "== qemu tier =="
    version_num="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
    image="${ROOT_DIR}/build-x86/reunix-${version_num}-x86.img"
    have_qemu=0
    command -v qemu-system-i386 >/dev/null 2>&1 && have_qemu=1

    for script in "${ROOT_DIR}"/tests/kernel/run-qemu-*.sh "${ROOT_DIR}"/tests/drivers/run-qemu-*.sh; do
        [ -f "${script}" ] || continue
        name="$(basename "${script}" .sh)"
        name="${name#run-qemu-}"
        name="${name%-test}"
        case "${script}" in
            */tests/drivers/*) area="drivers" ;;
            *) area="kernel" ;;
        esac
        if [ "${have_qemu}" -eq 0 ]; then
            record BLOCKED "${area}-${name}" "qemu-system-i386 not installed"
        elif [ ! -f "${image}" ]; then
            record BLOCKED "${area}-${name}" "image not built: build-x86/reunix-${version_num}-x86.img"
        elif [ ! -x "${ROOT_DIR}/build/v7fs_tool" ] || [ ! -x "${ROOT_DIR}/build/elf2aout" ]; then
            record BLOCKED "${area}-${name}" "host tools not built in ${ROOT_DIR}/build"
        else
            log="${LOG_DIR}/qemu-${name}.log"
            sh "${script}" >"${log}" 2>&1
            rc=$?
            if [ "${rc}" -eq 0 ]; then
                record PASS "${area}-${name}" "QEMU"
            elif [ "${rc}" -eq 2 ]; then
                record BLOCKED "${area}-${name}" "$(tail -1 "${log}" | tr '\n' ' ')"
            else
                record FAIL "${area}-${name}" "QEMU; $(tail -1 "${log}" | tr '\n' ' ')"
            fi
        fi
    done

    for script in "${ROOT_DIR}"/tests/networking/run-qemu-*.sh; do
        [ -f "${script}" ] || continue
        name="$(basename "${script}" .sh)"
        name="${name#run-qemu-}"
        name="${name%-test}"
        if [ "${have_qemu}" -eq 0 ]; then
            record BLOCKED "networking-${name}" "qemu-system-i386 not installed"
        elif [ ! -f "${image}" ]; then
            record BLOCKED "networking-${name}" "image not built: build-x86/reunix-${version_num}-x86.img"
        else
            log="${LOG_DIR}/qemu-net-${name}.log"
            sh "${script}" >"${log}" 2>&1
            rc=$?
            if [ "${rc}" -eq 0 ]; then
                record PASS "networking-${name}" "QEMU"
            elif [ "${rc}" -eq 2 ]; then
                record BLOCKED "networking-${name}" "$(tail -1 "${log}" | tr '\n' ' ')"
            else
                record FAIL "networking-${name}" "QEMU; $(tail -1 "${log}" | tr '\n' ' ')"
            fi
        fi
    done


    for script in "${ROOT_DIR}"/tests/filesystem/run-qemu-*.sh; do
        [ -f "${script}" ] || continue
        name="$(basename "${script}" .sh)"
        name="${name#run-qemu-}"
        name="${name%-tests}"
        if [ "${have_qemu}" -eq 0 ]; then
            record BLOCKED "filesystem-${name}" "qemu-system-i386 not installed"
        elif [ ! -f "${image}" ]; then
            record BLOCKED "filesystem-${name}" "image not built: build-x86/reunix-${version_num}-x86.img"
        elif [ ! -x "${ROOT_DIR}/build/v7fs_tool" ] || [ ! -x "${ROOT_DIR}/build/elf2aout" ]; then
            record BLOCKED "filesystem-${name}" "host tools not built in ${ROOT_DIR}/build"
        else
            log="${LOG_DIR}/qemu-fs-${name}.log"
            sh "${script}" >"${log}" 2>&1
            rc=$?
            if [ "${rc}" -eq 0 ]; then
                record PASS "filesystem-${name}" "QEMU"
            elif [ "${rc}" -eq 2 ]; then
                record BLOCKED "filesystem-${name}" "$(tail -1 "${log}" | tr '\n' ' ')"
            else
                record FAIL "filesystem-${name}" "QEMU; $(tail -1 "${log}" | tr '\n' ' ')"
            fi
        fi
    done

    for script in "${ROOT_DIR}"/tests/userland/run-qemu-*.sh; do
        [ -f "${script}" ] || continue
        name="$(basename "${script}" .sh)"
        name="${name#run-qemu-}"
        name="${name%-test}"
        if [ "${have_qemu}" -eq 0 ]; then
            record BLOCKED "userland-${name}" "qemu-system-i386 not installed"
        elif [ ! -f "${image}" ]; then
            record BLOCKED "userland-${name}" "image not built: build-x86/reunix-${version_num}-x86.img"
        elif [ ! -x "${ROOT_DIR}/build/v7fs_tool" ] || [ ! -x "${ROOT_DIR}/build/elf2aout" ]; then
            record BLOCKED "userland-${name}" "host tools not built in ${ROOT_DIR}/build"
        else
            log="${LOG_DIR}/qemu-userland-${name}.log"
            sh "${script}" >"${log}" 2>&1
            rc=$?
            if [ "${rc}" -eq 0 ]; then
                record PASS "userland-${name}" "QEMU"
            elif [ "${rc}" -eq 2 ]; then
                record BLOCKED "userland-${name}" "$(tail -1 "${log}" | tr '\n' ' ')"
            else
                record FAIL "userland-${name}" "QEMU; $(tail -1 "${log}" | tr '\n' ' ')"
            fi
        fi
    done
}

case "${TIER}" in
    host) run_host_tier ;;
    qemu) run_qemu_tier ;;
    all)
        run_host_tier
        run_qemu_tier
        ;;
esac

echo "== summary =="
printf 'PASS=%d FAIL=%d SKIP=%d UNSUPPORTED=%d BLOCKED=%d NOT_RUN=%d\n' \
    "${PASS_COUNT}" "${FAIL_COUNT}" "${SKIP_COUNT}" "${UNSUPPORTED_COUNT}" \
    "${BLOCKED_COUNT}" "${NOT_RUN_COUNT}"

[ "${FAIL_COUNT}" -eq 0 ]
