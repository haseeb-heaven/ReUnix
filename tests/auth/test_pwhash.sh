#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Host test for src/reunix_pwhash.c (usage, salt parsing, deterministic output).
set -u

BIN="${1:-./reunix-pwhash}"
fail=0

expect_rc() {
    want="$1"; shift
    "$@" >/dev/null 2>&1
    rc=$?
    if [ "${rc}" -ne "${want}" ]; then
        echo "FAIL pwhash: '$*' rc=${rc}, want ${want}" >&2
        fail=1
    fi
}

expect_rc 2 "${BIN}"
expect_rc 2 "${BIN}" one two three
expect_rc 2 "${BIN}" hello 0001
expect_rc 2 "${BIN}" hello zz0102030405060708090a0b

out="$("${BIN}" hello 000102030405060708090a0b 2>/dev/null)"
want='$r1$5000$000102030405060708090a0b$c08b713dfbe4f78295012b865562c0cf31d0cc1eebdd5d748e61f8ce75f1a776'
if [ "${out}" != "${want}" ]; then
    echo "FAIL pwhash: fixed salt output '${out}'" >&2
    fail=1
fi

random_out="$("${BIN}" hello 2>/dev/null)"
case "${random_out}" in
    '$r1$5000$'*) ;;
    *) echo "FAIL pwhash: random salt output '${random_out}'" >&2; fail=1 ;;
esac

if [ "${fail}" -ne 0 ]; then
    exit 1
fi
echo "PASS pwhash"
exit 0
